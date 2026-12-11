#pragma once

#include "CoreMinimal.h"

class AAIController;
class AActor;

enum class ERangedAction : uint8
{
	Approach, // 다가가기
	Retreat, // 물러가기
	Hold  // 쏴라
};

namespace RangedAction
{
	// 결정 + 이동 명령
	ERangedAction Update(AAIController* AI, AActor* Self, AActor* Target, float Range, float KeepAway, float RetreatStep);

	// ㄴ 거리보고 판단 상태 결정
	ERangedAction Decide(float Dist, float Range, float KeepAway);

	// 뒤로가기 시도
	bool TryRetreat(AAIController* AI, AActor* Self, AActor* Target, float RetreatStep);
}
