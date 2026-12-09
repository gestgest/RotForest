#pragma once

#include "CoreMinimal.h"
#include "Zones/GaugeZone.h"
#include "MoneyPadZone.generated.h"


/**
 * "돈 넣는 발판" 공통 베이스 (밟으면 게이지가 차는 발판).
 *
 * 플레이어가 박스 트리거 안에 서 있으면 일정 간격으로 돈을 소비해 게이지(Progress)가 차오르고,
 * 가득 차면 HandleZoneFilled()가 호출된다 — 뭘 해줄지는 서브클래스가 결정한다:
 *  - ACompanionSpawnZone : 동료 소환
 *  - AWeaponUpgradeZone  : 플레이어 무기 강화
 */

UCLASS(Abstract) //부모
class ZOMBIEHUNTER1_API AMoneyPadZone : public AGaugeZone
{
	GENERATED_BODY()
};
