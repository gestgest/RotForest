#include "Characters/Enemy/EnemyShield.h"
#include "Characters/Ally/MyPlayer.h"

#include "AIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/OverlapResult.h"
#include "Kismet/GameplayStatics.h"

void AEnemyShield::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsDead || IsFrozen())
	{
		return;
	}

	if (TickStun(DeltaTime))
	{
		return;
	}

	// 시간
	ChargeCooldownRemaining -= DeltaTime;
	StateTime += DeltaTime;

	// switch
	switch(State) {
	case EShieldState::Normal:
		TryStartCharge();
		break;

	case EShieldState::Windup:
		if (StateTime >= ChargeWindupTime)
		{
			SetState(EShieldState::Charge);
		}
		break;
	case EShieldState::Charge:
		TickCharge();
		if (StateTime >= ChargeTime || bChargeHit)
		{
			SetState(EShieldState::Recover);
		}
		break;
	case EShieldState::Recover:
		if (StateTime >= RecoverTime)
		{
			SetState(EShieldState::Normal);
		}
		break;
	}
}


// 방패치기 = 부모 근접 공격. 돌진 중에는 막음
void AEnemyShield::StartAttack()
{
	// 방어코드 => 사실상 다른 상태에서 여기 함수를 호출할 일은 없음.
	if (State != EShieldState::Normal)
	{
		CanAttack = true;
		return;
	}
	bEngaged = true;
	Super::StartAttack();
}


// 정면에서 때렸는지. 내적으로 어디 부분까지는 막는다.
bool AEnemyShield::IsFrontHit(const ACombatCharacter* Attacker) const
{
	if (!Attacker)
	{
		return false;
	}

	FVector ToAttacker = Attacker->GetActorLocation() - GetActorLocation();
	ToAttacker.Z = 0.f;

	if (!ToAttacker.Normalize())
	{
		return false;
	}

	FVector Forward = GetActorForwardVector();
	Forward.Z = 0.f;
	Forward.Normalize();

	// 내적
	return FVector::DotProduct(Forward, ToAttacker)
		>= FMath::Cos(FMath::DegreesToRadians(BlockAngle));
}

void AEnemyShield::TakeHit(int32 Amount, ACombatCharacter* Attacker)
{
	if (IsDead)
	{
		return;
	}
	bEngaged = true;
	
	bool bCanBlock = (State == EShieldState::Normal) && GetCurrentMontage() != DefaultAttackMontage;

	// 방패로 막은 경우
	if (bCanBlock && IsFrontHit(Attacker))
	{
		Amount = FMath::Max(1, FMath::RoundToInt(Amount * (1.f - BlockReduction)));

		// 방패 애니메이션 (플레이중인 몽타주가 없는 경우)
		if (!GetCurrentMontage())
		{
			if (PlayAnimMontage(BlockMontage) > 0.0f)
			{
				// 막는 동안 제자리
				GetController()->StopMovement();
			}
		}
		// 팅 소리
		if (BlockSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, BlockSound, GetActorLocation());
		}
	}

	Super::TakeHit(Amount, Attacker);
}

// 돌진 시작
void AEnemyShield::TryStartCharge()
{
	if (!bEngaged || ChargeCooldownRemaining > 0.f)
	{
		return;
	}

	// 결정
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now < NextDecideTime)
	{
		return;
	}
	NextDecideTime = Now + DecideInterval;

	// 몽타주 플레이 중(ex : 방패막기)라면
	if (GetCurrentMontage())
	{
		return;
	}

	ACombatCharacter* Target = FindTrackTarget();
	if (!Target)
	{
		return;
	}

	const float Dist = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation());
	if (Dist < ChargeMinDistance || Dist > ChargeMaxDistance)
	{
		return;
	}

	ChargeTarget = Target;
	// 돌진 거리 계산
	SetState(EShieldState::Windup);
}

void AEnemyShield::SetState(EShieldState NewState)
{
	// 마지막에 State를 안하는 이유. 혹시 Montage를 시작
	// ㄴ 멈추면 관련된 함수가 State를 참조할까봐 미리 State를 넣는거다.
	const EShieldState OldState = State;
	State = NewState;
	StateTime = 0.f;

	AAIController* AI = Cast<AAIController>(GetController());
	UCharacterMovementComponent* Move = GetCharacterMovement();

	if (OldState == EShieldState::Charge)
	{
		Move->MaxWalkSpeed = SavedWalkSpeed;
		Move->StopMovementImmediately();
	}

	switch (NewState) {
	case EShieldState::Normal:
		ChargeTarget = nullptr;
		break;

	case EShieldState::Windup:
		if (AI)
		{
			AI->StopMovement();
			AI->SetFocus(ChargeTarget.Get());
		}
		Move->StopMovementImmediately();
		PlayAnimMontage(ChargeWindupMontage);
		break;

	case EShieldState::Charge:
		if (AI)
		{
			AI->ClearFocus(EAIFocusPriority::Gameplay);
		}

		ChargeDir = GetActorForwardVector();
		if (ACombatCharacter* Target = ChargeTarget.Get())
		{
			ChargeDir = Target->GetActorLocation() - GetActorLocation();
		}
		ChargeDir.Z = 0;
		ChargeDir = ChargeDir.GetSafeNormal();
		SetActorRotation(ChargeDir.Rotation());

		SavedWalkSpeed = Move->MaxWalkSpeed;
		Move->MaxWalkSpeed = ChargeSpeed;
		bChargeHit = false;
		PlayAnimMontage(ChargeMontage);
		break;
	case EShieldState::Recover:
		if (ChargeMontage)
		{
			StopAnimMontage(ChargeMontage);
		}
		ChargeCooldownRemaining = ChargeCooldown;
		break;
	}

}

// 하나만 때린다
void AEnemyShield::TickCharge()
{
	AddMovementInput(ChargeDir, 1.f);

	if (bChargeHit)
	{
		return;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	GetWorld()->OverlapMultiByChannel(Overlaps, GetActorLocation(),
		FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(ChargeHitRadius), Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		ACombatCharacter* Victim = Cast<ACombatCharacter>(Overlap.GetActor());
		if (!Victim || Victim->GetIsDead() || !ACombatCharacter::CanAttackTeam(TeamType, Victim->TeamType))
		{
			continue;
		}
		Victim->AddHP(FMath::RoundToInt(-Damage * ChargeDamageMultiplier));

		Victim->Stun(StunDuration);
		Victim->LaunchCharacter(ChargeDir * ChargeKnockback + FVector(0, 0, 150), true, true);

		if (AttackSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, AttackSound, GetActorLocation());
		}

		bChargeHit = true;
		break;
	}
}

void AEnemyShield::Stun(float DeltaTime)
{
	// 돌진하거나 준비할때 기절된다면
	if (State == EShieldState::Windup || State == EShieldState::Charge)
	{
		SetState(EShieldState::Recover);
	}

	Super::Stun(DeltaTime);
}

void AEnemyShield::OnDeath()
{
	// 돌진하다 죽으면
	if (State == EShieldState::Charge)
	{
		GetCharacterMovement()->MaxWalkSpeed = SavedWalkSpeed;
	}
	State = EShieldState::Normal;
	ChargeTarget = nullptr;
	bEngaged = false;


	Super::OnDeath();
}

void AEnemyShield::OnRevive()
{
	Super::OnRevive();

	State = EShieldState::Normal;
	StateTime = 0.0f;
	ChargeCooldownRemaining = 0.0f;
	NextDecideTime = 0.0f;
	bChargeHit = false;
	bEngaged = false;
}

bool AEnemyShield::CanTrack() const 
{
	// 만약 막는 모션을 한다면 쫒아가지마라
	return State == EShieldState::Normal &&
		CanAttack && GetCurrentMontage() != BlockMontage;
}
