#include "Map/InfiniteMapGenerator.h"

#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMeshActor.h"

#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"

#include "Characters/Enemy/Boss.h"

//보스 나오는 구역(역병마을) 생성
void AInfiniteMapGenerator::SetupPlagueVillage(bool bIsPOIChunk, FPOIInfo& POI, const FVector Center, FMapChunk& Chunk, FRandomStream& Stream)
{
	// POI 구역과 역병마을이 아니라면
	if (!bIsPOIChunk || POI.Type != EPOIType::PlagueVillage)
	{
		return;
	}

	SpawnPlagueVillageObjects(Center, Chunk, Stream, POI.bIsCenter);

	// 가운데
	if (POI.bIsCenter)
	{
		SpawnPlagueOverlay(Center, Chunk);
		SpawnPlagueCandle(Center, Chunk);

		if (AActor* Audio = SpawnDecoActor(PlagueVillageAudioClass, Center, FRotator::ZeroRotator))
		{
			Chunk.SpawnedActors.Add(Audio);
		}
	}
	if (!POI.bIsCenter || !BossClass)
	{
		return;
	}

	// 이미 이번 판에 클리어한 좀비마을이면 보스를 다시 세우지 않는다.
	// (없으면 보스를 죽이고 멀리 갔다 오는 것만으로 풀피 보스가 부활한다)
	if (POIStateStore.IsBossKilled(POI.CenterChunk))
	{
		return;
	}

	FActorSpawnParameters VillagerParams;
	VillagerParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	VillagerParams.Owner = this;

	// 캡슐 중심 기준이라 반높이만큼 띄워야 바닥에 선다
	float HalfHeight = 100.f;
	if (const ACharacter* BossCDO = BossClass->GetDefaultObject<ACharacter>())
	{
		HalfHeight = BossCDO->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	const FVector SpawnLoc = Center + FVector(0.f, 0.f, HalfHeight + 5.f);

	ABoss* Boss = GetWorld()->SpawnActor<ABoss>(BossClass, SpawnLoc, FRotator::ZeroRotator, VillagerParams);
	if (!Boss)
	{
		// BossClass가 ABoss 계열이 아니거나 스폰이 막힌 경우 — 아래에서 널 역참조로 죽지 않게 막는다
		UE_LOG(LogTemp, Warning, TEXT("[POI] 좀비마을(%d, %d) 보스 스폰 실패 — BossClass 확인 필요"),
			POI.CenterChunk.X, POI.CenterChunk.Y);
		return;
	}

#if WITH_EDITOR
	Boss->SetFolderPath(TEXT("Spawned/Enemies"));
#endif

	// 죽을 때 "어느 마을을 클리어했는지" 스스로 기록할 수 있게 소속을 알려준다
	Boss->SetHome(this, POI.CenterChunk, GetVillageHalfExtent() * UE_SQRT_2);

	//플레이어 추적 기능.
	Boss->OnAIController();

	Chunk.SpawnedActors.Add(Boss); // 청크와 함께 언로드/재생성
}


// 소품 생성
void AInfiniteMapGenerator::SpawnPlagueVillageObjects(const FVector& Center, FMapChunk& Chunk, FRandomStream& Stream, bool bIsCenter)
{
	// 작은, 큰 소품
	// SpawnPlagueMeshes(false, Stream, Center, bIsCenter, Chunk); 
	// SpawnPlagueMeshes(true, Stream, Center, bIsCenter, Chunk);

	// BP
	//int32 Size = PlagueVillageActorClasses.Num();
	//if (Size == 0)
	//{
	//	return;
	//}

	//// BP 소품 라인
	//for (int32 i = 0; i < PlagueVillageActorPerChunk; i++)
	//{
	//	TSubclassOf<AActor> ActorClass = PlagueVillageActorClasses[Stream.RandRange(0, Size - 1)];
	//	FVector Loc;
	//	if (!PickPlagueLocation(Stream, Center, bIsCenter, Loc))
	//	{
	//		continue;
	//	}
	//	const FRotator Rot(0.f, Stream.FRandRange(0.f, 360.f), 0.f);

	//	if (AActor* Actor = SpawnDecoActor(ActorClass, Loc, Rot))
	//	{
	//		Chunk.SpawnedActors.Add(Actor);
	//	}
	//}
}


// cos sin을 이용한 촛불 배치
void AInfiniteMapGenerator::SpawnPlagueCandle(const FVector& Center, FMapChunk& Chunk)
{
	// 촛불이 없다면
	if (PlagueVillageCandleClass == nullptr || PlagueVillageCandleCount <= 0)
	{
		return;
	}

	const float Step = 360.f / PlagueVillageCandleCount;

	for (int32 i = 0; i < PlagueVillageCandleCount; i++)
	{
		//라디안으로 바꿔야 한다.
		float AngleDeg = Step * i;
		float AngleRad = FMath::DegreesToRadians(AngleDeg);

		const FVector Offset(
			FMath::Cos(AngleRad) * PlagueVillageCandleRadius,
			FMath::Sin(AngleRad) * PlagueVillageCandleRadius,
			0.f
		);

		const FVector Loc = Center + Offset;

		const FRotator Rot(0.f, AngleDeg + 180.f, 0.f);

		if (AActor* Candle = SpawnDecoActor(PlagueVillageCandleClass, Loc, Rot))
		{
			Chunk.SpawnedActors.Add(Candle);
		}
	}
}

// 역병마을 바닥 덮개 => 장식용이라 물리적 효과를 받으면 안됨
void AInfiniteMapGenerator::SpawnPlagueOverlay(const FVector& Center, FMapChunk& Chunk)
{
	if (!FloorMesh || !PlagueOverlayMaterial)
	{
		return;
	}

	const float Radius = GetVillageHalfExtent();
	const float Base = FMath::Max(1.f, FloorMeshBaseSize); // 기본 큐브 사이즈
	const FVector Scale(Radius * 2.f / Base, Radius * 2.f / Base, PlagueOverlayHeight / Base); // 땅 사이즈
	const FVector Loc = Center + FVector(0.f, 0.f, FloorThickness * 0.5f);

	// 바닥 깔기
	AStaticMeshActor* Overlay = SpawnObstacleMesh(FloorMesh, Loc, FRotator::ZeroRotator, Scale, PlagueOverlayMaterial);

	if (!Overlay)
	{
		return;
	}

	if (UStaticMeshComponent* Comp = Overlay->GetStaticMeshComponent())
	{
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCanEverAffectNavigation(false); // 덮개라 false로 해야함.
		Comp->SetCastShadow(false);

		// Material Instance Dynamic
		if (UMaterialInstanceDynamic* MID = Comp->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetScalarParameterValue(TEXT("Radius"), Radius);
		}
	}
	Chunk.SpawnedActors.Add(Overlay);
}
