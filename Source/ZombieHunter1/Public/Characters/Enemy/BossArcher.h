// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Enemy/Boss.h"

class ATrapZone;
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
	virtual void BeginPlay() override;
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


	// [화살비 동작]
	// 떨어지는 화살 BP => 평타 화살 복제본, 넉백 0
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	TSubclassOf<AProjectile> RainArrowClass;

	// 쏘아 올린 뒤 첫 화살까지
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	float RainFallDelay = 1.0f;

	// 0.1이라면 0.1초마다 한 발
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	float RainInterval = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	int32 RainArrowCount = 20;

	// 4라면 4발마다 1발은 대상 근처
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	int32 RainTargetEvery = 4;

	// 대상 중심 뿌리는 반경
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	float RainRadius = 800.0f;

	// 대상 근처 화살 오차
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	float RainNearRadius = 150.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	float RainHeight = 1500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rain")
	float RainSpeed = 2500.0f;

	// [관통 동작]
	// bPierce 켠 화살 BP
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Pierce")
	TSubclassOf<AProjectile> PierceArrowClass;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Pierce")
	float PierceSpeed = 3500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Pierce")
	float PierceRange = 2500.0f;

	// 부모 Damage에 곱함
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Pierce")
	float PierceDamageMultiplier = 3.0f;

	// 발사 직전 방향 고정 시간 => 옆으로 피하는 타이밍
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Pierce")
	float PierceLockTime = 0.4f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Pierce")
	float PierceWidth = 120.0f;

	// 예고 직선
	UPROPERTY(VisibleAnywhere, Category = "Pattern|Pierce")
	UDecalComponent* PierceDecal;

	// [덫 동작]
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Trap")
	TSubclassOf<ATrapZone> TrapClass;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Trap")
	int32 TrapCount = 3;

	// 첫 개는 대상 발밑, 나머지는 이 반경 안
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Trap")
	float TrapScatterRadius = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Trap")
	float TrapDamageMultiplier = 1.5f;

private:
	void BeginPattern(EBossArcherPattern Pattern, ACombatCharacter* Target);
	void SetStep(EBossArcherStep NewStep);
	void FinishPattern(float Recover);
	EBossArcherPattern PickPattern() const;
	bool CanPick(EBossArcherPattern Pattern) const;

	// 기술들
	void LaunchRain();
	void FirePierce();
	void PlaceTrap();

	void DropRainArrow();
	void AimPierce();
	FVector GetFeet(const ACombatCharacter* Target) const;


	TWeakObjectPtr<ACombatCharacter> RainTarget;
	EBossArcherPattern CurrentPattern = EBossArcherPattern::None;
	EBossArcherStep Step = EBossArcherStep::Recover;

	FVector PierceDir = FVector::ForwardVector;
	FTimerHandle RainTimer;

	float CurrentRecoverTime = DefaultRecoverTime;
	int32 RainArrowsLeft = 0;

};
