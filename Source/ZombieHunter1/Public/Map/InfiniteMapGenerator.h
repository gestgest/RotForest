// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Map/POIState.h" 
#include "InfiniteMapGenerator.generated.h"

class UStaticMesh;
class UMaterialInterface;

class AStaticMeshActor;
class APawn;
class ANavMeshBoundsVolume;

class AVillager;
class AGuardCharacter;
class AGaugeZone;

class UJobComponent;


USTRUCT()
struct FMapChunk // 한 청크가 스폰한 액터 묶음 
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<AActor>> SpawnedActors;
};

// POI(특수 지역) 종류
enum class EPOIType : uint8
{
	Village,		// 마을
	PlagueVillage,	// 역병마을
};



// 리전 하나의 POI 정보
struct FPOIInfo
{
	bool bHasPOI = false;
	FIntPoint CenterChunk = FIntPoint::ZeroValue;	// POI 중심 청크 좌표 (리전 로컬 아님, 전역 청크 좌표)
	EPOIType Type = EPOIType::Village;
	bool bIsCenter = false;	  //질의한 청크가 POI 중심 청크인지
};

struct FRoadSegment 
{
	FVector Start = FVector::ZeroVector;
	FVector StartTangent = FVector::ZeroVector; // 휘어지는 정도 => 적으면 직선, 중간은 곡선, 많으면 직각느낌
	FVector End = FVector::ZeroVector;
	FVector EndTangent = FVector::ZeroVector; // 휘어지는 정도
	bool bOwned = false; // 중점이 이 청크 안 => 이 청크가 스폰
	bool bGate = false; // 마을 끝 자락 입구인지
};

//APath 피하는 용도
struct FVillageBuilding
{
	FVector Loc = FVector::ZeroVector;
	float Radius = 0.f;
};

// 플레이어를 따라다니며 주변 청크를 동적으로 생성/제거하는 무한 맵 생성기.
UCLASS()
class ZOMBIEHUNTER1_API AInfiniteMapGenerator : public AActor
{
	GENERATED_BODY()

public:
	AInfiniteMapGenerator();
	virtual void Tick(float DeltaTime) override;


private:
	void UpdateChunks(const FIntPoint& Center);
	void GenerateChunk(const FIntPoint& Coord); //핵심
	void UnloadChunk(const FIntPoint& Coord);

protected:
	virtual void BeginPlay() override;

private:
	//[Generate 함수]
	//청크가 생성될때 실행된다.
	void SetupFloor(const FVector& Center, FMapChunk& Chunk, FPOIInfo& POI, bool bIsPOIChunk);

	AStaticMeshActor* SpawnObstacleMesh(UStaticMesh* Mesh, const FVector& Location,
		const FRotator& Rotation, const FVector& Scale, UMaterialInterface* OverrideMat);

	// 장애물 배치
	void SpawnObstacles(FRandomStream& Stream, FMapChunk& Chunk, FVector Origin, bool bIsPOIChunk, const TArray<FRoadSegment> & RoadSegments);

	void SpawnFog();
	void UpdateFogToPlayer(const FIntPoint& CenterChunk);

	// [마을]
	void SetupVillage(bool bIsPOIChunk, FPOIInfo& POI, const FVector Center, FMapChunk& Chunk, FRandomStream& Stream);
	void SpawnVillageStructures(const FVector& Center, FMapChunk& Chunk, TArray<FVillageBuilding>& OutBuildings);
	void SpawnVillageRoads(const FVector& Center, const TArray<FVillageBuilding>& Buildings, const TArray<FVector>& Gates, FMapChunk& Chunk);
	void SpawnVillageFence(const FVector& Center, const TArray<FVector>& Gates, FMapChunk& Chunk);
	void SpawnVillageGuards(const FVector& Center, FMapChunk& Chunk, FRandomStream& Stream);
	void SpawnVillagers(const FVector& Center, FMapChunk& Chunk);
	void SpawnBuildingZones(int32 MeshIndex, const FVector& Center, const FVector& StructureLoc, float StructureRadius, FMapChunk& Chunk);
	void SpawnBuildingZone(TSubclassOf<AGaugeZone> ZoneClass, const FVector& Loc, const FRotator& Rot, FMapChunk& Chunk);
	// void SpawnStructureNpc(int32 MeshIndex, const FVector& StructureLoc, float StructureRadius, float FrontYaw, FMapChunk& Chunk);
	
	void SpawnGrass(const FIntPoint& Coord, FMapChunk& Chunk, const FVector& Origin, const TArray<FRoadSegment>& RoadSegments);
	void SpawnRoad(const TArray<FRoadSegment>& Segments, FMapChunk& Chunk);
	void SpawnVillageGates(const TArray<FRoadSegment>& Segments, FMapChunk& Chunk); // 마을 안에 있는 도로
	void SpawnVillageLamps(const TArray<FVector>& Points, const TArray<FVillageBuilding>& Buildings, FMapChunk& Chunk);


	// [역병마을]
	void SetupPlagueVillage(bool bIsPOIChunk, FPOIInfo& POI, const FVector Center, FMapChunk& Chunk, FRandomStream& Stream);
	void SpawnPlagueVillageObjects(const FVector& Center, FMapChunk& Chunk, FRandomStream& Stream, bool bIsCenter);
	void SpawnPlagueCandle(const FVector& Center, FMapChunk& Chunk);
	void SpawnPlagueOverlay(const FVector& Center, FMapChunk& Chunk);
	AActor* SpawnDecoActor(TSubclassOf<AActor> ActorClass, const FVector& Location, const FRotator& Rotation);
protected:
	// [청크]
	// 청크 한 변의 길이(cm) 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map")
	float ChunkSize = 2000.f;
	
	// 플레이어 기준 몇 청크까지 유지할지 (반경 R → (2R+1)^2 개 로드) =>3이라면 7x7
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map")
	int32 ViewRadiusInChunks = 3;

	// 청크 갱신 주기(초). 매 프레임이 아니라 이 간격으로만 검사
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map")
	float UpdateInterval = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map")
	int32 GlobalSeed = 1337;

	// [바닥]
	// 바닥 타일 메시
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Floor")
	TObjectPtr<UStaticMesh> FloorMesh;

	// 바닥에 덮어씌울 머티리얼
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Floor")
	TObjectPtr<UMaterialInterface> FloorMaterial;

	// FloorMesh의 원본 XY 한 변 길이(cm). 엔진 큐브 계열은 보통 100
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Floor")
	float FloorMeshBaseSize = 100.f;

	// 바닥 두께(cm). 윗면이 Z=0에 오도록 배치됨
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Floor")
	float FloorThickness = 20.f;

	// [장애물]
	// 장애물 후보 메시들 (랜덤으로 골라 배치) 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Obstacles")
	TArray<TObjectPtr<UStaticMesh>> ObstacleMeshes;

	// 장애물 메시의 원본 한 변 길이(cm). 바닥 위에 앉히기 위한 높이 계산용
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Obstacles")
	float ObstacleMeshBaseSize = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Obstacles")
	int32 MinObstaclesPerChunk = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Obstacles")
	int32 MaxObstaclesPerChunk = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Obstacles")
	float ObstacleMinScale = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Obstacles")
	float ObstacleMaxScale = 2.0f;

	// 장애물이 청크 가장자리에서 떨어질 여백(cm) 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Obstacles")
	float ChunkEdgeMargin = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|Fog")
	TSubclassOf<AActor> FogClass;

	//안개 높이 cm
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|Fog")
	float FogSizeHeight = 10.f; 

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|Fog")
	float FogBaseSize = 100.f;



	// [POI] 특수지역
	// 리전 한 변의 청크 수. 리전마다 최대 1개의 POI가 배치된다.  => 자세한 내용은 노션 개발문서 참고
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|POI", meta = (ClampMin = "2"))
	int32 RegionSizeInChunks = 8;

	// POI 한 변의 청크 수 (예: 3이면 3×3 청크 = 60×60m)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|POI", meta = (ClampMin = "1"))
	int32 POISizeInChunks = 3;

	// 리전에 POI가 생길 확률(0~1).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|POI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float POIChance = 0.5f;

	// POI가 마을일 확률 (나머지는 역병마을).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|POI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float VillageRatio = 0.8f;

	// 마을 청크의 바닥 머티리얼. 기본값: MI_Solid_Blue (파란 바닥 = 마을)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|POI")
	TObjectPtr<UMaterialInterface> VillageFloorMaterial;

	//마을 중심 청크에 스폰할 발판 클래스
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|POI")
	TSubclassOf<AActor> VillagePadClass;

	UPROPERTY(EditAnywhere, Category = "Map|POI|Building")
	TSubclassOf<AGaugeZone> BlacksmithZoneClass;

	UPROPERTY(EditAnywhere, Category = "Map|POI|Building")
	TSubclassOf<AGaugeZone> ShopBuyZoneClass;

	UPROPERTY(EditAnywhere, Category = "Map|POI|Building")
	TSubclassOf<AGaugeZone> ShopSellZoneClass;
	
	UPROPERTY(EditAnywhere, Category = "Map|POI|Building")
	TSubclassOf<AGaugeZone> ChurchZoneClass;

	// 건물 외곽에서 발판까지 (cm)
	UPROPERTY(EditAnywhere, Category = "Map|POI|Building")
	float BuildingZoneGap = 250.f;

	// 상점 구매 판매 발판이 좌우로 벌어지는 거리
	UPROPERTY(EditAnywhere, Category = "Map|POI|Building")
	float ShopZoneSideOffset = 250.f;

	//마을 경비병 클래스
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|POI|Guard")
	TSubclassOf<AGuardCharacter> VillageGuardClass;

	UPROPERTY(EditAnywhere, Category = "Map|POI|Guard")
	TArray<TSubclassOf<UJobComponent>> VillageGuardJobs;



	// 마을 중심 청크에 배치할 경비병 수.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|POIGuard", meta = (ClampMin = "0", ClampMax = "4"))
	int32 VillageGuardCount = 4;

	// 마을 주민(비전투 NPC) 클래스.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|POI|Villager")
	TSubclassOf<AVillager> VillagerClass;

	// 마을 중심 청크에 배치할 주민 수.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|POI|Villager", meta = (ClampMin = "0", ClampMax = "6"))
	int32 VillagerCount = 3;

	// 마을 외곽 링에 놓을 건축 구조물 후보 => [0] 대장간, [1]상점, [2]선술집, [3]교회 [4]집 [5] 오두막. 사실 순서 안 지켜도 됨
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|POI")
	TArray<TObjectPtr<UStaticMesh>> VillageStructureMeshes;

	// 마을 입구 장식
	UPROPERTY(EditAnywhere, Category = "Map|POI")
	UStaticMesh* VillageGatePostMesh = nullptr;
	
	// 입구 장식 간격
	UPROPERTY(EditAnywhere, Category = "Map|POI")
	float VillageGatePostGap = 80.f;

	// A* Path의 칸 크기
	UPROPERTY(EditAnywhere, Category = "Map|POI", meta = (clampMin = "50"))
	float VillageRoadCellSize = 200.f;

	// 울타리 메시 =>길이 방향이 X축
	UPROPERTY(EditAnywhere, Category = "Map|POI")
	TObjectPtr<UStaticMesh> VillageFenceMesh;

	// 마을 경계에서 안쪽으로 들일 거리(cm)
	UPROPERTY(EditAnywhere, Category = "Map|POI", meta = (ClampMin = "0"))
	float VillageFenceInset = 100.f;

	// 입구에서 이 거리(cm) 안은 울타리를 비운다
	UPROPERTY(EditAnywhere, Category = "Map|POI", meta = (ClampMin = "0"))
	float VillageFenceGateGap = 600.f;

	UPROPERTY(EditAnywhere, Category = "Map|POI")
	TSubclassOf<AActor> VillageLampClass;

	// 등불 간격(cm)
	UPROPERTY(EditAnywhere, Category = "Map|POI", meta = (ClampMin = "200"))
	float VillageLampSpacing = 900.f;

	// 도로 가장자리에서 등불까지 거리(cm)
	UPROPERTY(EditAnywhere, Category = "Map|POI", meta = (ClampMin = "0"))
	float VillageLampRoadGap = 80.f;



	// [역병마을]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|POI")
	TSubclassOf<AActor> BossClass;

	// 촛불 BP
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|PlagueVillage")
	TSubclassOf<AActor> PlagueVillageCandleClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|PlagueVillage", meta = (ClampMin = "0"))
	int32 PlagueVillageCandleCount = 8;

	// 결투장 반지름 =>1300이면 지름 26m
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|PlagueVillage", meta = (ClampMin = "0"))
	float PlagueVillageCandleRadius = 1300.0f;

	UPROPERTY(EditAnywhere, Category = "Map|PlagueVillage")
	TObjectPtr<UMaterialInterface> PlagueOverlayMaterial;

	UPROPERTY(EditAnywhere, Category = "Map|PlagueVillage", meta = (ClampMin = "0.5"))
	float PlagueOverlayHeight = 2.0f;



	// [도로]
	UPROPERTY(EditAnywhere, Category="Map|Road")
	TObjectPtr<UStaticMesh> RoadMesh;

	//MI
	UPROPERTY(EditAnywhere, Category = "Map|Road")
	TObjectPtr<UMaterialInterface> RoadMaterial;

	UPROPERTY(EditAnywhere, Category = "Map|Road")
	float RoadMeshBaseSize = 100.f;

	// 도로 폭 (cm)
	UPROPERTY(EditAnywhere, Category = "Map|Road", meta = (ClampMin = "50"))
	float RoadWidth = 450.f;

	// 조각 하나 길이 (cm)
	UPROPERTY(EditAnywhere, Category = "Map|Road", meta = (ClampMin = "50"))
	float RoadSegmentLength = 400.f;

	// 좌우로 휘는 점 개수, 많을수록 구불구불
	UPROPERTY(EditAnywhere, Category = "Map|Road", meta = (ClampMin = "0", ClampMax ="8"))
	int32 RoadWigglePoints = 3;

	// 좌우로 휘는 최대 거리
	UPROPERTY(EditAnywhere, Category = "Map|Road", meta = (ClampMin = "0"))
	float RoadWiggleAmplitude = 3000.f;


public:
	// 월드 좌표가 "마을" 발자국 안인지 (적 스폰 제외 등 외부 질의용. 좀비마을은 해당 안 됨)
	bool IsLocationInVillage(const FVector& WorldLocation) const;

	// 좀비마을 보스가 죽었음을 기록한다  => ABoss::OnDeath가 호출
	void MarkBossKilled(const FIntPoint& CenterChunk);

	// 런타임에 생긴 액터(보스 전리품 등)를 청크 소유물로 등록한다.
	bool RegisterChunkActor(const FIntPoint& ChunkCoord, AActor* Actor);

private: // 잔잔바리 함수들 변수들


	// POI 중심 청크 좌표 → 이번 판의 상태. 언로드 로드가 될 경우 되돌리는 정보가 있다.
	UPROPERTY()
	FPOIStateStore POIStateStore;


	UPROPERTY()
	TMap<FIntPoint, FMapChunk> LoadedChunks; // 현재 로드된 청크들 (좌표 → 스폰 액터들)

	UPROPERTY()
	TObjectPtr<APawn> TrackedPawn;

	UPROPERTY()
	TObjectPtr<ANavMeshBoundsVolume> NavBoundsVolume; // 따라다닐 NavMeshBoundsVolume (BeginPlay에서 레벨에서 찾아 캐시)

	UPROPERTY()
	TObjectPtr<AActor> FogActor;

	UPROPERTY(EditAnywhere, Category = "Map|PlagueVillage")
	TSubclassOf<AActor> PlagueVillageAudioClass;


	UPROPERTY(EditAnywhere, Category = "Map|POI")
	TSubclassOf<AActor> VillageAudioClass;


	// [풀]
	UPROPERTY(EditAnywhere, Category = "Map|Grass")
	TArray<TObjectPtr<UStaticMesh>> GrassMeshes;

	// 청크 하나(20m x 20m)에 뿌릴 풀 개수
	UPROPERTY(EditAnywhere, Category = "Map|Grass", meta = (ClampMin = "0"))
	int32 GrassPerChunk = 200;

	UPROPERTY(EditAnywhere, Category = "Map|Grass", meta = (ClampMin = "0.1"))
	float GrassMinScale = 0.8f;

	UPROPERTY(EditAnywhere, Category = "Map|Grass", meta = (ClampMin = "0.1"))
	float GrassMaxScale = 1.4f;

	// 도로 중심에서 이 거리(cm) 안은 풀 없음
	UPROPERTY(EditAnywhere, Category = "Map|Grass", meta = (ClampMin = "0"))
	float GrassRoadClear = 150.f;

	// 이 거리(cm) 밖 풀은 안 그림
	UPROPERTY(EditAnywhere, Category = "Map|Grass", meta = (ClampMin = "500"))
	float GrassCullDistance = 5000.f;


	//[Debug]
	// 안개 끄는 디버깅 변수
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"), Category = "Debug")
	bool bDebugOffFog = false;


	// 켜면 POI 청크 생성 시 경계 박스(마을=초록, 좀비마을=빨강)와 로그를 남긴다. 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"), Category = "Debug")
	bool bDebugDrawPOI = true;

	// 켜면 청크 생성/갱신을 전부 멈춤. 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"), Category = "Debug")
	bool debugDisableGeneration = false;

	FIntPoint LastPlayerChunk = FIntPoint(MAX_int32, MAX_int32);
	float TimeSinceUpdate = 0.f;
	bool bHasGenerated = false;





	// [도로 함수]
	// 도로 노드의 위치
	FVector GetRoadNode(const FIntPoint& RegionCoord) const;

	// A -> B를 점으로 계산
	void BuildRoadEdge(const FIntPoint& RegionA, const FIntPoint& RegionB, TArray<FVector>& OutPoints) const;

	// 도로 조각들
	TArray<FRoadSegment> GetRoadSegmentsInChunk(const FIntPoint& Coord) const;


	// NavMeshBoundsVolume를 플레이어 위치로 옮기고 내비 시스템에 갱신을 통지
	void UpdateNavBoundsToPlayer();

	FIntPoint WorldToChunk(const FVector& WorldLocation) const;

	// 청크 좌표 → 소속 리전 좌표 (음수 좌표도 올바르게 내림 나눗셈)
	FIntPoint ChunkToRegion(const FIntPoint& ChunkCoord) const;

	// 이 리전의 POI 정보를 시드 해시로 계산한다. 스폰/검사 없음 — 순수 계산이라 항상 같은 답.
	FPOIInfo GetPOIForRegion(const FIntPoint& RegionCoord) const;

	// 이 청크가 POI 발자국(중심 ± 반경) 안이면 true를 반환하고 OutInfo를 채운다.
	bool GetPOIAtChunk(const FIntPoint& ChunkCoord, FPOIInfo& OutInfo) const;

	// POI 발자국 반경(청크 수). 발자국 한 변 = 2R+1. 리전을 벗어나지 않게 제한된 값
	int32 GetPOIRadiusInChunks() const;

	/** 발판 상태가 기본값과 다르면 POIStates에 저장 (청크가 죽는 유일한 출구인 UnloadChunk에서 호출).
	 *  기본값 그대로면 저장 스킵 — 시드가 재생성하는 값은 기억할 필요 없다(delta만 저장). */
	void SavePadStateIfChanged(const FIntPoint& Coord, class AMoneyPadZone* Pad);

	// 마을 영역 절반(cm) =>3x3이면 3000
	float GetVillageHalfExtent() const { return ChunkSize * (GetPOIRadiusInChunks() + 0.5f); }

	// 광장 반지름(cm) =>3x3이면 690
	float GetVillagePlazaRadius() const { return GetVillageHalfExtent() * 0.23f; }
	// bool PickPlagueLocation(FRandomStream& Stream, const FVector& Center, bool bIsCenter, FVector& OutLoc) const;
	// void SpawnPlagueMeshes(bool bBlocking, FRandomStream& Stream, const FVector& Center, bool bIsCenter, FMapChunk& Chunk);
	// AStaticMeshActor* SpawnDecoMesh(UStaticMesh * Mesh, const FVector& Location, const FRotator & Rotation, const FVector& Scale);


	TArray<FVector> GetVillageGates(const FPOIInfo& POI);

	
};
