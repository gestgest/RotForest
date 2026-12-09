// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ExitPanelWidget.h"
#include "UI/MainButton.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"


void UExitPanelWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ContinueButton)
	{
		// 블루프린트 함수는 Dynamic을 씀
		ContinueButton->OnClicked.AddUniqueDynamic(this, &UExitPanelWidget::OnContinueClicked);
	}
	if (ExitButton)
	{
		ExitButton->OnClicked.AddUniqueDynamic(this, &UExitPanelWidget::OnExitClicked);
	}
}

void UExitPanelWidget::OnContinueClicked()
{
	UGameplayStatics::SetGamePaused(this, false); // 멈춤 풀기
	SetVisibility(ESlateVisibility::Collapsed); // 아예 버튼 안 보이게
}

void UExitPanelWidget::OnExitClicked()
{
	UGameplayStatics::SetGamePaused(this, false);
	
	if (bQuitOnExit)
	{
		// 어느 월드에서 종료하는지, 종료를 요청하는 컨트롤러, 
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
		return;
	}


	// map 로드
	if (!MainMenuLevel.IsNull())
	{
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainMenuLevel);
	}
}
