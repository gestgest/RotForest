#include "Characters/Enemy/BossInfighter.h"
#include "Characters/CombatRegistrySubsystem.h"

#include "Projectiles/BossRock.h"

#include "Animation/AnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/OverlapResult.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

ABossInfighter::ABossInfighter()
{
	PatternInterval = 1.2f;
}

// tick Pattern에서 호출. 
void ABossInfighter::DecidePattern(float DeltaTime)
{
	// 패턴이 없을 때 PatternTime = 마지막 주사위 이후 시간
	if (PatternTime < PatternInterval)
	{
		return;
	}
	PatternTime = 0.0f;

	// 만약 집으로 돌아간다면
	if (bReturningHome)
	{
		return;
	}

	// 가장 가까운 적
	UCombatRegistrySubsystem* Reg = GetWorld()->GetSubsystem<UCombatRegistrySubsystem>();
	if (!Reg)
	{
		return;
	}

	ACombatCharacter* Near = Reg->FindNearestOfEnemy(GetActorLocation(), ETeam::Ally, ChargeTriggerMaxDistance);
	if (!Near || !IsInsideReturn(Near->GetActorLocation()))
	{
		return;
	}

	if (FMath::FRand() > PatternChance)
	{
		return;
	}

	// 2페이지 : 멀리 있는 대상이 있으면 가끔 바위
	ACombatCharacter* Far = bPhase2 ? FindFarthestTarget(RockMaxDistance) : nullptr;
	if (Far && FVector::Dist2D(
		GetActorLocation(), Far->GetActorLocation()) >= RockMinDistance
		&& FMath::FRand() < RockChance)
	{
		BeginRock(Far);
		return;
	}

	BeginPattern(Near);
}


// 패턴
void ABossInfighter::TickPattern(float DeltaTime)
{
	switch (Step) {
	case EInfighterStep::ChargeWindup:
		if (PatternTime >= (RepeatIndex > 0 ? ChargeComboWindupTime : WindupTime))
		{
			SetStep(EInfighterStep::Charge);
		}
		break;
	case EInfighterStep::Charge:
		TickCharge(); // 돌진 진행중

		// 보스 영역안에 있는지
		if (PatternTime >= ChargeTime || !IsInsideReturn(GetActorLocation()))
		{
			OnChargeFinished();
		}
		break;
	case EInfighterStep::SlamWindup:
		if (PatternTime >= GetSlamWindupTime())
		{
			DoSlam();
			OnSlamFinished();
		}
		break;
	case EInfighterStep::RockWindup:
		if (PatternTime >= RockWindupTime)
		{
			ThrowRock();
			FinishPattern();
		}
		break;
	case EInfighterStep::Recover:
		if (PatternTime >= CurrentRecoverTime)
		{
			EndPattern();
		}
		break;
	}

}

// 돌진중... => 닿았다면 피해를 입히는 함수
void ABossInfighter::TickCharge()
{
	AddMovementInput(ChargeDir, 1.f); // 직진

	// 범위 탐색
	if (bChargeHit)
	{
		return;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	GetWorld()->OverlapMultiByObjectType(
		Overlaps,
		GetActorLocation(),
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(ChargeHitRadius),
		Params
	);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		ACombatCharacter* Victim = Cast<ACombatCharacter>(Overlap.GetActor());

		if (Victim && !Victim->GetIsDead() && Victim->TeamType != TeamType)
		{
			// 데미지 주고
			Victim->AddHP(-FMath::RoundToInt(Damage * ChargeDamageMultiplier));
			Victim->LaunchCharacter(ChargeDir * ChargePower + FVector(0, 0, ChargeDamagedHeight), true, true);
			bChargeHit = true;

			if (ChargeSound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, ChargeSound, GetActorLocation());
			}
		}
	}
}


// 패턴이 끝났다면
void ABossInfighter::OnPatternEnd()
{
	// 속도 기본
	GetCharacterMovement()->MaxWalkSpeed = SaveWalkSpeed;

	// 패턴 None
	CurrentPattern = EInfighterPattern::None;
}


void ABossInfighter::BeginPattern(ACombatCharacter* Target)
{
	StopAnimMontage();
	StartPattern(Target);
	RepeatIndex = 0;
	RepeatCount = bPhase2 ? FMath::RandRange(ComboCountMin, ComboCountMax) : 1;
	SaveWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;

	NextAction();
}


void ABossInfighter::BeginRock(ACombatCharacter* Target)
{
	StartPattern(Target);
	RepeatIndex = 0;
	RepeatCount = 1;
	SaveWalkSpeed = GetCharacterMovement()->MaxWalkSpeed; // 패턴이 끝나면 무조건 SaveWalkSpeed 불러와서 넣어야함.

	CurrentPattern = EInfighterPattern::Rock;
	SetStep(EInfighterStep::RockWindup);
}

// 거리를 다시 보고 가까우면 땅찍기, 멀면 돌진
void ABossInfighter::NextAction()
{
	ACombatCharacter* Target = PatternTarget.Get();
	if (!Target || Target->GetIsDead())
	{
		FinishPattern();
		return;
	}

	const float Dist = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation());

	// 땅치기
	if (Dist <= CloseRange)
	{
		CurrentPattern = EInfighterPattern::Slam;
		SetStep(EInfighterStep::SlamWindup);
	}
	// 돌진
	else
	{
		CurrentPattern = EInfighterPattern::Charge;
		SetStep(EInfighterStep::ChargeWindup);
	}
}

// 기존의 SetPattern 역할
void ABossInfighter::SetStep(EInfighterStep NewStep)
{
	Step = NewStep;
	PatternTime = 0.f;

	AAIController* AI = Cast<AAIController>(GetController());
	UCharacterMovementComponent* Move = GetCharacterMovement();

	switch (NewStep) {
	case EInfighterStep::ChargeWindup:
		if (AI)
		{
			AI->StopMovement();
			AI->SetFocus(PatternTarget.Get());
		}
		Move->StopMovementImmediately();

		if (WindupMontage)
		{
			// 0.5값을 넣으면 더 빨리 끝남.
			const float Windup = RepeatIndex > 0 ? ChargeComboWindupTime : WindupTime;
			PlayAnimMontage(WindupMontage, WindupTime / Windup);
		}


		break;
	case EInfighterStep::Charge:
		if (AI)
		{
			AI->ClearFocus(EAIFocusPriority::Gameplay);
		}
		ChargeDir = GetActorForwardVector();
		if (ACombatCharacter* Target = PatternTarget.Get())
		{
			ChargeDir = Target->GetActorLocation() - GetActorLocation();
		}
		ChargeDir.Z = 0.f;
		ChargeDir = ChargeDir.GetSafeNormal();

		SetActorRotation(ChargeDir.Rotation());
		Move->MaxWalkSpeed = ChargeSpeed;
		bChargeHit = false;

		if (ChargeMontage)
		{
			PlayAnimMontage(ChargeMontage);
		}
		break;
	case EInfighterStep::SlamWindup:
		// 멈춰
		if (AI)
		{
			AI->StopMovement(); // => 목적지를 지워라
			AI->SetFocus(PatternTarget.Get());
		}
		Move->StopMovementImmediately();

		if (SlamMontage)
		{
			PlayAnimMontage(SlamMontage, SlamWindupTime / GetSlamWindupTime()); 
		}

		break;

	case EInfighterStep::RockWindup: // windup 이후 바로 던지기
		if (AI)
		{
			AI->StopMovement();
			AI->SetFocus(PatternTarget.Get());
		}
		Move->StopMovementImmediately();

		if (RockMontage)
		{
			PlayAnimMontage(RockMontage);
		}

		break;
	case EInfighterStep::Recover:
		if (AI)
		{
			AI->ClearFocus(EAIFocusPriority::Gameplay);
		}
		Move->MaxWalkSpeed = SaveWalkSpeed;
		Move->StopMovementImmediately();
		break;
	}
}

void ABossInfighter::FinishPattern()
{
	// 연속 행동하면 크게 쉬기
	CurrentRecoverTime = RepeatCount > 1 ? BigRecoverTime : RecoverTime;
	SetStep(EInfighterStep::Recover);
}
void ABossInfighter::ThrowRock()
{
	if (!RockClass)
	{
		return;
	}
	// 착지 지점은 던지는 순간 대상 발밑으로 고정
	RockTarget = GetActorLocation();
	if (ACombatCharacter* Target = PatternTarget.Get())
	{
		RockTarget = Target->GetActorLocation() - FVector(0, 0, Target->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	}

	const FVector Start = GetActorLocation() + FVector(0, 0, RockSpawnHeight);
	if (ABossRock* Rock = GetWorld()->SpawnActor<ABossRock>(RockClass, Start, FRotator::ZeroRotator))
	{
		Rock->Launch(RockTarget, RockFlightTime, FMath::RoundToInt(Damage * RockDamageMultiplier), TeamType);
	}
}

void ABossInfighter::OnChargeFinished()
{
	GetCharacterMovement()->MaxWalkSpeed = SaveWalkSpeed;
	RepeatIndex++;

	// 연속
	if (RepeatIndex < RepeatCount)
	{
		NextAction();
		return;
	}
	FinishPattern();
}

// [땅때리기]
void ABossInfighter::DoSlam()
{
	const float Radius = GetSlamRadius();
	HitArea(GetActorLocation(), Radius, SlamDamageMultiplier);
	PlayImpact(SlamEffect, SlamSound, GetFeetLocation(), Radius / SlamRadius);
}

void ABossInfighter::OnSlamFinished()
{
	RepeatIndex++;

	if (RepeatIndex < RepeatCount)
	{
		NextAction();
		return;
	}
	FinishPattern();
}

// HP가 적을수록 넓게 => 풀피 SlamRadius, 0에 가까우면 SlamMaxRadius
float ABossInfighter::GetSlamRadius() const
{
	const float HPRatio = MaxHP > 0 ? static_cast<float>(HP) / MaxHP : 1.f;
	return FMath::Lerp(SlamMaxRadius, SlamRadius, HPRatio);
}

void ABossInfighter::HitArea(const FVector& Center, float Radius, float DamageMultiplier)
{
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	GetWorld()->OverlapMultiByObjectType(
		Overlaps,
		Center,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(Radius),
		Params
	);

	TSet<ACombatCharacter*> HitSet;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ACombatCharacter* Victim = Cast<ACombatCharacter>(Overlap.GetActor());
		if (!Victim || Victim->GetIsDead() || Victim->TeamType == TeamType || HitSet.Contains(Victim))
		{
			continue;
		}
		HitSet.Add(Victim);
		Victim->AddHP(-FMath::RoundToInt(Damage * DamageMultiplier));

		FVector Push = Victim->GetActorLocation() - Center;
		Push.Z = 0.f;
		Victim->LaunchCharacter(Push.GetSafeNormal() * SlamPower + FVector(0.f, 0.f, SlamHeight), true, true);
	}

}

// 맞는 순간 이펙트 + 소리
void ABossInfighter::PlayImpact(UNiagaraSystem* Effect, USoundBase* Sound, const FVector& Location, float Scale)
{
	if (Effect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, Location, FRotator::ZeroRotator, FVector(Scale));
	}
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Location);
	}
}

float ABossInfighter::GetSlamWindupTime() const
{
	const float HPRatio = MaxHP > 0 ? static_cast<double>(HP) / MaxHP : 1.f;
	return FMath::Lerp(SlamMinWindupTime, SlamWindupTime, HPRatio); // 직선
}

FVector ABossInfighter::GetFeetLocation() const
{
	return GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}
ACombatCharacter* ABossInfighter::FindFarthestTarget(float MaxDistance) const
{
	UCombatRegistrySubsystem* Reg = GetWorld()->GetSubsystem<UCombatRegistrySubsystem>();

	if (!Reg)
	{
		return nullptr;
	}

	TArray<ACombatCharacter*> Allies;
	Reg->GetAllOfTeam(ETeam::Ally, Allies);

	ACombatCharacter* Best = nullptr;
	float BestDistSq = -1.f;

	for (ACombatCharacter* Ally : Allies)
	{
		if (!Ally || Ally->GetIsDead() || Ally->IsHidden() || !IsInsideReturn(Ally->GetActorLocation()))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared2D(GetActorLocation(), Ally->GetActorLocation());
		if (DistSq > FMath::Square(MaxDistance) || DistSq <= BestDistSq)
		{
			continue;
		}
		Best = Ally;
		BestDistSq = DistSq;
	}
	return Best;
}
