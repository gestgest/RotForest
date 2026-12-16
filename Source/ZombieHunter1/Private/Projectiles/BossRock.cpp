#include "Projectiles/BossRock.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Engine/OverlapResult.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"


ABossRock::ABossRock()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MESH"));
	RootComponent = Mesh;
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 0.f;
	Movement->ProjectileGravityScale = 1.f;
	Movement->bRotationFollowsVelocity = true; // 매 프레임 몸을 방향에 맞게 돌림
}

void ABossRock::Launch(const FVector& InTarget, float FlightTime, int32 InDamage, ETeam InTeam)
{
	Target = InTarget;
	Damage = InDamage;
	Team = InTeam;

	// 0 나눗셈 방지
	const float T = FMath::Max(FlightTime, 0.1f);
	const float GravityZ = GetWorld()->GetGravityZ();

	FVector Velocity = (Target - GetActorLocation()) / T;
	Velocity.Z -= 0.5f * GravityZ * T;
	Movement->Velocity = Velocity;

	GetWorldTimerManager().SetTimer(LandTimer, this, &ABossRock::Land, T, false);
}


// 떨어진 자리 범위 피해
void ABossRock::Land()
{
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	GetWorld()->OverlapMultiByObjectType(
		Overlaps,
		Target,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(Radius),
		Params
	);

	TSet<ACombatCharacter*> HitSet;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ACombatCharacter* Victim = Cast<ACombatCharacter>(Overlap.GetActor());
		if (!Victim || Victim->GetIsDead() || Victim->TeamType == Team || HitSet.Contains(Victim))
		{
			continue;
		}
		HitSet.Add(Victim);

		Victim->AddHP(-Damage);

		FVector Push = Victim->GetActorLocation() - Target;
		Push.Z = 0.f;
		Victim->LaunchCharacter(Push.GetSafeNormal() * Power + FVector(0, 0, Height), true, true);
	}

	if (Effect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, Target);
	}
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Target);
	}

	Destroy();
}
