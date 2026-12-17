// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Zones/GaugeZone.h"
#include "ChurchHealZone.generated.h"

class ACombatCharacter;
class UNiagaraSystem;
UCLASS()
class ZOMBIEHUNTER1_API AChurchHealZone : public AGaugeZone
{
	GENERATED_BODY()

public:
	AChurchHealZone();

protected:
	// 성당. Cost = 다친 사람 1명당 가격. 결제하면 전원 HP 가득
	virtual int32 GetCostFor(AMyPlayer* Player) const override;

	// 대화 중일 때만 가격 표시
	virtual FText GetCostText(AMyPlayer* Player) const override;

	virtual bool CanInteract(AMyPlayer* Player, FText& OutFailMsg) const override;
	virtual void HandleInteract(AMyPlayer* Player) override;

	UPROPERTY(EditAnywhere, Category = "Church")
	UNiagaraSystem* HealEffect = nullptr;

	UPROPERTY(EditAnywhere, Category = "Church")
	float HealEffectDuration = 1.0f;

	// 4라면 25%마다 Cost 1번
	UPROPERTY(EditAnywhere, meta = (ClampMin = "1"), Category = "Church")
	int32 HealPriceSteps = 4;

private:
	void GetHealTargets(AMyPlayer* Player, TArray<ACombatCharacter*>& OutTargets) const;
};
