// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/CombatCharacter.h"
#include "Villager.generated.h"

class AAIController;

/**
 * 마을 주민 — 비전투 NPC.
 * HomeLocation 주변을 느긋하게 배회하며 마을에 생기를 준다. 공격하지 않고,
 * 체력/죽음은 베이스(ACombatCharacter)를 그대로 써서 적의 공격(AOE 등)에 맞으면 죽는다.
 *
 * 동작: 대기(1.5~4초) → 배회 반경 안 NavMesh 위 랜덤 지점으로 걸어감 → 도착하면 다시 대기.
 * 마을 생성기(AInfiniteMapGenerator)가 스폰하며 HomeLocation을 마을 중심으로 지정한다.
 */
UCLASS(Abstract)
class ZOMBIEHUNTER1_API AVillager : public ACombatCharacter
{
	GENERATED_BODY()

public:
	AVillager();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void OnDeath() override;

	virtual void UpdateBehavior(float DeltaTime) {}

	// 도망이 끝난 순간 한 번. 자식이 덮어씀
	virtual void OnFleeEnded() {}


	// 빙의된 AI 컨트롤러 
	UPROPERTY()
	AAIController* AICon = nullptr;


	// 배회의 중심(월드). 생성기가 스폰 직후 마을 중심으로 설정한다.
	UPROPERTY(BlueprintReadWrite, Category = "Villager")
	FVector HomeLocation = FVector::ZeroVector;

	// 걷기 속도(cm/s). 주민은 느긋하게 — 전투 캐릭터보다 느리게 기본값.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Villager")
	float WalkSpeed = 150.0f;


	// 죽은 뒤 시체가 사라지기까지의 시간(초). 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Villager")
	float CorpseLifeSpan = 3.0f;


	// [도망]
	// 마지막으로 맞은 뒤 이 시간(초) 동안 안 맞으면 도망 끝
	UPROPERTY(EditAnywhere, Category = "Flee")
	float FleeDuration = 4.0f;

	// 한 번에 도망가는 거리(cm)
	UPROPERTY(EditAnywhere, Category = "Flee")
	float FleeDistance = 800.0f;

	// 이 반경(cm) 안의 가장 가까운 적 반대쪽으로 도망
	UPROPERTY(EditAnywhere, Category = "Flee")
	float FleeScanRadius = 1500.0f;

	bool bFleeing = false;
	float FleeRemaining = 0.0f;

private:
	void OnSelfHPChanged(int32 NewHP, int32 Delta);
	void StartFlee();
	FVector FindFleeFrom() const;
public:
	void SetHomeLocation(const FVector& NewHomeLocation) { HomeLocation = NewHomeLocation; }
};
