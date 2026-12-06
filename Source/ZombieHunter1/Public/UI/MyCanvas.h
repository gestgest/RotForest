// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/VerticalBox.h"
#include "MyCanvas.generated.h"

class UVirtualJoystick;
class UDeathPanelWidget;
class UExitPanelWidget;
class UBossStatusWidget;
class UHPBar;
class ACombatCharacter;

// 알림 메시지 종류. 색은 UMyCanvas가 정한다 — 호출부는 "무슨 일인지"만 넘긴다.
UENUM(BlueprintType)
enum class ENotifyType : uint8
{
	Gain,		// 획득
	Blocked,	// 장착 불가 (직업 불일치 등)
	Companion,	// 동료가 대신 장착
};

UCLASS()
class ZOMBIEHUNTER1_API UMyCanvas : public UUserWidget
{
	GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float IndDeltaTime) override;


    // [Variables]
    // CoinText와 자동으로 바인딩됨
    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    UTextBlock* CoinText;

    // [HP]
    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    UHPBar* PlayerHPBar;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    UBossStatusWidget* BossStatusWidget;


    // BP_Canvas에 배치한 조이스틱 인스턴스. 이름이 MoveJoystick / AimJoystick 이어야 자동 연결됨
    UPROPERTY(meta = (BindWidgetOptional))
    UVirtualJoystick* MoveJoystick;

    UPROPERTY(meta = (BindWidgetOptional))
    UButton* AttackButton;

    UPROPERTY(meta = (BindWidget))
    UButton* CommandButton;

    UPROPERTY(meta = (BindWidget))
    UImage* CommandIcon;

    // [Skill]
    UPROPERTY(meta = (BindWidget))
    UButton* SkillButton;

    UPROPERTY(meta = (BindWidget))
    UImage* Skill_Icon;

    UPROPERTY(meta = (BindWidget))
    UProgressBar* SkillCooldownBar;




    UPROPERTY(meta = (BindWidgetOptional))
    UVerticalBox* Vertical_ItemTextBox;


    // 경험치 표시 (선택) — BP_Canvas에 이 이름으로 배치하면 자동 연결, 없어도 컴파일에 지장 없음.
    // ExpText: "Lv.3  12 / 20" 형식 텍스트, ExpBar: 다음 레벨까지 진행도(0~1)
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    UTextBlock* ExpText;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    UProgressBar* ExpBar;

    // 사망 패널
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    UDeathPanelWidget* DeathPanel;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    UExitPanelWidget* ExitPanel;


    UPROPERTY(meta = (BindWidgetOptional))
    UImage* BossArrow;

    UPROPERTY(EditAnywhere)
    UTexture2D* GatherImage;

    UPROPERTY(EditAnywhere)
    UTexture2D* AttackImage;

    UPROPERTY(EditAnywhere)
    UTexture2D* AttackButtonImage;

    UPROPERTY(EditAnywhere)
    UTexture2D* BuyButtonImage;

    UPROPERTY(EditAnywhere)
    UTexture2D* LockImage;
    
    // 공격 버튼 안 아이콘. 건물 발판 위에서는 구매 아이콘
    UPROPERTY(meta = (BindWidgetOptional))
    UImage* AttackButtonIcon;

    



    // 마우스 가장자리에서 띄울 거리
    UPROPERTY(EditAnywhere, Category = "Boss")
    float BossArrowEdgeMargin = 60.0f;

    // 에디터(PIE)에서 터치 조이스틱을 보일지. 모바일은 항상 보임, 패키징 PC는 항상 숨김
    UPROPERTY(EditAnywhere, Category = "Debug")
    bool bShowTouchUIInEditor = true;



public:
    // 사망 패널 표시/숨김. 플레이어 OnDeath/OnRevive(및 SetHP 동기화)가 호출한다.
    UFUNCTION(BlueprintCallable)
    void ShowDeathPanel(bool bShow);

    UFUNCTION()
    void ToggleExitPanel();


    void UpdateCoinText(int32 Money);
    void SetHPPercent(float Percent);

    // 경험치 HUD 갱신 — AMyPlayer::UpdateExpUI가 호출. 위젯이 배치돼 있을 때만 그린다. 
    void UpdateExp(int32 Level, int32 Exp, int32 ExpToNext);

    void AddNotification(const FText& Text, ENotifyType Type = ENotifyType::Gain);
    void RemoveNotification();

    void StartBossEncounter(ACombatCharacter* Boss, const FText& BossName);
    void EndBossEncounter(ACombatCharacter* Boss);

    UVirtualJoystick* GetMoveJoystick() const { return MoveJoystick; }
    UButton* GetAttackButton() const { return AttackButton; }

    void UpdateCommandIcon(const bool bIsGathering);
    void ShowCommandLocked();
    void SetAttackButtonBuyMode(bool bBuy);


    UButton* GetCommandButton() const { return CommandButton; }

    // 터치 조이스틱/공격 버튼을 보여줄지
    bool ShouldShowTouchUI() const;

    UButton* GetSkillButton() const { return SkillButton; }
    void UpdateSkillButton(bool bUnlocked, UTexture2D* Icon, float CooldownRatio);


private:
    TWeakObjectPtr<ACombatCharacter> TargetBoss; //추격하는 보스. 화살표 쓰기 위함

    // [Tick]
    // 보스 추격
    void UpdateBossArrow(); 
};
