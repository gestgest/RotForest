#include "Map/InfiniteMapGenerator.h"

#include "Map/RoadMath.h"

#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"

#include "Zones/CompanionSpawnZone.h"
#include "Zones/MoneyPadZone.h"
#include "Zones/GaugeZone.h"

#include "Characters/Neutral/GuardCharacter.h"
#include "Characters/Neutral/Villager.h"

// 마을 v1: 마을 안의 오브젝트 생성 (무기고, npc 같은거)
void AInfiniteMapGenerator::SetupVillage(bool bIsPOIChunk, FPOIInfo& POI, const FVector Center, FMapChunk& Chunk, FRandomStream& Stream)
{
	if (bIsPOIChunk && POI.bIsCenter && POI.Type == EPOIType::Village && VillagePadClass)
	{
		FActorSpawnParameters PadParams;
		PadParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		PadParams.Owner = this;

		// 발판 루트(트리거 박스, 반높이 100)가 바닥 위 Z 0~200을 덮도록 +100에 스폰 => 무기고 같은
		const FVector PadLoc = Center + FVector(0.f, 0.f, 100.f);
		if (AActor* Pad = GetWorld()->SpawnActor<AActor>(VillagePadClass, PadLoc, FRotator::ZeroRotator, PadParams))
		{
#if WITH_EDITOR
			Pad->SetFolderPath(TEXT("Spawned/Map"));
#endif
			Chunk.SpawnedActors.Add(Pad);

			if (ACompanionSpawnZone* CompanionZone = Cast<ACompanionSpawnZone>(Pad))
			{
				const int32 JobIndex = Stream.RandRange(0, static_cast<int32>(EJobType::Healer));
				CompanionZone->SetJobType(static_cast<EJobType>(JobIndex));
			}

			// 상태 복원: 이 마을에 저장된 상태(언로드 때 대피시킨 게이지/비용)가 있으면 새 발판에 주입.
			// 없으면 그대로 둠 — 처음 발견한 마을과 동일한 기본값.
			if (AMoneyPadZone* PadZone = Cast<AMoneyPadZone>(Pad))
			{
				FVillageState Saved;
				if (POIStateStore.TryGetPad(POI.CenterChunk, Saved))
				{
					PadZone->RestorePadState(Saved.MaxMoney, Saved.bConsumed);
					UE_LOG(LogTemp, Log, TEXT("[POIState] 복원: 청크(%d, %d) Paid %d / Max %d"),
						POI.CenterChunk.X, POI.CenterChunk.Y, Saved.PaidMoney, Saved.MaxMoney);
				}
			}
		}

		// 핵심 생성 함수들
		SpawnVillageGuards(Center, Chunk, Stream);
		SpawnVillagers(Center, Chunk);

		TArray<FVillageBuilding> Buildings;
		SpawnVillageStructures(Center, Chunk, Buildings);

		TArray<FVector> Gates;
		Gates = GetVillageGates(POI);
		SpawnVillageRoads(Center, Buildings, Gates, Chunk);
		SpawnVillageFence(Center, Gates, Chunk);

		// 사운드
		if (AActor* Audio = SpawnDecoActor(VillageAudioClass, Center, FRotator::ZeroRotator))
		{
			Chunk.SpawnedActors.Add(Audio);
		}
	}
}

// 경비병: 발판 주변 고정 자리에 배치. 랜덤 산포가 아니라 고정 레이아웃 — 재생성돼도 항상 같은 그림.
// 리더 없이 스폰하고 경비 모드를 켜서 "자리를 지키다 → 적 오면 교전 → 끝나면 복귀"로 동작.
void AInfiniteMapGenerator::SpawnVillageGuards(const FVector& Center, FMapChunk& Chunk, FRandomStream & Stream)
{
	if (!VillageGuardClass || VillageGuardCount <= 0)
	{
		return;
	}

	// 발판 대각선 네 모서리 자리 (VillageGuardCount만큼 앞에서부터 사용)
	static const FVector2D GuardPosts[4] = {
		FVector2D(1200.f, 1200.f), FVector2D(-1200.f, -1200.f),
		FVector2D(1200.f, -1200.f), FVector2D(-1200.f, 1200.f),
	};

	const int32 Count = FMath::Min(VillageGuardCount, 4);

	for (int32 i = 0; i < Count; i++)
	{
		// 캡슐 반높이(~90)만큼 띄워 바닥 위에 스폰
		const FVector GuardLoc = Center + FVector(GuardPosts[i].X, GuardPosts[i].Y, 92.f);
		const FTransform GuardTM(FRotator::ZeroRotator, GuardLoc);

		AGuardCharacter* Guard = GetWorld()->SpawnActorDeferred<AGuardCharacter>(
			VillageGuardClass, GuardTM, this, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

		if (!Guard)
		{
			continue;
		}

		const int32 JobIndex = Stream.RandRange(0, VillageGuardJobs.Num() - 1);
		if (VillageGuardJobs[JobIndex])
		{
			Guard->DefaultJobClass = VillageGuardJobs[JobIndex];
		}
		Guard->FinishSpawning(GuardTM);

		Guard->SetHomeLocation(GuardLoc);
#if WITH_EDITOR
		Guard->SetFolderPath(TEXT("Spawned/Map"));
#endif
		Chunk.SpawnedActors.Add(Guard); // 청크와 함께 언로드/재생성
	}
}

// 주민(비전투): 발판과 겹치지 않는 고정 자리에서 시작해 마을 중심 주변을 배회.
// 스폰 위치는 고정이지만 이후엔 각자 알아서 돌아다녀서 마을이 살아 보인다.
void AInfiniteMapGenerator::SpawnVillagers(const FVector& Center, FMapChunk& Chunk)
{
	if (!VillagerClass || VillagerCount <= 0)
	{
		return;
	}

	static const FVector2D VillagerPosts[6] = {
		FVector2D(0.f, 650.f), FVector2D(650.f, 0.f), FVector2D(0.f, -650.f),
		FVector2D(-650.f, 0.f), FVector2D(325.f, -325.f), FVector2D(-325.f, 325.f),
	};

	FActorSpawnParameters VillagerParams;
	VillagerParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	VillagerParams.Owner = this;

	const int32 Count = FMath::Min(VillagerCount, 6);
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector VillagerLoc = Center + FVector(VillagerPosts[i].X, VillagerPosts[i].Y, 92.f);
		AVillager* Villager = GetWorld()->SpawnActor<AVillager>(
			VillagerClass, VillagerLoc, FRotator::ZeroRotator, VillagerParams);
		if (!Villager)
		{
			continue;
		}

		// 배회 중심은 스폰 지점이 아니라 마을 중심 — 주민들이 마을 전체를 고루 돌아다닌다
		Villager->SetHomeLocation(Center);
#if WITH_EDITOR
		Villager->SetFolderPath(TEXT("Spawned/Map"));
#endif
		Chunk.SpawnedActors.Add(Villager);
	}
}

// 대장간(0) / 상점(1) / 교회(3) 앞에 기능 발판
void AInfiniteMapGenerator::SpawnBuildingZones(int32 MeshIndex, const FVector& Center, const FVector& StructureLoc, float StructureRadius, FMapChunk& Chunk)
{
	const FVector ToPlaza = (Center - StructureLoc).GetSafeNormal2D();
	const FVector Side(-ToPlaza.Y, ToPlaza.X, 0.f);
	const FRotator Rotation = ToPlaza.Rotation();

	const FVector Front = StructureLoc + ToPlaza * (StructureRadius + BuildingZoneGap) + FVector(0.f, 0.f, 100.f);

	switch (MeshIndex)
	{
	case 0: // 대장간
		SpawnBuildingZone(BlacksmithZoneClass, Front, Rotation, Chunk);
		break;
	case 1: // 상점
		SpawnBuildingZone(ShopBuyZoneClass, Front + Side * ShopZoneSideOffset, Rotation, Chunk);
		SpawnBuildingZone(ShopSellZoneClass, Front - Side * ShopZoneSideOffset, Rotation, Chunk);
		break;
	case 3: // 교회
		SpawnBuildingZone(ChurchZoneClass, Front, Rotation, Chunk);
		break;
	default:
		break;
	}
}


void AInfiniteMapGenerator::SpawnBuildingZone(TSubclassOf<AGaugeZone> ZoneClass, const FVector& Loc, const FRotator& Rotation, FMapChunk& Chunk)
{
	if (!ZoneClass)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;

	if (AGaugeZone* Gauge = GetWorld()->SpawnActor<AGaugeZone>(ZoneClass, Loc, Rotation, Params))
	{
#if WITH_EDITOR
		Gauge->SetFolderPath(TEXT("Spawned/Map"));
#endif
		Chunk.SpawnedActors.Add(Gauge);
	}
}


// 마을 외곽 링(반경 2400 — 영역 절반 3000 안쪽)에 구조물 6개.
// 스폰존이 있는 북쪽(0°)과 그 반대쪽 남쪽(180°)은 비워서 마을 안팎으로 길이 뚫린 것처럼 보이게 한다.
// 좌표는 경비병/주민처럼 고정 슬롯 — 슬롯당 메시 선택/스케일만 청크 시드로 살짝 흔든다(재생성해도 같은 그림).
void AInfiniteMapGenerator::SpawnVillageStructures(const FVector& Center, FMapChunk& Chunk, TArray<FVillageBuilding>& OutBuildings)
{
	OutBuildings.Reset();

	struct FVillageSlot
	{
		int32 MeshIndex;
		FVector2D Pos; // 광장으로부터 퍼센트 단위
		float Yaw;
	};
	static const FVillageSlot Slots[] = {
		{ 2, FVector2D(0.62f, -0.55f), 180.f }, // 선술집
		{ 4, FVector2D(0.62f,  0.00f), 180.f }, // 집
		{ 3, FVector2D(0.62f,  0.55f), 180.f }, // 교회
		{ 0, FVector2D(0.00f, -0.62f),  90.f }, // 대장간
		{ 1, FVector2D(0.00f,  0.62f), -90.f }, // 상점
		{ 5, FVector2D(-0.65f, -0.60f),   0.f }, // 오두막
		{ 5, FVector2D(-0.65f,  0.60f),   0.f }, // 오두막
	};

	constexpr float MeshFrontYaw = 0.f; // 메시 정면이 +X면 0 =>광장을 등지면 180

	const float Half = GetVillageHalfExtent(); // 퍼센트 단위의 cm

	for (const FVillageSlot& Slot : Slots)
	{
		if (!VillageStructureMeshes.IsValidIndex(Slot.MeshIndex))
		{
			continue;
		}
		UStaticMesh* Mesh = VillageStructureMeshes[Slot.MeshIndex];

		if (!Mesh)
		{
			continue;
		}

		const FVector Extent = Mesh->GetBounds().BoxExtent; // 건물 크기 (절반)
		const float FrontRadius = static_cast<float>(FMath::Max(Extent.X, Extent.Y));
		const float RoadRadius = static_cast<float>(FVector2D(Extent.X, Extent.Y).Size()); // 가운데에서 꼭지점 거리

		// 광장 위치 => 월드 위치
		const FVector Loc = Center + FVector(Slot.Pos.X * Half, Slot.Pos.Y * Half, 0.0);

		const FRotator Rotator(0.f, Slot.Yaw + MeshFrontYaw, 0.f); //?
		if (AStaticMeshActor* Structure = SpawnObstacleMesh(Mesh, Loc, Rotator, FVector::OneVector, nullptr))
		{
			Chunk.SpawnedActors.Add(Structure);
		}

		OutBuildings.Add({ Loc, RoadRadius });
		SpawnBuildingZones(Slot.MeshIndex, Center, Loc, FrontRadius, Chunk);
	}
}

// 마을 안 도로 생성 함수
void AInfiniteMapGenerator::SpawnVillageRoads(const FVector& Center, const TArray<FVillageBuilding>& Buildings, const TArray<FVector>& Gates, FMapChunk& Chunk)
{
	if (Gates.Num() == 0)
	{
		return;
	}

	// A* 바둑판 만들기
	const double Half = GetVillageHalfExtent();
	const double Cell = FMath::Max(50.0, static_cast<double>(VillageRoadCellSize));
	const int32 N = FMath::CeilToInt(2.0 * Half / Cell);
	const FVector Origin = Center - FVector(Half, Half, 0.0); //왼쪽 아래

	TArray<bool> Blocked;
	Blocked.Init(false, N * N);

	for (int32 i = 0; i < N * N; i++)
	{
		const FVector P = RoadMath::ToWorld(i, Origin, N, Cell);

		// 빌딩들 
		for (const FVillageBuilding& Building : Buildings)
		{
			// 칸에 빌딩이 있다면 (단 너무 가장자리에 빌딩이 있는 경우는 무시
			if (FVector::Dist2D(P, Building.Loc) < Building.Radius + RoadWidth * 0.5)
			{
				Blocked[i] = true;
				break;
			}
		}
	}

	// [경로] : 경로 하기전 세팅
	const int32 Goal = RoadMath::ToIndex(Center, Origin, N, Cell);
	const double PlazaRadius = GetVillagePlazaRadius();
	const int32 Stride = FMath::Max(1, FMath::RoundToInt(RoadSegmentLength / Cell)); // 점 간격

	TArray<bool> OnRoad;
	OnRoad.Init(false, N * N);
	TArray<FRoadSegment> Segments;
	TArray<int32> Path;

	for (int32 i = 0; i < Gates.Num(); i++)
	{
		const int32 Start = RoadMath::ToIndex(Gates[i], Origin, N, Cell);
		Blocked[Start] = false;
		// A* 로 길찾기
		if (!RoadMath::FindGridPath(N, Blocked, OnRoad, Start, Goal, Path))
		{
			// 길 못찾았다면
			continue;
		}
		TArray<FVector> Points;
		Points.Add(Gates[i]);

		for (int32 j = 1; j < Path.Num(); j++)
		{
			// stride 칸만 점으로 쓰고 나머지는 건너뛴다. => 도로의 점
			if (j % Stride != 0 && j != Path.Num() - 1)
			{
				continue;
			}
			const FVector P = RoadMath::ToWorld(Path[j], Origin, N, Cell);

			// 광장 안이면
			if (FVector::Dist2D(P, Center) < PlazaRadius)
			{
				// 광장 안 점이 아닌 그 광장바깥 아웃라인 쪽으로
				Points.Add(Center + (Points.Last() - Center).GetSafeNormal2D() * PlazaRadius);
				break;
			}
			Points.Add(P);
		}

		// path
		for (const int32 Index : Path)
		{
			OnRoad[Index] = true;
		}

		// 살짝 띄움. 도로마다 높이를 다르게 해서 한쪽만 보이도록
		const double LiftZ = FloorThickness * 0.5 + 2.0 + (i % 8) * 0.4;
		for (FVector& P : Points)
		{
			P.Z = LiftZ;
		}
		SpawnVillageLamps(Points, Buildings, Chunk);

		for (int32 j = 0; j < Points.Num() - 1; j++)
		{
			// prev, 현재, j + 1, next
			// 여기서 prev와 j + 1 start 탄젠트
			// 현재와 next는 end 탄젠트
			const FVector& Prev = Points[FMath::Max(j - 1, 0)];
			const FVector& Next = Points[FMath::Min(j + 2, Points.Num() - 1)];

			FRoadSegment Segment;
			Segment.Start = Points[j];
			Segment.End = Points[j + 1];
			Segment.StartTangent = (Points[j + 1] - Prev) * (j != 0 ? 0.5 : 1.0); // (전 값 + 후 값) / 2
			Segment.EndTangent = (Next - Points[j]) * (j + 2 < Points.Num() ? 0.5 : 1.0); // 

			Segment.bOwned = true;
			Segments.Add(Segment);
		}
	}

	SpawnRoad(Segments, Chunk);
}

void AInfiniteMapGenerator::SpawnVillageFence(const FVector& Center, const TArray<FVector>& Gates, FMapChunk& Chunk)
{
	if (!VillageFenceMesh)
	{
		return;
	}

	const double Half = GetVillageHalfExtent() - VillageFenceInset;
	const double MeshLength = VillageFenceMesh->GetBounds().BoxExtent.X * 2.0f; // 울타리의 긴 부분
	const FVector MeshCenter = VillageFenceMesh->GetBounds().Origin; // 피벗 → 메시 중심

	if (Half <= 0.0 || MeshLength <= 1.0)
	{
		return;
	}

	const int32 Count = FMath::Max(1, FMath::RoundToInt(2.0 * Half / MeshLength));
	const double ScaleX = (2.0 * Half / Count) / MeshLength;


	// 입구를 울타리 선 위로 옮긴다
	TArray<FVector> FenceGates;
	for (const FVector& Gate : Gates)
	{
		FVector Offset = Gate - Center;
		if (FMath::Abs(Offset.X) > FMath::Abs(Offset.Y))
		{
			Offset.X = FMath::Sign(Offset.X) * Half;
		}
		else
		{
			Offset.Y = FMath::Sign(Offset.Y) * Half;
		}
		FenceGates.Add(Center + Offset);
	}

	// 마을 4꼭지점
	const FVector Corners[4] = {
		Center + FVector(-Half, -Half, 0.0),
		Center + FVector(Half, -Half, 0.0),
		Center + FVector(Half,  Half, 0.0),
		Center + FVector(-Half,  Half, 0.0),
	};

	//
	for (int32 i = 0; i < 4; i++)
	{
		const FVector& From = Corners[i];
		const FVector& To = Corners[(i + 1) % 4];
		const FRotator R(0.f, (To - From).Rotation().Yaw, 0.f);

		for (int32 j = 0; j < Count; j++)
		{
			const FVector Loc = FMath::Lerp(From, To, (j + 0.5) / Count);

			bool bNearGate = false;
			for (const FVector& Gate : Gates)
			{
				// 입구 근처는 비운다.
				if (FVector::Dist2D(Loc, Gate) < VillageFenceGateGap)
				{
					bNearGate = true;
					break;
				}
			}
			if (bNearGate)
			{
				continue;
			}
			const FVector SpawnLoc = Loc - R.RotateVector(FVector(MeshCenter.X * ScaleX, MeshCenter.Y, 0.0));
			if (AStaticMeshActor* Fence =
				SpawnObstacleMesh(VillageFenceMesh, SpawnLoc, R, FVector(ScaleX, 1.0, 1.0), nullptr))
			{
				Chunk.SpawnedActors.Add(Fence);
			}
		}
	}
}

// 마을 입구 장식물 생성
void AInfiniteMapGenerator::SpawnVillageGates(const TArray<FRoadSegment>& Segments, FMapChunk& Chunk)
{
	if (!VillageGatePostMesh)
	{
		return;
	}

	for (const FRoadSegment& Seg : Segments)
	{
		if (!Seg.bGate || !Seg.bOwned)
		{
			continue;
		}

		// 도로 기울기
		const FVector Dir = (Seg.End - Seg.Start).GetSafeNormal2D();
		const FVector Side(-Dir.Y, Dir.X, 0.0); // 직각
		const FVector Mid((Seg.Start.X + Seg.End.X) * 0.5, (Seg.Start.Y + Seg.End.Y) * 0.5, 0.0f);

		const float Offset = RoadWidth * 0.5f + VillageGatePostGap;
		const FRotator Rotator(0.f, Dir.Rotation().Yaw, 0.f);

		for (const float Sign : {1.f, -1.f})
		{
			const FVector Loc = Mid + Side * (Offset * Sign);

			if (AStaticMeshActor* Post = SpawnObstacleMesh(VillageGatePostMesh, Loc, Rotator, FVector::OneVector, nullptr))
			{
				Chunk.SpawnedActors.Add(Post);
			}
		}
	}
}

void AInfiniteMapGenerator::SpawnVillageLamps(const TArray<FVector>& Points, const TArray<FVillageBuilding>& Buildings, FMapChunk& Chunk)
{
	if (!VillageLampClass || Points.Num() < 2)
	{
		return;
	}

	const double Side = RoadWidth * 0.5 + VillageLampRoadGap; // road side
	const double Z = FloorThickness * 0.5;
	double Walked = VillageLampSpacing * 0.5;
	int32 Count = 0;

	for (int32 i = 0; i < Points.Num() - 1; i++)
	{
		const FVector A(Points[i].X, Points[i].Y, Z);
		const FVector B(Points[i + 1].X, Points[i + 1].Y, Z);

		const double Len = FVector::Dist2D(A, B);
		const FVector Dir = (B - A).GetSafeNormal2D();
		const FVector Right(-Dir.Y, Dir.X, 0.0);

		// 도로 선분은 일정하지 않아서 일정하게 하려면 따로 while문 써야함
		// 이거 넣어야지 
		while (Walked <= Len)
		{
			const double Sign = (Count % 2 == 0) ? 1.0 : -1.0;
			const FVector Loc = A + Dir * Walked + Right * (Side * Sign);
			Count++;
			Walked += VillageLampSpacing;

			// 건물과 겹치면 건너뛴다.
			bool bHitBuilding = false;
			for (const FVillageBuilding& Building : Buildings)
			{
				if (FVector::Dist2D(Loc, Building.Loc) < Building.Radius)
				{
					bHitBuilding = true;
					break;
				}
			}
			if (bHitBuilding)
			{
				continue;
			}

			const FRotator R(0.f, (Right * -Sign).Rotation().Yaw, 0.f);

			if (AActor* Lamp = SpawnDecoActor(VillageLampClass, Loc, R))
			{
				Chunk.SpawnedActors.Add(Lamp);
			}
		}
		Walked -= Len;
	}
}

// 참고로 도로 계산 자체는 두번한다. 이거 좀 개선하고 싶은데
TArray<FVector> AInfiniteMapGenerator::GetVillageGates(const FPOIInfo& POI)
{
	TArray<FVector> Result;
	const int32 RadiusChunk = GetPOIRadiusInChunks();
	for (int32 i = -RadiusChunk; i <= RadiusChunk; i++)
	{
		for (int32 j = -RadiusChunk; j <= RadiusChunk; j++)
		{
			TArray<FRoadSegment> Segments;
			Segments = GetRoadSegmentsInChunk(POI.CenterChunk + FIntPoint(j, i));

			for (const FRoadSegment& Segment : Segments)
			{
				if (!Segment.bGate)
				{
					continue;
				}

				FPOIInfo StartPOI, EndPOI;

				// IsInVillage
				const bool bStartIn = GetPOIAtChunk(WorldToChunk(Segment.Start), StartPOI) && StartPOI.CenterChunk == POI.CenterChunk;
				const bool bEndIn = GetPOIAtChunk(WorldToChunk(Segment.End), EndPOI) && EndPOI.CenterChunk == POI.CenterChunk;

				if (!bStartIn && !bEndIn)
				{
					continue;
				}
				const FVector Inner = bStartIn ? Segment.Start : Segment.End;

				bool bDuplicate = false;

				// 빈 중복 제외
				for (const FVector& Gate : Result)
				{
					if (FVector::DistSquared2D(Gate, Inner) < 1.0)
					{
						bDuplicate = true;
						break;
					}
				}
				if (!bDuplicate)
				{
					Result.Add(Inner);
				}

			}
		}
	}
	return Result;
}
