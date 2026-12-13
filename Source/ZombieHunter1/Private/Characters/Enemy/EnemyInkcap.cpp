#include "Characters/Enemy/EnemyInkcap.h"
#include "Projectiles/SlowZone.h"


#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Components/CapsuleComponent.h"

void AEnemyInkcap::BeginPlay()
{
	Super::BeginPlay();

	// 한 마디로 화면 밖에도 애니메이션 재생할 지 => 그래야지 모션이 나온다.
	GetMesh()->VisibilityBasedAnimTickOption 
		= EVisibilityBasedAnimTickOption::OnlyTickMontagesWhenNotRendered;
}

void AEnemyInkcap::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsDead || IsFrozen() || IsStunned())
	{
		return;
	}

	CooldownRemaining -= DeltaTime;

	// 애니메이션중
	if (bCasting)
	{
		return;
	}

	// 판단
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now >= NextDecideTime)
	{
		NextDecideTime = Now + DecideInterval;
		Decide();
	}
}

void AEnemyInkcap::OnDeath()
{
	Super::OnDeath();
	ClearZone();
	ResetInkcap();
}

void AEnemyInkcap::OnRevive()
{
	Super::OnRevive();
	ResetInkcap();
}


void AEnemyInkcap::TakeHit(int32 Amount, ACombatCharacter* Attacker)
{
	Super::TakeHit(Amount, Attacker);

	// 마법 시전중인데 죽으면 취소
	if (bCasting && !IsDead)
	{
		CancelCast();
	}
}

void AEnemyInkcap::Stun(float Duration)
{
	// 당연히 기절되면 주문 취소
	if (bCasting)
	{
		CancelCast();
	}
	Super::Stun(Duration);
}


void AEnemyInkcap::Decide()
{
	AAIController* AI = Cast<AAIController>(GetController());
	ACombatCharacter* Target = FindTrackTarget();

	if (!AI || !Target)
	{
		State = ERangedAction::Approach;
		return;
	}

	AI->SetFocus(Target);

	State = RangedAction::Update(AI, this, Target,
		KeepDistance + DistanceTolerance,
		KeepDistance - DistanceTolerance,
		RetreatStep);

	if (State == ERangedAction::Hold)
	{
		StartAttack();
	}
}


void AEnemyInkcap::StartAttack()
{
	if (IsDead || bCasting || CooldownRemaining > 0.f)
	{
		return;
	}
	ACombatCharacter* Target = FindTrackTarget();
	if (!Target)
	{
		return;
	}

	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
		AI->SetFocus(Target);
	}

	CastTarget = Target;
	bCasting = true;

	// 몽타주가 비었거나 재생 실패 => notify가 안 나온다고?
	if (PlayAnimMontage(DefaultAttackMontage) <= 0.f)
	{
		CancelCast();
		return;
	}

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &AEnemyInkcap::OnCastEnded);
	GetMesh()->GetAnimInstance()->Montage_SetEndDelegate(EndDelegate, DefaultAttackMontage);
}

// 시전 끝남 => 존 소환
void AEnemyInkcap::HandleAttackNotify(FName NotifyName)
{
	if (NotifyName != FName("Cast") || !bCasting)
	{
		return;
	}
	bCasting = false;
	CooldownRemaining = Cooldown;
	SpawnZone();
}


void AEnemyInkcap::OnCastEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (bCasting)
	{
		CancelCast();
	}
}

void AEnemyInkcap::CancelCast()
{
	bCasting = false;
	CastTarget = nullptr; // 이거 안해도 되긴함
	CooldownRemaining = CancelDelay;
	StopAnimMontage(DefaultAttackMontage);
}

void AEnemyInkcap::SpawnZone()
{
	ACombatCharacter* Target = CastTarget.Get();
	CastTarget = nullptr;

	if (!ZoneClass || !Target || Target->GetIsDead())
	{
		return;
	}

	ClearZone();
		
	const float HalfHeight = Target->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Feet = Target->GetActorLocation() - FVector(0.f, 0.f, HalfHeight);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASlowZone* NewZone = GetWorld()->SpawnActor<ASlowZone>(ZoneClass, Feet, FRotator::ZeroRotator, Params);
	if (NewZone)
	{
		NewZone->Init(this);
		Zone = NewZone;
	}
}
void AEnemyInkcap::ClearZone()
{
	if (ASlowZone* OldZone = Zone.Get())
	{
		OldZone->Destroy();
	}
	Zone = nullptr;
}

void AEnemyInkcap::ResetInkcap()
{
	State = ERangedAction::Approach;
	CastTarget = nullptr;
	bCasting = false;
	CooldownRemaining = 0.0f;
	NextDecideTime = 0.0f;
}
