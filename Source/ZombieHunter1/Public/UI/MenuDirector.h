// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MenuDirector.generated.h"

class ACameraActor;
class UUserWidget;
class UExitPanelWidget;

UCLASS()
class ZOMBIEHUNTER1_API AMenuDirector : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMenuDirector();


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:
	UPROPERTY(EditAnywhere, Category = "Menu")
	TObjectPtr<ACameraActor> MainMenuCamera;

	UPROPERTY(EditAnywhere, Category = "Menu")
	TObjectPtr<ACameraActor> JobSelectCamera;

	UPROPERTY(EditAnywhere, Category = "Menu")
	TSubclassOf<UUserWidget> JobSelectWidgetClass;

	UPROPERTY(EditAnywhere, Category="Menu")
	float BlendTime = 2.0f;

	void SwitchTo(ACameraActor* Camera, UUserWidget* Show, UUserWidget* Hide);

	UUserWidget* GetMainMenuWidget() const;

	// 안드로이드 뒤로가기 / Esc. 직업 선택이면 메인으로, 메인이면 종료
	void OnBackPressed();


	UPROPERTY()
	TObjectPtr<UUserWidget> JobSelectWidget;

	// 기본값: WBP_ExitPanelWidget
	UPROPERTY(EditAnywhere, Category = "Menu")
	TSubclassOf<UExitPanelWidget> ExitPanelClass;

	UPROPERTY()
	TObjectPtr<UExitPanelWidget> ExitPanel;

public:	
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ShowJobSelect();

	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ShowMainMenu();


	// 나가기 패널 열기. 패널이 없으면 바로 종료
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void OpenExitPanel();
};
