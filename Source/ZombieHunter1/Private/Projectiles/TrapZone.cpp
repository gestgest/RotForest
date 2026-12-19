#include "Projectiles/TrapZone.h"
#include "Characters/CombatCharacter.h"
#include "Components/DecalComponent.h"


ATrapZone::ATrapZone()
{
	Decal = CreateDefaultSubobject<UDecalComponent>(TEXT("Decal"));
	Decal->SetupAttachment(RootComponent);
	Decal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));

	Radius = 120.f;
	Duration = 15.f;
	Interval = 0.1f;
	DebugColor = FColor::Orange;
}

void ATrapZone::BeginPlay()
{
	Super::BeginPlay();

	ArmLeft = ArmTime;

	// 데칼 크기 => Begin에서 해야 BP Radius 반영
	Decal->DecalSize = FVector(100.f, Radius, Radius);
	Decal->MarkRenderStateDirty();
}

void ATrapZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if(ACombatCharacter* Target = Rooted.Get())
	{
		Target->RemoveSlow(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ATrapZone::OnZoneTick(const TArray<ACombatCharacter*>& Inside)
{
	if (bTriggered)
	{
		return;
	}

	if (ArmLeft > 0.f)
	{
		ArmLeft -= Interval;
		return;
	}

	if (Inside.Num() == 0)
	{
		return;
	}

	bTriggered = true;
	ACombatCharacter* Target = Inside[0];
	Target->AddHP(-Damage);
	Target->AddSlow(this, 0.f);
	Rooted = Target;

	Decal->SetVisibility(false);
	SetLifeSpan(SlowDuration);
}
