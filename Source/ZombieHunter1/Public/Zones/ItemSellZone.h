// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Zones/GaugeZone.h"
#include "ItemSellZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;


UCLASS()
class ZOMBIEHUNTER1_API AItemSellZone : public AGaugeZone
{
	GENERATED_BODY()

	// 성공 사운드는 GaugeZone에 있다.
protected:
	virtual int32 GetCostFor(AMyPlayer* Player) const override { return 0; }
	virtual FText GetCostText(AMyPlayer* Player) const override;
	virtual bool CanInteract(AMyPlayer* Player, FText& OutFailMsg) const override;
	virtual void HandleInteract(AMyPlayer* Player) override;
};
