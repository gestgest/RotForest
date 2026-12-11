#include "Map/InfiniteMapGenerator.h"
#include "Map/RoadMath.h"
#include "Components/SplineMeshComponent.h"

void AInfiniteMapGenerator::SpawnRoad(const TArray<FRoadSegment>& Segments, FMapChunk& Chunk)
{

	// null 체크
	if (!RoadMesh || !GetWorld())
	{
		return;
	}

	// 도로지역 아니면 안그림
	bool bHasOwned = false;
	for (const FRoadSegment& Seg : Segments)
	{
		if (Seg.bOwned)
		{
			bHasOwned = true;
			break;
		}
	}
	if (!bHasOwned)
	{
		return;
	}

	// 소환
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;

	AActor* RoadActor = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
	if (!RoadActor)
	{
		return;
	}

	USceneComponent* Root = NewObject<USceneComponent>(RoadActor, TEXT("Root"));
	RoadActor->SetRootComponent(Root);
	Root->RegisterComponent();

#if WITH_EDITOR
	RoadActor->SetFolderPath(TEXT("Spawned/Road"));
#endif

	const float WidthScale = RoadWidth / FMath::Max(1.f, RoadMeshBaseSize);

	for (const FRoadSegment& Seg : Segments)
	{
		if (!Seg.bOwned)
		{
			continue;
		}

		// 설정
		USplineMeshComponent* Piece = NewObject<USplineMeshComponent>(RoadActor);
		Piece->SetMobility(EComponentMobility::Movable);
		Piece->SetStaticMesh(RoadMesh);
		if (RoadMaterial)
		{
			Piece->SetMaterial(0, RoadMaterial);
		}

		// 구부리기
		Piece->SetForwardAxis(ESplineMeshAxis::X, false);
		Piece->SetStartAndEnd(Seg.Start, Seg.StartTangent, Seg.End, Seg.EndTangent, false);
		Piece->SetStartScale(FVector2D(WidthScale, 1.f), false); // 폭 설정
		Piece->SetEndScale(FVector2D(WidthScale, 1.f), false); // 폭 설정

		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetCanEverAffectNavigation(false);
		Piece->SetCastShadow(false);

		Piece->SetupAttachment(Root); // 부모 설정
		Piece->RegisterComponent(); // 월드에 등록(랜더링)
		Piece->UpdateMesh();
	}

	Chunk.SpawnedActors.Add(RoadActor);
}

TArray<FRoadSegment> AInfiniteMapGenerator::GetRoadSegmentsInChunk(const FIntPoint& Coord) const
{
	TArray<FRoadSegment> Result;

	const FIntPoint Region = ChunkToRegion(Coord);
	// Coord위치의 (1,1) 청크 박스 => 그릴 박스
	const FBox2D ChunkBox(
		FVector2D(Coord.X * ChunkSize, Coord.Y * ChunkSize),
		FVector2D((Coord.X + 1) * ChunkSize, (Coord.Y + 1) * ChunkSize));

	// 지울 박스
	const FBox2D NearBox = ChunkBox.ExpandBy(RoadWidth + RoadSegmentLength);

	TArray<FVector> Points;

	// 3x3
	for (int32 dy = -1; dy <= 1; dy++)
	{
		for (int32 dx = -1; dx <= 1; dx++)
		{
			const FIntPoint From = Region + FIntPoint(dx, dy);
			const FIntPoint Targets[2] = { From + FIntPoint(1,0), From + FIntPoint(0,1) };

			for (const FIntPoint& To : Targets)
			{
				BuildRoadEdge(From, To, Points); //

				for (int32 i = 0; i < Points.Num() - 1; i++)
				{
					const FVector& P0 = Points[i];
					const FVector& P1 = Points[i + 1];
					const FVector Mid = (P0 + P1) / 2;

					// Near 밖이면 버린다.
					if (!NearBox.IsInside(FVector2D(Mid)))
					{
						continue;
					}

					// 입구 = 한쪽 끝만 마을 안
					FPOIInfo POI_00, POI_01;
					const bool bPO_Village = GetPOIAtChunk(WorldToChunk(P0), POI_00) && POI_00.Type == EPOIType::Village;
					const bool bP1_Village = GetPOIAtChunk(WorldToChunk(P1), POI_01) && POI_01.Type == EPOIType::Village;

					// POI 안은 입구 조각만 남긴다 => 마을 안쪽은 SpawnVillageRoads가 깐다
					const FIntPoint MidChunk = WorldToChunk(Mid);
					FPOIInfo MidPOI;
					if (GetPOIAtChunk(MidChunk, MidPOI) && bPO_Village == bP1_Village)
					{
						continue;
					}

					const FVector& Prev = Points[FMath::Max(i - 1, 0)];
					const FVector& Next = Points[FMath::Min(i + 2, Points.Num() - 1)];

					FRoadSegment Seg;
					Seg.Start = P0;
					Seg.End = P1;
					Seg.StartTangent = (P1 - Prev) * (i > 0 ? 0.5 : 1.0);
					Seg.EndTangent = (Next - P0) * (i + 2 < Points.Num() ? 0.5 : 1.0);
					Seg.bOwned = (MidChunk == Coord);
					Seg.bGate = (bPO_Village != bP1_Village);

					Result.Add(Seg);
				}
			}
		}
	}
	return Result;
}

// 점 계산 반환 (거의 마을과 마을 사이 느낌)
void AInfiniteMapGenerator::BuildRoadEdge(const FIntPoint& RegionA, const FIntPoint& RegionB, TArray<FVector>& OutPoints) const
{
	OutPoints.Reset();

	// 청크 사이즈 기준

	const FVector A = GetRoadNode(RegionA); // 도로의 첫 부분
	const FVector B = GetRoadNode(RegionB); // 도로의 마지막 부분

	// 생존자 편향
	// 예를 들어 r값을 청크에도 똑같은 공식으로 하면 r이 0.7이상인 경우 값은 높은 확률로 r값에 비례해 높을 수 밖에 없다.
	// 그래서 다르게 한다
	const uint32 Hash = HashCombine(
		HashCombine(GetTypeHash(RegionA), GetTypeHash(RegionB)),
		HashCombine(static_cast<uint32>(GlobalSeed), 0x52A4D11u));
	FRandomStream Stream(static_cast<int32>(Hash));

	const FVector Dir = (B - A).GetSafeNormal2D(); // A -> B
	const FVector Side(-Dir.Y, Dir.X, 0.0);

	// 제어점 A - 여러가지 점 -> B
	TArray<FVector> Ctrl;
	Ctrl.Add(A);
	const int32 N = FMath::Max(0, RoadWigglePoints);
	for (int32 i = 1; i <= N; i++)
	{
		const double T = static_cast<double>(i) / (N + 1); // A와 B의 구간
		const double Offset = Stream.FRandRange(-RoadWiggleAmplitude, RoadWiggleAmplitude);
		Ctrl.Add(FMath::Lerp(A, B, T) + Side * Offset);
	}
	Ctrl.Add(B);

	// 촘촘한 곡선 => 마을과 마을 사이 16개의 마디
	const int32 Steps = 16;
	TArray<FVector> Dense;
	for (int32 s = 0; s < Ctrl.Num() - 1; s++)
	{
		const FVector& P0 = Ctrl[FMath::Max(s - 1, 0)];
		const FVector& P1 = Ctrl[s];
		const FVector& P2 = Ctrl[s + 1];
		const FVector& P3 = Ctrl[FMath::Min(s + 2, Ctrl.Num() - 1)];

		// 단계 나누기
		for (int32 k = 0; k < Steps; k++)
		{
			Dense.Add(RoadMath::CatmullRom(P0, P1, P2, P3, static_cast<double>(k) / Steps));
		}
	}
	Dense.Add(B); //마지막 점

	// 세심한 말뚝박이? => 이거는 한번 다시 분석. 이해가 살짝 힘드네
	const double SegLen = FMath::Max(50.0, static_cast<double>(RoadSegmentLength));
	OutPoints.Add(A);
	double Remain = SegLen; // 현재 값
	for (int32 i = 1; i < Dense.Num(); i++)
	{
		FVector From = Dense[i - 1];
		const FVector To = Dense[i];
		double Len = FVector::Dist(From, To);

		while (Len >= Remain)
		{
			From += (To - From).GetSafeNormal() * Remain;
			OutPoints.Add(From);
			Len -= Remain;
			Remain = SegLen;
		}
		Remain -= Len;
	}
	// 마지막은 정확히 B
	if (FVector::Dist(OutPoints.Last(), B) > SegLen * 0.3)
	{
		OutPoints.Add(B);
	}
	else
	{
		OutPoints.Last() = B;
	}

	// 살짝 띄움 => 땅과 도로 똑같이 0이면 겹쳐서 디자인적으로 깨짐
	const double LiftZ = FloorThickness * 0.5 + 2.0 + Stream.RandRange(0, 7) * 0.4;
	for (FVector& P : OutPoints)
	{
		P.Z = LiftZ;
	}

}

// 도로가 모이는 지점(교차로)을 반환
FVector AInfiniteMapGenerator::GetRoadNode(const FIntPoint& RegionCoord) const
{
	const int32 Size = FMath::Max(2, RegionSizeInChunks);
	const FPOIInfo Info = GetPOIForRegion(RegionCoord);

	// 중심 POI를 기준으로. 만약 아니면 그냥 리전 중간?
	const FIntPoint(NodeChunk) = Info.bHasPOI ?
		Info.CenterChunk : FIntPoint(RegionCoord.X * Size + Size / 2, RegionCoord.Y * Size + Size / 2);

	// 청크 사이즈로 변환
	return FVector((NodeChunk.X + 0.5) * ChunkSize, (NodeChunk.Y + 0.5) * ChunkSize, 0.0);
}
