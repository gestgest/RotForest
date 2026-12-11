#include "AI/RangedAction.h"

#include "AIController.h"
#include "NavigationSystem.h"

namespace RangedAction
{
	ERangedAction Update(AAIController* AI, AActor* Self, AActor* Target, float Range, float KeepAway, float RetreatStep)
	{
		if (!AI || !Self || !Target)
		{
			return ERangedAction::Hold;
		}

		const float Dist = FVector::Dist(Self->GetActorLocation(), Target->GetActorLocation());
		ERangedAction Move = Decide(Dist, Range, KeepAway);

		// 만약 뒤로 가야하는데 갈곳이 없다면
		if (Move == ERangedAction::Retreat && !TryRetreat(AI, Self, Target, RetreatStep))
		{
			Move = ERangedAction::Hold;
		}

		if (Move == ERangedAction::Approach)
		{
			// 사거리 80%에서 멈추기
			AI->MoveToActor(Target, Range * 0.8f, false);
		}
		else if (Move == ERangedAction::Hold)
		{
			AI->StopMovement();
		}
		return Move;
	}

	ERangedAction Decide(float Dist, float Range, float KeepAway)
	{
		// 멀다
		if (Dist > Range)
		{
			return ERangedAction::Approach;
		}
		// 가깝다
		if (KeepAway > 0.f && Dist < KeepAway)
		{
			return ERangedAction::Retreat;
		}
		// 쏴라
		return ERangedAction::Hold;
	}

	// 시도하고 직접 뒤로감
	bool TryRetreat(AAIController* AI, AActor* Self, AActor* Target, float RetreatStep)
	{
		// 적 -> 나
		FVector Away = Self->GetActorLocation() - Target->GetActorLocation();
		Away.Z = 0.f;

		if (!Away.Normalize())
		{
			Away = -Self->GetActorForwardVector();
		}

		UNavigationSystemV1* Nav = UNavigationSystemV1::GetNavigationSystem(Self->GetWorld());
		FNavLocation NavPoint;
		const FVector Desired = Self->GetActorLocation() + Away * RetreatStep;

		if (!Nav || !Nav->ProjectPointToNavigation(Desired, NavPoint, FVector(100.f, 100.f, 300.f)))
		{
			return false;
		}

		AI->MoveToLocation(NavPoint.Location, 50.f);
		return true;
	}
}
