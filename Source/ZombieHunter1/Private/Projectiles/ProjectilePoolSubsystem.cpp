// Fill out your copyright notice in the Description page of Project Settings.

#include "Projectiles/ProjectilePoolSubsystem.h"
#include "Projectiles/Projectile.h"

#include "GameFramework/Pawn.h"

#include "Engine/World.h"

AProjectile* UProjectilePoolSubsystem::Acquire(TSubclassOf<AProjectile> ProjectileClass,
	const FVector& Location, const FRotator& Rotation,
	AActor* InOwner, APawn* InInstigator)
{
	if (!ProjectileClass)
	{
		return nullptr;
	}

	AProjectile* Projectile = nullptr;

	// 1) 풀에서 재사용 시도. 파괴돼 null이 된 항목은 버리면서 유효한 것을 찾는다.
	if (FProjectilePoolEntry* Entry = Pools.Find(ProjectileClass))
	{
		while (Entry->FreeList.Num() > 0 && !Projectile)
		{
			Projectile = Entry->FreeList.Pop();
			if (!IsValid(Projectile))
			{
				Projectile = nullptr;
			}
		}
	}

	if (Projectile)
	{
		// 재사용: 새 발사 지점으로 순간이동 (물리 텔레포트 — 스윕/충돌 없이)
		Projectile->SetOwner(InOwner);
		Projectile->SetInstigator(InInstigator);
		Projectile->SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
	}
	else
	{
		// 2) 풀이 비었으면 새로 스폰 (풀은 수요만큼 자연스럽게 커진다)
		FActorSpawnParameters Params;
		Params.Owner = InOwner;
		Params.Instigator = InInstigator;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		Projectile = GetWorld()->SpawnActor<AProjectile>(ProjectileClass, Location, Rotation, Params);

#if WITH_EDITOR
		if (Projectile)
		{
			Projectile->SetFolderPath(TEXT("Spawned/Projectiles")); // 아웃라이너 정리용 (에디터 전용)
		}
#endif
	}

	return Projectile;
}

AProjectile* UProjectilePoolSubsystem::Fire(TSubclassOf<AProjectile> ProjectileClass, APawn* Shooter, const FVector& Dir,
	float Speed, float MuzzleOffset, float MuzzleHeight,
	int32 Damage, float MaxRange, bool bDebug, float ExplosionRadius)
{
	if (!ProjectileClass || !Shooter)
	{
		return nullptr;
	}

	const FVector Location = Shooter->GetActorLocation() + Dir * MuzzleOffset + FVector(0.f, 0.f, MuzzleHeight);
	AProjectile* Projectile = Acquire(ProjectileClass, Location, Dir.Rotation(), Shooter, Shooter);

	if (Projectile)
	{
		Projectile->ActivateFromPool(Damage, Speed, MaxRange, ExplosionRadius, bDebug);
	}
	return Projectile;
}

AProjectile* UProjectilePoolSubsystem::FireAt(TSubclassOf<AProjectile> ProjectileClass, APawn* Shooter, const FVector& Location, const FVector& Dir,
	float Speed, int32 Damage, float MaxRange, bool bDebug, float ExplosionRadius)
{
	if (!ProjectileClass || !Shooter)
	{
		return nullptr;
	}
	AProjectile* Projectile = Acquire(ProjectileClass, Location, Dir.Rotation(), Shooter, Shooter);

	if (Projectile)
	{
		Projectile->ActivateFromPool(Damage, Speed, MaxRange, ExplosionRadius, bDebug);
	}
	return Projectile;
}


void UProjectilePoolSubsystem::Release(AProjectile* Projectile)
{
	if (!IsValid(Projectile))
	{
		return;
	}
	Pools.FindOrAdd(Projectile->GetClass()).FreeList.Add(Projectile);
}
