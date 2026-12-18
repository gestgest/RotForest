#include "Characters/Enemy/BossArcher.h"
#include "Characters/CombatRegistrySubsystem.h"

#include "Projectiles/Projectile.h"
#include "Projectiles/ProjectilePoolSubsystem.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ABossArcher::ABossArcher()
{
	AttackRange = 1200.f;
	PatternInterval = 0.6f;
}

// 
void ABossArcher::DecidePattern(float DeltaTime)
{
	// 아직 패턴 쿨타임 안됨
	if (PatternTime < PatternInterval || bReturningHome)
	{
		return;
	}


	// 평타 몽타주 끝난 틈에만 판단
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (Anim && Anim->IsAnyMontagePlaying())
	{
		return;
	}
	PatternTime = 0.f;

	// 가까이 있는 적
	ACombatCharacter* Target = FindTrackTarget();
	
	// 보스전 외부에 적이 있으면 런런
	if (!Target || !IsInsideReturn(Target->GetActorLocation()))
	{
		return;
	}
	// 패턴 뽑기 
	const EBossArcherPattern Pattern = PickPattern();
	if (Pattern != EBossArcherPattern::None)
	{
		BeginPattern(Pattern, Target);
	}
}

// 패턴진행중
void ABossArcher::TickPattern(float DeltaTime) 
{
	switch (Step) {
	case EBossArcherStep::RainWindup:
		if (PatternTime >= RainWindupTime)
		{
			LaunchRain();
			FinishPattern(DefaultRecoverTime);
		}
		break;
	case EBossArcherStep::PierceCharge:
		if (PatternTime >= PierceChargeTime)
		{
			FirePierce();
			FinishPattern(PierceRecoverTime);
		}
		break;

	case EBossArcherStep::TrapSet:
		if (PatternTime >= TrapSetTime)
		{
			PlaceTrap();
			FinishPattern(DefaultRecoverTime);
		}
		break;

	case EBossArcherStep::Recover:
		if (PatternTime >= CurrentRecoverTime)
		{
			EndPattern();
		}
		break;
	}
}

void ABossArcher::OnPatternEnd()
{
	CurrentPattern = EBossArcherPattern::None;
} 

// 평타
void ABossArcher::HandleAttackNotify(FName NotifyName)
{
	if (NotifyName != FName("Attack"))
	{
		return;
	}

	ACombatCharacter* Target = FindTrackTarget();
	if (!ArrowClass || !Target)
	{
		return;
	}

	UProjectilePoolSubsystem* Pool = GetWorld()->GetSubsystem<UProjectilePoolSubsystem>();
	if (!Pool)
	{
		return;
	}

	FVector Dir = Target->GetActorLocation() - GetActorLocation();
	Dir.Z = 0;

	if (!Dir.Normalize())
	{
		Dir = GetActorForwardVector();
	}

	if (!Pool->Fire(ArrowClass, this, Dir, ArrowSpeed, MuzzleOffset, MuzzleHeight, Damage, AttackRange + 200.f, bDebugCombat))
	{
		return;
	}

	if (AttackSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, AttackSound, GetActorLocation());
	}
}

// [패턴 진행]
void ABossArcher::BeginPattern(EBossArcherPattern Pattern, ACombatCharacter* Target)
{
	StopAnimMontage();
	StartPattern(Target);
	CurrentPattern = Pattern;

	switch (Pattern) {
	case EBossArcherPattern::Rain:
		SetStep(EBossArcherStep::RainWindup);
		break;
	case EBossArcherPattern::Pierce:
		SetStep(EBossArcherStep::PierceCharge);
		break;
	case EBossArcherPattern::Trap:
		SetStep(EBossArcherStep::TrapSet);
		break;
	default:
		break;
	}
}

void ABossArcher::SetStep(EBossArcherStep NewStep)
{
	Step = NewStep;
	PatternTime = 0.f;

	AAIController* AI = Cast<AAIController>(GetController());

	// 빈틈은 그냥 멀뚱멀뚱 쳐다보기
	if (NewStep == EBossArcherStep::Recover)
	{
		if (AI)
		{
			AI->ClearFocus(EAIFocusPriority::Gameplay);
		}
		return;
	}
	if (AI)
	{
		AI->StopMovement();
		AI->SetFocus(PatternTarget.Get());
	}

	GetCharacterMovement()->StopMovementImmediately();

	UAnimMontage* Montage = nullptr;

	switch (NewStep) {
	case EBossArcherStep::RainWindup:
		Montage = RainMontage;
		break;
	case EBossArcherStep::PierceCharge:
		Montage = PierceMontage;
		break;
	case EBossArcherStep::TrapSet:
		Montage = TrapMontage;
		break;
	default:
		break;
	}

	if (Montage)
	{
		PlayAnimMontage(Montage);
	}
}



EBossArcherPattern ABossArcher::PickPattern() const
{
	// 피어싱, 덫은 2페이즈만
}

// [동작] => 다음 단계에서 채움
void ABossArcher::LaunchRain()
{
	//UE_LOG(LogTemp, Log, TEXT("BossArcher: Rain launch"));
}

void ABossArcher::FirePierce()
{
	//UE_LOG(LogTemp, Log, TEXT("BossArcher: Pierce"));
}

void ABossArcher::PlaceTrap()
{
	//UE_LOG(LogTemp, Log, TEXT("BossArcher: Trap x%d"), TrapCount);
}
