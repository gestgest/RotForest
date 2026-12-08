
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GaugeZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UWidgetComponent;
class USoundBase;

class AMyPlayer;
class ACombatCharacter;

UCLASS(Abstract) //부모
class ZOMBIEHUNTER1_API AGaugeZone : public AActor
{
	GENERATED_BODY()
	
public:	
	AGaugeZone();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	virtual void Tick(float DeltaTime) override;

	// 구매 키를 누른다면
	void Interact(AMyPlayer* Player);

	// 플레이어 센서가 이 NPC를 고르면 Player, 떠나면 nullptr
	void SetFocusedPlayer(AMyPlayer* Player);

	// 기존의 정보 복귀
	void RestorePadState(int32 InCost, bool bInConsumed);

protected:
	// [Component]
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GaugeZone")
	UBoxComponent* TriggerBox;

	// 발판 바닥 메시(선택). BP에서 평평한 큐브/플레인 메시를 지정해 시각화. 
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GaugeZone")
	UStaticMeshComponent* PadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="GaugeZone")
	UWidgetComponent* GaugeWidgetComp;

	UPROPERTY(EditAnywhere, Category="GaugeZone")
	FText ZoneTitle;


	UPROPERTY()
	AMyPlayer* CurrentPlayer = nullptr;

	// [Variable]
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"), Category = "GaugeZone")
	int32 Cost = 5;

	// 한 번 완성되면 더 이상 작동하지 않게 할지(일회성 발판).
	UPROPERTY(EditAnywhere, Category = "GaugeZone")
	bool bOneShot = false;

	// 사용 후 쿨다운(초)
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0"), Category = "GaugeZone")
	float Cooldown = 0.0f;

	UPROPERTY(EditAnywhere, Category = "GaugeZone|Sound")
	USoundBase* SuccessSound = nullptr;

	UPROPERTY(EditAnywhere, Category = "GaugeZone|Sound")
	USoundBase* FailSound = nullptr;

	UPROPERTY(EditAnywhere, Category = "GaugeZone|Npc")
	TSubclassOf<ACombatCharacter> NpcClass;

	UPROPERTY(EditAnywhere, Category = "GaugeZone|Npc")
	FVector NpcOffset = FVector(0.0f, 0.0f, -8.0f);
	bool bConsumed = false;

	
	// 이번에 내면 안됨
	virtual int GetCostFor(AMyPlayer* Player) const { return Cost; }
	// 만약 동료가 꽉찬 경우 false 반환
	virtual bool CanInteract(AMyPlayer* Player, FText& OutFailMsg) const { return true; } 

	// 결제 성공 후 할 일 => 가상 함수
	virtual void HandleInteract(AMyPlayer* Player)  PURE_VIRTUAL(AGaugeZone::HandleInteract, ); 
	
	virtual FText GetZoneTitle() const { return ZoneTitle; }

	// 위젯 오른쪽 글자. 기본은 비용 숫자
	virtual FText GetCostText(AMyPlayer* Player) const { return FText::AsNumber(GetCostFor(Player)); }

	// 소진된 발판을 눌렀을 때
	virtual FText GetConsumedMsg() const { return FText::FromString(TEXT("더 이상 이용할 수 없습니다.")); }


	// 이름, 가격, 쿨다운 바
	void UpdateGaugeWidget();

	void NotifyFail(AMyPlayer* Player, const FText& Msg);
	void SpawnNpc();
	void OnNpcHPChanged(int32 NewHP, int32 Delta);
	void DisableZone();

	

public:
	bool IsInteractable() const;

	FORCEINLINE int32 GetCost() const { return Cost; }
	FORCEINLINE bool IsConsumed() const { return bConsumed; }

private:
	
	TWeakObjectPtr<ACombatCharacter> Npc;
	float CooldownRemaining = 0.0f;
	bool bDisabled = false;

};
