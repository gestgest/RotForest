#include "Characters/Enemy/EnemyPuffball.h"
#include "Projectiles/SlowZone.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Engine/OverlapResult.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "DrawDebugHelpers.h"

void AEnemyPuffball::BeginPlay()
{
	Super::BeginPlay();

	CapComponent = FindComponentByTag<USceneComponent>(CapTag);

	if (!CapComponent)
	{
		CapComponent = GetMesh();
	}
	CapBaseScale = CapComponent->GetRelativeScale3D();
}

void AEnemyPuffball::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsDead || IsFrozen() || IsStunned() || !bInflating)
	{
		return;
	}

	TickInflate(DeltaTime);
}

void AEnemyPuffball::OnDeath()
{
	// 터지기 전에 잡으면 불발
	if (bInflating)
	{
		bInflating = false;
		SetInflateVisual(0.f);
	}

	Super::OnDeath();
}

void AEnemyPuffball::OnRevive()
{
	Super::OnRevive();

	bInflating = false;
	InflateElapsed = 0.0f;

	SetInflateVisual(0.0f);
	GetMesh()->SetVisibility(true, true);
}



// 부모 추격이 AttackRange 안에 도착하면 부름 => 공격 대신 부풀기
void AEnemyPuffball::StartAttack()
{
	if (IsDead || bInflating)
	{
		return;
	}

	bInflating = true;
	InflateElapsed = 0.f;

	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}

	PlayAnimMontage(DefaultAttackMontage);
}

// 자폭
void AEnemyPuffball::Explode()
{
	if (!bInflating)
	{
		return;
	}
	bInflating = false;

	const FVector Center = GetActorLocation();

	// 주변 탐색
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	GetWorld()->OverlapMultiByObjectType(
		Overlaps, Center, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(ExplosionRadius), Params);

	TArray<ACombatCharacter*> Damaged;
	for (const FOverlapResult& Result : Overlaps)
	{
		ACombatCharacter* Victim = Cast<ACombatCharacter>(Result.GetActor());
		if (!Victim || Victim->GetIsDead() || Victim->IsHidden() || Damaged.Contains(Victim))
		{
			continue;
		}

		// 탐색한 만큼 데미지
		if (ACombatCharacter::CanAttackTeam(TeamType, Victim->TeamType))
		{
			Damaged.Add(Victim);
			Victim->AddHP(-Damage);
		}
	}

	// 스폰존
	SpawnZone(Center);

	if (ExplosionEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ExplosionEffect, Center);
	}
	// 사운드
	if (ExplosionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, Center);
	}
	if (bDrawDebug)
	{
		DrawDebugSphere(GetWorld(), Center, ExplosionRadius, 16, FColor::Red, false, 1.5f, 0, 2.f);
	}

	SetInflateVisual(0.f);
	GetMesh()->SetVisibility(false, true);
	// ㄴ 1) 보이게 할건지 안 보이게 할건지
	// ㄴ 2) 자식도 적용할건지

	// 자폭
	if (!IsDead)
	{
		bSkipKillReward = true;
		SetHP(0);
	}
}

void AEnemyPuffball::TickInflate(float DeltaTime)
{
	const ACombatCharacter* Target = FindTrackTarget();
	const bool bTargetNear = Target && FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) <= DeflateDistance;

	
	InflateElapsed += bTargetNear ? DeltaTime : -DeltaTime * DeflateRate;

	if (InflateElapsed <= 0.f)
	{
		StopInflate();
		return;
	}

	const float Alpha = FMath::Clamp(InflateElapsed / InflateTime, 0.f, 1.f);
	SetInflateVisual(Alpha);

	if (Alpha >= 1.f)
	{
		Explode();
	}
}


// 폭발은 Tick이 한다 
void AEnemyPuffball::HandleAttackNotify(FName NotifyName)
{
	// 비어있어야함
}

void AEnemyPuffball::SpawnZone(const FVector & Center)
{
	if (!ZoneClass)
	{
		return;
	}

	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Feet = Center - FVector(0.f, 0.f, HalfHeight);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASlowZone* Zone = GetWorld()->SpawnActor<ASlowZone>(ZoneClass, Feet, FRotator::ZeroRotator, Params))
	{
		Zone->Init(this);
	}

}

// 머리가 부풀어
void AEnemyPuffball::SetInflateVisual(float Alpha)
{
	if (CapComponent)
	{
		CapComponent->SetRelativeScale3D(CapBaseScale * FMath::Lerp(1.f, InflateScale, Alpha));
	}
}

// 다 줄어들면 다시 추격
void AEnemyPuffball::StopInflate()
{
	bInflating = false;
	InflateElapsed = 0.f;
	SetInflateVisual(0.f);
	StopAnimMontage(DefaultAttackMontage);
	CanAttack = true;
}
