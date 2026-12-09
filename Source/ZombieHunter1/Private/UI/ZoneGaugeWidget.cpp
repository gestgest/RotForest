// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ZoneGaugeWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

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
	if (CostText)
	{
		CostText->SetText(Text);
	}
}
