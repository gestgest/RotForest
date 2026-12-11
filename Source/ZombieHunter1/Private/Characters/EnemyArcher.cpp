#include "Characters/EnemyArcher.h"

#include "Projectiles/Projectile.h"
#include "Projectiles/ProjectilePoolSubsystem.h"

#include "AIController.h"
#include "Kismet/GameplayStatics.h"


AEnemyArcher::AEnemyArcher()
{
	AttackRange = 1200.f;
	AttackInterval = 1.4f;
}

void AEnemyArcher::ResetArcher()
{
	State = ERangedAction::Approach;
	AimTarget = nullptr;
	bAiming = false;
	AimRemaining = 0.0f;
	NextDecideTime = 0.0f;
	ShotCooldown = 0.0f;
}

void AEnemyArcher::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsDead || IsFrozen())
	{
		return;
	}

	// 얼면 DeltaTime이 0이라 쿨도 같이 멈춘다
	ShotCooldown -= DeltaTime;

	if (bAiming)
	{
		AimRemaining -= DeltaTime;
		if (AimRemaining <= 0.f)
		{
			bAiming = false;
			ShotCooldown = GetWorld()->GetTimeSeconds() + AttackInterval;
			FireArrow();
		}
		return;
	}
	
	// 판단
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now >= NextDecideTime)
	{
		NextDecideTime = Now + TrackNearInterval;
		Decide();
	}
}


void AEnemyArcher::OnDeath()
{
	Super::OnDeath();
	ResetArcher();
}

void AEnemyArcher::OnRevive()
{
	Super::OnDeath();
	ResetArcher();
}


void AEnemyArcher::Decide()
{
	AAIController* AI = Cast<AAIController>(GetController());
	ACombatCharacter* Target = FindTrackTarget();

	// 적과 AI가 없다면 판단도 하지마
	if (!AI || !Target)
	{
		State = ERangedAction::Approach;
		return;
	}
	AI->SetFocus(Target);
	State = RangedAction::Update(AI, this, Target, AttackRange, KeepAwayDistance, RetreatStep);

	if (State == ERangedAction::Hold)
	{
		StartAttack();
	}

}


void AEnemyArcher::StartAttack()
{
	// 쿨타임 남아있으면
	if (IsDead || bAiming || ShotCooldown > 0.f)
	{
		return;
	}

	ACombatCharacter* Target = FindTrackTarget();
	if (!Target)
	{
		return;
	}

	AimTarget = Target;
	AimRemaining = AimTime;
	bAiming = true;

	// 멈춰
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
		AI->SetFocus(Target);
	}

	PlayAnimMontage(DefaultAttackMontage);
}

void AEnemyArcher::HandleAttackNotify(FName NotifyName)
{
}

void AEnemyArcher::FireArrow() 
{
}
