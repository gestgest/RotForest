// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Neutral/Villager.h"
#include "CommonVillager.generated.h"

/**
 * 마을 주민 — 비전투 NPC.
 * HomeLocation 주변을 느긋하게 배회하며 마을에 생기를 준다. 공격하지 않고,
 * 체력/죽음은 베이스(ACombatCharacter)를 그대로 써서 적의 공격(AOE 등)에 맞으면 죽는다.
 *
 * 동작: 대기(1.5~4초) → 배회 반경 안 NavMesh 위 랜덤 지점으로 걸어감 → 도착하면 다시 대기.
 * 마을 생성기(AInfiniteMapGenerator)가 스폰하며 HomeLocation을 마을 중심으로 지정한다.
 */
UCLASS()
class ZOMBIEHUNTER1_API ACommonVillager : public AVillager
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void UpdateBehavior(float DeltaTime) override;
	virtual void OnFleeEnded() override;

private:
	// 배회 반경(cm). HomeLocation에서 이 안의 NavMesh 위 지점만 목적지로 고른다. 
	UPROPERTY(EditAnywhere, Category = "Villager")
	float WanderRadius = 600.0f;

	// 도착 후 다음 이동까지 기다리는 시간 범위(초). 
	UPROPERTY(EditAnywhere, Category = "Villager")
	float WaitTimeMin = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Villager")
	float WaitTimeMax = 4.0f;

	// 다음 이동까지 남은 대기 시간(초). 이동 중에는 줄지 않는다.
	float WaitRemaining = 0.0f;

	// 배회 반경 안 NavMesh 위 랜덤 지점을 골라 이동 명령.
	void PickNewWanderPoint();
};
