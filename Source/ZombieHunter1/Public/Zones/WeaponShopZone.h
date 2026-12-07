// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Zones/GaugeZone.h"
#include "WeaponShopZone.generated.h"

class UWeaponDataAsset;
class AWeaponPickup;
class USkeletalMeshComponent;

UCLASS()
class ZOMBIEHUNTER1_API AWeaponShopZone : public AGaugeZone
{
	GENERATED_BODY()
	
public:
	AWeaponShopZone();

protected:
	virtual void BeginPlay() override;

	virtual int32 GetCostFor(AMyPlayer* Player) const override;
	virtual bool CanInteract(AMyPlayer* Player, FText& OutFailMsg) const override;
	virtual void HandleInteract(AMyPlayer* Player) override;
	virtual FText GetZoneTitle() const override;


	UPROPERTY(VisibleAnywhere, Category = "Shop")
	USkeletalMeshComponent* DisplayMesh;

	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TSubclassOf<AWeaponPickup> PickupClass;

	// 여러 개의 무기
	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TArray<UWeaponDataAsset*> WeaponPool;

	UPROPERTY(VisibleAnywhere, Category = "Shop")
	float BuyPriceMultiplier = 3.0f;

private:
	UPROPERTY()
	UWeaponDataAsset* SaleWeapon = nullptr;
};
