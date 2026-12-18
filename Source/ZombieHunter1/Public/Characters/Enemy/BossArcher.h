// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Enemy/Boss.h"

class AProjectile;

UENUM()
enum class EBossArcherPattern : uint8
{
	None UMETA(DisplayName = "Wait"),
	Rain,
	Pierce,
	Trap
};
enum class EBossArcherStep : uint8
{
	RainWindup,   // 하늘로 쏘기 전
	RainFall,     // 예고 원 표시 중, 낙하 대기
	PierceCharge,
	TrapSet,      // 덫 설치 동작
	Recover
};
#include "BossArcher.generated.h"

UCLASS()
class ZOMBIEHUNTER1_API ABossArcher : public ABoss
{
	GENERATED_BODY()

public:
	ABossArcher();

protected:
	virtual void DecidePattern(float DeltaTime) override;
	virtual void TickPattern(float DeltaTime) override;
	virtual void OnPatternEnd() override;
	virtual void HandleAttackNotify(FName NotifyName) override;

	// [평타]
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Shot")
	TSubclassOf<AProjectile> ArrowClass;

	// 관통샷 제외
	UPROPERTY(EditDefaultsOnly, Category = "Pattern")
	float DefaultRecoverTime = 0.6f;
	
	// [화살비]
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	float RainCooldown = 9.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	float RainWindupTime = 0.8f;

	// [관통 차지샷]
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Pierce")
	float PierceCooldown = 12.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Pierce")
	float PierceChargeTime = 1.5f;

	// 쏜 뒤 장전 빈틈
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Pierce")
	float PierceRecoverTime = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Trap")
	float TrapSetTime = 0.6f;


	// [몽타주]
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	UAnimMontage* RainMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Pierce")
	UAnimMontage* PierceMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Trap")
	UAnimMontage* TrapMontage = nullptr;



	// [가중치] => None은 평타 유지
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Weight")
	TMap<EBossArcherPattern, float> Weights;

	// [세부 설정]
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Shot")
	float ArrowSpeed = 2000.0f;

	// 발사 위치 => 앞 100, 위 150
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Shot")
	float MuzzleOffset = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Shot")
	float MuzzleHeight = 150.0f;

private:
	void BeginPattern(EBossArcherPattern Pattern, ACombatCharacter* Target);
	void SetStep(EBossArcherStep NewStep);
	void FinishPattern(float Recover);
	EBossArcherPattern PickPattern() const;

	// 기술들
	void LaunchRain();
	void FirePierce();
	void PlaceTrap();


	EBossArcherPattern CurrentPattern = EBossArcherPattern::None;
	EBossArcherStep Step = EBossArcherStep::Recover;

	float CurrentRecoverTime = DefaultRecoverTime;
};
