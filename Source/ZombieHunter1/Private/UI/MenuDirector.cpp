// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MenuDirector.h"
#include "UI/ExitPanelWidget.h"

#include "Blueprint/UserWidget.h"

#include "Camera/CameraActor.h"

#include "Components/InputComponent.h"

#include "GameFramework/PlayerController.h"

#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h" //QuitGame

#include "Core/MenuGameMode.h"

// Sets default values
AMenuDirector::AMenuDirector()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AMenuDirector::BeginPlay()
{
	Super::BeginPlay();
	
	if (JobSelectWidgetClass)
	{
		JobSelectWidget = CreateWidget<UUserWidget>(GetWorld(), JobSelectWidgetClass);
		if (JobSelectWidget)
		{
			JobSelectWidget->SetIsFocusable(true);
		}
	}

	if (ExitPanelClass)
	{
		ExitPanel = CreateWidget<UExitPanelWidget>(GetWorld(), ExitPanelClass);
		if (ExitPanel)
		{
			ExitPanel->AddToViewport(10);
			ExitPanel->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	// 뒤로가기 키
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		EnableInput(PC);
		if (InputComponent)
		{
			InputComponent->BindKey(EKeys::Android_Back, IE_Pressed, this, &AMenuDirector::OnBackPressed);
		}
	}

	
}

// 스위치
void AMenuDirector::SwitchTo(ACameraActor* Camera, UUserWidget* Show, UUserWidget* Hide)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}

	if (Hide)
	{
		// 부모에게서 떼어냄 => 입력도 못받은? 한 마디로 Collapsed임
		// 그러니까 합법적으로 메모리 드는 느낌?
		Hide->RemoveFromParent();
	}

	if (Camera)
	{
		// Camera한테 BlendTime초 동안 어떤 곡선으로 가는지.
		PC->SetViewTargetWithBlend(Camera, BlendTime, VTBlend_Cubic);
	}

	if (Show)
	{
		// 위젯을 게임 화면 위에 표시
		Show->AddToViewport();

		FInputModeGameAndUI InputMode;

		//Show->TakeWidget() => slate 변환기 => slate란 코
		InputMode.SetWidgetToFocus(Show->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); // 혹시 몰라서 넣은겨
		PC->SetInputMode(InputMode);
	}
}



void AMenuDirector::ShowJobSelect()
{
	// 메인 메뉴 => 직업 선택 UI
	SwitchTo(JobSelectCamera, JobSelectWidget, GetMainMenuWidget());
}



void AMenuDirector::ShowMainMenu()
{
	// 직업 선택 UI => 메인 메뉴
	SwitchTo(MainMenuCamera, GetMainMenuWidget(), JobSelectWidget);
}

UUserWidget* AMenuDirector::GetMainMenuWidget() const
{
	const AMenuGameMode* GameMode = GetWorld()->GetAuthGameMode<AMenuGameMode>();
	return GameMode ? GameMode->GetMenuWidget() : nullptr;
}

void AMenuDirector::OnBackPressed()
{
	if (ExitPanel && ExitPanel->IsVisible())
	{
		ExitPanel->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	if (JobSelectWidget && JobSelectWidget->IsInViewport())
	{
		ShowMainMenu();
		return;
	}

	if (ExitPanel)
	{
		ExitPanel->SetVisibility(ESlateVisibility::Visible);
		return;
	}
	UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
}

void AMenuDirector::OpenExitPanel()
{
	if (ExitPanel)
	{
		ExitPanel->SetVisibility(ESlateVisibility::Visible);
		return;
	}
	UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
}
