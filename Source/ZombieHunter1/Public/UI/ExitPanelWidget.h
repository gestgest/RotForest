
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ExitPanelWidget.generated.h"

class UMainButton;

//나가기 버튼
UCLASS()
class ZOMBIEHUNTER1_API UExitPanelWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:

	UPROPERTY(BlueprintReadOnly, meta= (BindWidget))
	UMainButton* ContinueButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	UMainButton* ExitButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Exit")
	TSoftObjectPtr<UWorld> MainMenuLevel;

	// 켜면 나가기 = 게임 종료 (WBP_MenuExitPanel에서 켬)
	UPROPERTY(EditAnywhere, Category = "Exit")
	bool bQuitOnExit = false;

protected:
	virtual void NativeConstruct() override;
private:
	UFUNCTION()
	void OnContinueClicked();

	UFUNCTION()
	void OnExitClicked();
};
