#pragma once
#include "CoreMinimal.h"

namespace RoadMath
{
	// P(T) = a + b·T + c·T² + d·T³
	// 부드러운 곡선 방정식
	FVector CatmullRom(const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3, double T);


	//A* Path == 미래 예측형 bfs
	bool FindGridPath(int32 N, const TArray<bool>& Blocked,
		const TArray<bool>& OnRoad, int32 Start, int32 Goal, TArray<int32>& OutPath);

	int32 FloorDiv(int32 A, int32 B);

	int32 ToIndex(const FVector& P, const FVector& Origin, int32 N, double Cell);

	// 칸 번호를 월드 좌표로
	FVector ToWorld(int32 Index, const FVector& Origin, int32 N, double Cell);
}
