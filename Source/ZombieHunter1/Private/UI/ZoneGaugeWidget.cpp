// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ZoneGaugeWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"

void UZoneGaugeWidget::SetPercent(float Percent)
{
	if (GaugeBar)
	{
		GaugeBar->SetPercent(FMath::Clamp(Percent, 0.0f, 1.0f));
	}
}
void UZoneGaugeWidget::SetBarVisible(bool bVisible)
{
	if (GaugeBar)
	{
		GaugeBar->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UZoneGaugeWidget::SetTitle(const FText& Title)
{
	if (NameText)
	{
		NameText->SetText(Title);
	}

}

void UZoneGaugeWidget::SetCostText(const FText& Text)
{
	const ESlateVisibility Vis = Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible;

	if (CostText)
	{
		CostText->SetText(Text);
		CostText->SetVisibility(Vis);
	}
	if (Image_Coin)
	{
		Image_Coin->SetVisibility(Vis);
	}
}
