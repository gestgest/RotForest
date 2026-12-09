#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateTypes.h"

#include "MainButton.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMainButtonClicked);

UENUM()
enum class EMainButtonLook : uint8
{
	Text, // 글자만 (메인 메뉴)
	Boxed, // 금빛 테두리 (계속하기)
	Danger // 붉은 박스 (나가기)
};


// 메뉴 버튼 공용 위젯 — WBP_Button의 부모 클래스
UCLASS()
class ZOMBIEHUNTER1_API UMainButton : public UUserWidget
{
	GENERATED_BODY()

public:
	// 버튼에 표시할 글자
	UPROPERTY(EditAnywhere, Category = "RFButton")
	FText Label;

	UPROPERTY(EditAnywhere, Category = "RFButton")
	EMainButtonLook Look = EMainButtonLook::Text;

	// 아래는 WBP_Button 클래스 디폴트에서 한 번만 채운다
	UPROPERTY(EditDefaultsOnly, Category = "RFButton|Boxed")
	FButtonStyle BoxedStyle;

	UPROPERTY(EditDefaultsOnly, Category = "RFButton|Boxed")
	FSlateColor BoxedTextColor;

	UPROPERTY(EditDefaultsOnly, Category = "RFButton|Danger")
	FButtonStyle DangerStyle;

	UPROPERTY(EditDefaultsOnly, Category = "RFButton|Danger")
	FSlateColor DangerTextColor;


	UPROPERTY(BlueprintAssignable, Category = "RFButton")
	FOnMainButtonClicked OnClicked;

protected:
	UPROPERTY(meta = (BindWidget))
	UButton* InnerButton;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_Label;

	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;

private:
	UFUNCTION()
	void HandleClicked();
};
