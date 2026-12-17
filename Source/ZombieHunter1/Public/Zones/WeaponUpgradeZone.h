#pragma once

#include "CoreMinimal.h"
#include "Zones/MoneyPadZone.h"
#include "WeaponUpgradeZone.generated.h"

/**
 * 무기 강화 발판 — 돈 발판(AMoneyPadZone) 위에 "완성 시 플레이어 무기 강화"를 얹는다.
 * 강화 자체(레벨/데미지 증가)는 AMyPlayer::UpgradeWeapon()이 담당하고, 여기선 호출만 한다.
 */
UCLASS()
class ZOMBIEHUNTER1_API AWeaponUpgradeZone : public AMoneyPadZone
{
	GENERATED_BODY()

protected:
	// 강화할 때마다 다음 강화 비용(MaxMoney)을 이만큼 올린다. 0이면 비용 고정.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpawnZone|Upgrade", meta = (ClampMin = "0"))
	int32 CostGrowth = 5;

	virtual int32 GetCostFor(AMyPlayer* Player) const override;
	
	// 대화 중일 때만 가격 표시
	virtual FText GetCostText(AMyPlayer* Player) const override;

	virtual bool CanInteract(AMyPlayer* Player, FText& OutFailMsg) const override;
	virtual void HandleInteract(AMyPlayer* Player) override;
	virtual FText GetZoneTitle() const override;
};
