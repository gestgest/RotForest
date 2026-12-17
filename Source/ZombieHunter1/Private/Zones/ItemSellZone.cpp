// Fill out your copyright notice in the Description page of Project Settings.

#include "Zones/ItemSellZone.h"
#include "Component/InventoryComponent.h"
#include "Items/ItemDataAsset.h"
#include "Characters/Ally/MyPlayer.h"


bool AItemSellZone::CanInteract(AMyPlayer* Player, FText& OutFailMsg) const
{
	UInventoryComponent* Bag = Player ? Player->GetBag() : nullptr;
	if (!Bag || Bag->GetItems().Num() == 0)
	{
		OutFailMsg = FText::FromString(TEXT("팔 아이템이 없습니다."));
		return false;
	}
	return true;
}

void AItemSellZone::HandleInteract(AMyPlayer* Player)
{
	UInventoryComponent* Bag = Player ? Player->GetBag() : nullptr;
	
	int32 SoldMoney = 0;

	UItemDataAsset* Item = Bag->PopItem();
	if (!Item)
	{
		return;
	}
	SoldMoney = Item->Price;
	Player->GainMoney(SoldMoney);
	const FText Msg = FText::Format(FText::FromString(TEXT("아이템을 팔아 {0}원을 받았습니다.")), SoldMoney);
	Player->ShowNotification(Msg, ENotifyType::Gain);
}

FText AItemSellZone::GetCostText(AMyPlayer* Player) const
{
	// default는 0이 아닌 그냥 비어있는 느낌
	if (!Player)
	{
		return FText::GetEmpty();
	}
	const UInventoryComponent* Bag = Player->GetBag();
	if (!Bag || Bag->GetItems().Num() == 0 || !Bag->GetItems().Last())
	{
		return FText::FromString(TEXT("-"));
	}
	return FText::Format(FText::FromString(TEXT("+{0}")), Bag->GetItems().Last()->Price);
}
