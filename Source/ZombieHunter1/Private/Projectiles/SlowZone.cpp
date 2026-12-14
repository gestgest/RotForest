#include "Projectiles/SlowZone.h"

#include "Characters/Enemy/Enemy.h"

#include "Components/DecalComponent.h"

#include "Engine/World.h"
#include "Engine/OverlapResult.h"

#include "DrawDebugHelpers.h"
#include "TimerManager.h"

// Sets default values
ASlowZone::ASlowZone()
{
	Decal = CreateDefaultSubobject<UDecalComponent>(TEXT("Decal"));
	Decal->SetupAttachment(RootComponent);
	Decal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));

	Interval = 0.2f;
	DebugColor = FColor::Purple;
}

// Called when the game starts or when spawned
void ASlowZone::BeginPlay()
{
	Super::BeginPlay();
	
	// 데칼 크기 설정 => Begin에서 해야지 radius BP값 반영
	Decal->DecalSize = FVector(100.f, Radius, Radius);
	Decal->MarkRenderStateDirty();
}

void ASlowZone::EndPlay(const EEndPlayReason::Type EndplayReason)
{
	// 슬로우 이속 원래대로
	for (const TWeakObjectPtr<ACombatCharacter>& Target : Affected)
	{
		if (Target.IsValid())
		{
			Target->RemoveSlow(this);
		}
	}
	Affected.Empty();

	Super::EndPlay(EndplayReason);
}

void ASlowZone::OnZoneTick(const TArray<ACombatCharacter*>& Inside)
{
	TSet<TWeakObjectPtr<ACombatCharacter>> Now;
	for (ACombatCharacter* Target : Inside)
	{
		Now.Add(Target);
	}

	// 나갔다면
	for (const TWeakObjectPtr<ACombatCharacter>& Old : Affected)
	{
		if (Old.IsValid() && !Now.Contains(Old))
		{
			Old->RemoveSlow(this);
		}
	}

	// 들어왔다면
	for (const TWeakObjectPtr<ACombatCharacter>& New : Now)
	{
		// 전에 없다면 => 들어온거임
		if (New.IsValid() && !Affected.Contains(New))
		{
			New->AddSlow(this, 1.0f - SlowRate);
		}
	}

	Affected = Now;
}
