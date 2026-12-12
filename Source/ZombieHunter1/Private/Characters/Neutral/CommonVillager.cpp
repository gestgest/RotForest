#include "Characters/Neutral/CommonVillager.h"
#include "AIController.h"

#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"

void ACommonVillager::BeginPlay()
{
	Super::BeginPlay();

	WaitRemaining = FMath::FRandRange(0.f, WaitTimeMax);
}

void ACommonVillager::UpdateBehavior(float DeltaTime)
{
	// 이동 중인 경우 => 시간을 세지 않는다.
	if (AICon && AICon->GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		return;
	}

	WaitRemaining -= DeltaTime;
	if (WaitRemaining <= 0.f)
	{
		PickNewWanderPoint();
		WaitRemaining = FMath::FRandRange(WaitTimeMin, WaitTimeMax);
	}
}

void ACommonVillager::OnFleeEnded()
{
	if (AICon)
	{
		AICon->StopMovement();
	}
	WaitRemaining = FMath::FRandRange(WaitTimeMin, WaitTimeMax);
}
void ACommonVillager::PickNewWanderPoint()
{
	if (!AICon)
	{
		return;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSys)
	{
		return;
	}

	FNavLocation Out;
	if (NavSys->GetRandomReachablePointInRadius(HomeLocation, WanderRadius, Out))
	{
		AICon->MoveToLocation(Out);
	}

}
