// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ZoneGaugeWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UImage;

UCLASS()
class ZOMBIEHUNTER1_API UZoneGaugeWidget : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	UPROPERTY(meta = (BindWidget))
	UProgressBar* GaugeBar;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* NameText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* CostText;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* Image_Coin;
public:
	void SetPercent(float Percent);
	void SetBarVisible(bool bVisible);
	void SetTitle(const FText& Title);
	void SetCostText(const FText& Text);
};
