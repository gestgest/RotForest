#include "Map/RoadMath.h"
#include "Algo/Reverse.h"


namespace
{
	// 우선순위 큐로 bfs 탐색 돌리는 느낌
	struct FOpen
	{
		int32 Index;
		float Dis; // 지금까지 비용 + 남은 거리 추정
		bool operator < (const FOpen& Open) const
		{
			return this->Dis < Open.Dis;
		}
	};

	// goal까지의 거리 => 그러나 대각선 직진만 가능한 => 미래 예측
	float RoadHeuristic(int32 Index, int32 N, int32 GoalX, int32 GoalY)
	{
		const int32 DX = FMath::Abs(Index % N - GoalX);
		const int32 DY = FMath::Abs(Index / N - GoalY);
		return FMath::Max(DX, DY) + 0.414f * FMath::Min(DX, DY);
	}
}


namespace  RoadMath
{
	// P는 지나가야 할 점(앞 현재 뒤) => 마을, 역병마을
	// T는 그 P1 P2의 비율

	// P(T) = a + b·T + c·T² + d·T³
	// 부드러운 곡선 방정식 
	// ㄴ 점을 무조건 지나가야한다면 이거. 만약 곡선 조절에 신경쓰고싶다면 베지어 곡선
	FVector CatmullRom(const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3, double T)
	{
		const double T2 = T * T;
		const double T3 = T2 * T;
		return 0.5 * ((2.0 * P1)
			+ (P2 - P0) * T
			+ (2.0 * P0 - 5.0 * P1 + 4.0 * P2 - P3) * T2
			+ (3.0 * P1 - P0 - 3.0 * P2 + P3) * T3);
	}


	//A* Path == 미래 예측형 bfs
	bool FindGridPath(int32 N, const TArray<bool>& Blocked,
		const TArray<bool>& OnRoad, int32 Start, int32 Goal, TArray<int32>& OutPath)
	{
		OutPath.Reset();

		// 목적지 위치			
		const int32 GoalX = Goal % N;
		const int32 GoalY = Goal / N;

		// 2차 배열인 척 하는 1차 배열
		TArray<float> Graph; // start에서 실제 비용
		Graph.Init(TNumericLimits<float>::Max(), N * N);

		TArray<int32> Parent; // 어느 칸에서 왔는지
		Parent.Init(INDEX_NONE, N * N);

		TArray<bool> IsVisited;
		IsVisited.Init(false, N * N);

		TArray<FOpen> OpenQueue;
		// 시작점 세팅
		Graph[Start] = 0.f;
		OpenQueue.HeapPush(FOpen{ Start, RoadHeuristic(Start, N, GoalX, GoalY) });

		// 우 좌 하 상 오른쪽아래 오른쪽위 왼쪽아래 왼쪽위
		static const int32 DirX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
		static const int32 DirY[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };

		int32 Found = INDEX_NONE; // -1

		while (OpenQueue.Num() > 0)
		{
			FOpen Current;
			OpenQueue.HeapPop(Current);

			// 방문했다면
			if (IsVisited[Current.Index])
			{
				continue;
			}
			// 값은 이미 처리
			IsVisited[Current.Index] = true;

			// 도착한 경우. 또는 미리 깐 도로 합류 
			// ㄴ 이 함수는 여러번 호출된다. OnRoad는 전 함수에서 물려받은 유산느낌
			if (Goal == Current.Index || OnRoad[Current.Index])
			{
				Found = Current.Index;
				break;
			}

			const int32 X = Current.Index % N;
			const int32 Y = Current.Index / N;

			// 우 좌 하 상 오른쪽아래 오른쪽위 왼쪽아래 왼쪽위
			for (int32 i = 0; i < 8; i++)
			{
				const int32 NewX = X + DirX[i];
				const int32 NewY = Y + DirY[i];

				// 서쪽 or 동쪽에 갈 곳이 없음
				// 북쪽 or 남쪽에 갈 곳이 없음
				if (NewX < 0 || NewX >= N || NewY < 0 || NewY >= N)
				{
					continue;
				}

				const int32 Next_Index = NewY * N + NewX;

				// 건물에 막혔는지 또는 방문했는지
				if (Blocked[Next_Index] || IsVisited[Next_Index])
				{
					continue;
				}

				// 대각선이 가능한지
				const bool bCanDiagonal = (i >= 4);
				if (bCanDiagonal && (Blocked[Y * N + NewX] || Blocked[NewY * N + X]))
				{
					continue;
				}

				//  Cost[Next_Index]는 구불길을 위한 랜덤값
				const float NewCost = Graph[Current.Index] + (bCanDiagonal ? 1.414f : 1.0f);

				// bfs와 A*Path와 다른점. 여기에 값 결정하고 queue에 넣는다.
				if (Graph[Next_Index] > NewCost)
				{
					Graph[Next_Index] = NewCost;
					Parent[Next_Index] = Current.Index;
					OpenQueue.HeapPush(FOpen{ Next_Index, NewCost + RoadHeuristic(Next_Index, N, GoalX, GoalY) });
				}
			}
		}

		if (Found == INDEX_NONE)
		{
			return false;
		}

		// Parent를 이용한 경로 추적
		for (int32 i = Found; i != INDEX_NONE; i = Parent[i])
		{
			OutPath.Add(i);
		}
		Algo::Reverse(OutPath); // 경로를 저장
		return true;
	}


	// 음수에서도 내림으로 떨어지는 정수 나눗셈 (C++ 기본 나눗셈은 0 방향 절삭이라 -1/8 = 0이 됨)
	int32 FloorDiv(int32 A, int32 B)
	{
		int32 Q = A / B;
		if ((A % B != 0) && ((A < 0) != (B < 0)))
		{
			--Q;
		}
		return Q;
	}

	int32 ToIndex(const FVector& P, const FVector& Origin, int32 N, double Cell)
	{
		const int32 X = FMath::Clamp(FMath::FloorToInt((P.X - Origin.X) / Cell), 0, N - 1);
		const int32 Y = FMath::Clamp(FMath::FloorToInt((P.Y - Origin.Y) / Cell), 0, N - 1);
		return Y * N + X;
	}
	// 칸 번호를 월드 좌표로
	FVector ToWorld(int32 Index, const FVector& Origin, int32 N, double Cell)
	{
		return FVector(Origin.X + (Index % N + 0.5) * Cell, Origin.Y + (Index / N + 0.5) * Cell, 0.0);
	}
}
