// Fill out your copyright notice in the Description page of Project Settings.

#include "Zones/WeaponUpgradeZone.h"
#include "Characters/Ally/MyPlayer.h"

int32 AWeaponUpgradeZone::GetCostFor(AMyPlayer* Player) const
{
	const int32 Level = Player ? Player->GetEquippedWeaponLevel() : 0;
	return Cost + CostGrowth * Level;
}

FText AWeaponUpgradeZone::GetCostText(AMyPlayer* Player) const
{
	return Player ? Super::GetCostText(Player) : FText::GetEmpty();
}

void AWeaponUpgradeZone::HandleInteract(AMyPlayer* Player)
{
	Player->UpgradeWeapon();

	const FText Msg = FText::Format(FText::FromString(TEXT("무기를 +{0}강으로 강화했습니다.")), Player->GetEquippedWeaponLevel());
	Player->ShowNotification(Msg, ENotifyType::Gain);
}

bool AWeaponUpgradeZone::CanInteract(AMyPlayer* Player, FText& OutFailMsg) const
{
	if (!Player || !Player->GetEquippedWeapon())
	{
		OutFailMsg = FText::FromString(TEXT("강화할 무기가 없습니다."));
		return false;
	}
	return true;
}

// 스폰존 위에 정보 띄우는?
FText AWeaponUpgradeZone::GetZoneTitle() const
{
	if (!CurrentPlayer)
	{
		return Super::GetZoneTitle();
	}

	const int Level = CurrentPlayer->GetEquippedWeaponLevel();
	return FText::Format(FText::FromString(TEXT("강화 +{0} → +{1}")), Level, Level + 1);
}
