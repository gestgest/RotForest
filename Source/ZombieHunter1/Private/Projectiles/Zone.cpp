// Fill out your copyright notice in the Description page of Project Settings.

#include "Projectiles/Zone.h"

#include "Characters/CombatCharacter.h"

#include "Engine/OverlapResult.h"

// Sets default values
AZone::AZone()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

// Called when the game starts or when spawned
void AZone::BeginPlay()
{
	Super::BeginPlay();

	if (Duration > 0.f)
	{
		SetLifeSpan(Duration);
	}
	// 타이머 설정
	GetWorldTimerManager().SetTimer(CheckTimer, this, &AZone::CheckZone, Interval, true, 0.05f);
}

void AZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 타이머 제거
	GetWorldTimerManager().ClearTimer(CheckTimer);
	Super::EndPlay(EndPlayReason);
}

void AZone::Init(ACombatCharacter* NewOwner)
{
	OwnerCharacter = NewOwner;
	if (NewOwner)
	{
		OwnerTeam = NewOwner->TeamType;
	}
}

bool AZone::IsTarget(ACombatCharacter* Character) const
{
	return Character
		&& !Character->GetIsDead()
		&& !Character->IsHidden()
		&& ACombatCharacter::CanAttackTeam(OwnerCharacter->TeamType, Character->TeamType);
}

//Timer 함수
void AZone::CheckZone()
{
	// Overlap 탐색
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams Params;
	Params.AddObjectTypesToQuery(ECC_Pawn);
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, Params, FCollisionShape::MakeSphere(Radius));
	
	// 적을 넣어. (Set으로 안한 이유. 100단위 아니면 오히려 Array가 빠르다.)
	TArray<ACombatCharacter*> Inside;
	for (const FOverlapResult& Result : Overlaps)
	{
		ACombatCharacter* Character = Cast<ACombatCharacter>(Result.GetActor());
		if (IsTarget(Character))
		{
			Inside.AddUnique(Character);
		}
	}

	OnZoneTick(Inside);

	// 그리기
	if (bDrawDebug)
	{
		DrawDebugCircle(GetWorld(), GetActorLocation(), Radius, 32, DebugColor, false, Interval,
			0, 3.0f, FVector(1, 0, 0), FVector(0, 1, 0), false);
	}
}
