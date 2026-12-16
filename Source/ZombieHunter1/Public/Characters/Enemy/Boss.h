#pragma once

#include "CoreMinimal.h"
#include "Characters/Enemy/Enemy.h"

#include "Boss.generated.h"

class AInfiniteMapGenerator;
class AWeaponPickup;
class UWeaponDataAsset;
class UMyCanvas;

UCLASS(Abstract)
class ZOMBIEHUNTER1_API ABoss : public AEnemy
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual void OnDeath() override;

	// 기절 면역
	virtual void Stun(float Duration) override {}

	// phase 나누기 용
	virtual void SetHP(int32 new_hp) override;

	/** 소속 좀비마을을 알려준다 — 스폰 직후 생성기가 자기 자신과 중심 청크 좌표를 넣어준다.
	 *  이걸 알아야 죽을 때 "어느 마을을 클리어했는지"를 기록할 수 있다. */
	void SetHome(AInfiniteMapGenerator* InGenerator, const FIntPoint& InCenterChunk);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual ACombatCharacter* FindTrackTarget() override;
	virtual bool CanTrack() const override;

	// [패턴]
	// 패턴 판단 
	virtual void DecidePattern(float DeltaTime) {}
	virtual void TickPattern(float DeltaTime) {}

	// 패턴이 끝날 때 (전투 이탈, 사망 포함)
	virtual void OnPatternEnd() {}

	virtual void OnPhase2() {}

	void StartPattern(ACombatCharacter* Target);
	void EndPattern();
	bool IsInsideReturn(const FVector& Location) const;


	// [변수 드롭]
	// 이 보스가 떨굴 수 있는 무기들.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drop")
	TArray<UWeaponDataAsset*> DropTable;

	// 바닥에 떨굴 픽업 액터 (BP_WeaponPickup)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drop")
	TSubclassOf<AWeaponPickup> DropPickupClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stat")
	FText BossName = FText::FromString(TEXT("Boss"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stat")
	float CombatRadius = 1500.0f; //15m

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stat")
	float LeaveCombatRadius = 3000.0f;
	
	UPROPERTY(EditAnywhere, Category = "Pattern|Return")
	float ReturnRange = 5500.0f;

	// 0.5라면 HP 50%부터 2페이즈
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Phase")
	float Phase2HPRatio = 0.5f;

	// 이 거리 안의 대상을 쫓음 => ReturnRange와 비슷하게
	UPROPERTY(EditAnywhere, Category = "Pattern|Return")
	float ChaseRange = 5000.0f;

	bool bPhase2 = false;
	bool bInPattern = false;
	float PatternTime = 0.f;
	TWeakObjectPtr<ACombatCharacter> PatternTarget;

	bool bReturningHome = false;

private:
	// [Tick 함수]
	void UpdatePattern(float DeltaTime);
	void UpdateEncounter();
	UMyCanvas* GetPlayerCanvas() const;

	void UpdateReturn();
	void StartReturnHome();

	void SpawnDropPickup();


	// 상태를 기록할 생성기. 약참조 — 레벨 종료 중이면 이미 사라졌을 수 있다. 
	TWeakObjectPtr<AInfiniteMapGenerator> HomeGenerator;
	FIntPoint HomeChunk = FIntPoint::ZeroValue;
	FVector HomeLocation = FVector::ZeroVector;

	// (0,0)도 유효한 청크 좌표라 좌표값만으로는 "설정됨"을 구분할 수 없다 — 별도 플래그가 필요.
	bool bHomeSet = false;
	bool bInCombat = false;  // 전투중. 보스바 관련 기능을 조율
	 
};
