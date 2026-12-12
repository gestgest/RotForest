#include "Characters/Neutral/BuildingNpc.h"
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"

void ABuildingNpc::BeginPlay()
{
	Super::BeginPlay();

	HomeLocation = GetActorLocation();
	HomeRotation = GetActorRotation();
}

bool ABuildingNpc::CanTalk() const
{
	// 도망가지 않고 자기 위치인 경우
	return !bFleeing && FVector::Dist2D(GetActorLocation(), HomeLocation) <= 150.f;
}

void ABuildingNpc::UpdateBehavior(float DeltaTime)
{
	if (!AICon)
	{
		return;
	}

	if (AICon->GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		return;
	}

	// 밀려났으면 복귀
	if (FVector::Dist2D(GetActorLocation(), HomeLocation) > 50.f)
	{
		AICon->MoveToLocation(HomeLocation, 20.f);
		return;
	}

	// 집 도착
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), HomeRotation, DeltaTime, 5.0f));
}

void ABuildingNpc::OnFleeEnded()
{
	if (AICon)
	{
		AICon->MoveToLocation(HomeLocation, 20.f);
	}
}
