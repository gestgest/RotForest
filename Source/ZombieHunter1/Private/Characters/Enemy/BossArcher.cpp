#include "Characters/Enemy/BossArcher.h"
#include "Characters/CombatRegistrySubsystem.h"

#include "Projectiles/Projectile.h"
#include "Projectiles/ProjectilePoolSubsystem.h"
#include "Projectiles/TrapZone.h"

#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ABossArcher::ABossArcher()
{
	AttackRange = 1200.f;
	PatternInterval = 0.6f;

	// 가중치 기본값 => None = 평타 유지
	Weights.Add(EBossArcherPattern::None, 6.0f);
	Weights.Add(EBossArcherPattern::Rain, 1.0f);
	Weights.Add(EBossArcherPattern::Pierce, 1.0f);
	Weights.Add(EBossArcherPattern::Trap, 1.0f);

	PierceDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("PierceDecal"));
	PierceDecal->SetupAttachment(RootComponent);
	PierceDecal->SetUsingAbsoluteLocation(true);
	PierceDecal->SetUsingAbsoluteRotation(true);
	PierceDecal->SetUsingAbsoluteScale(true);
	PierceDecal->SetVisibility(false);
}


void ABossArcher::BeginPlay()
{
	Super::BeginPlay();

	PierceDecal->DecalSize = FVector(100.f, PierceWidth * 0.5f, PierceRange * 0.5f);
	PierceDecal->MarkRenderStateDirty(); // 다시 랜더링 갱신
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
	float Total = 0.f;
	for (const TPair<EBossArcherPattern, float>& Weight : Weights)
	{
		if (CanPick(Weight.Key))
		{
			Total += Weight.Value;
		}
	}
	if (Total <= 0.f)
	{
		return EBossArcherPattern::None;
	}

	float Roll = FMath::FRandRange(0.f, Total);

	for (const TPair<EBossArcherPattern, float>& Weight : Weights)
	{
		if (!CanPick(Weight.Key))
		{
			continue;
		}

		Roll -= Weight.Value;
		if (Roll < 0.f)
		{
			return Weight.Key;
		}
	}
	return EBossArcherPattern::None;

}
void ABossArcher::FinishPattern(float Recover)
{
	CurrentRecoverTime = Recover;
	SetStep(EBossArcherStep::Recover);
}

// 피어싱, 덫은 2페이지
bool ABossArcher::CanPick(EBossArcherPattern Pattern) const
{
	return bPhase2 || (Pattern != EBossArcherPattern::Pierce && Pattern != EBossArcherPattern::Trap);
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
