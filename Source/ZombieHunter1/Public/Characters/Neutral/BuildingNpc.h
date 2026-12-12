// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Neutral/Villager.h"
#include "BuildingNpc.generated.h"

/**
 * 
 */
UCLASS()
class ZOMBIEHUNTER1_API ABuildingNpc : public AVillager
{
	GENERATED_BODY()

public:
	bool CanTalk() const;

protected:
	virtual void BeginPlay() override;
	virtual void UpdateBehavior(float DeltaTime) override;
	virtual void OnFleeEnded() override;

private:
	FRotator HomeRotation;
};
