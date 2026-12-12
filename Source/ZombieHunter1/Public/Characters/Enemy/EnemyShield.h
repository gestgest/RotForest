// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Enemy/Enemy.h"
#include "EnemyShield.generated.h"


enum class EShieldState : uint8
{
	Normal, // 기본 : 방패치기, 방패막기, 걸어가기
	Windup, // 돌진 예비동작
	Charge, // 돌진
	Recover // 돌진 후 멈춤
};

UCLASS()
class ZOMBIEHUNTER1_API AEnemyShield : public AEnemy
{
	GENERATED_BODY()
	
public:
	virtual void Tick(float DeltaTime) override;

	// 맞는 함수
	virtual void TakeHit(int32 Amount, ACombatCharacter* Attacker) override;
	virtual void Stun(float Duration) override;
protected:
	virtual void StartAttack() override;
	virtual void OnDeath() override;
	virtual void OnRevive() override;


	// [방패]
	// 정면 ± 이 각도(도) => 60이라면 120° 부채꼴
	UPROPERTY(EditAnywhere, Category = "Shield")
	float BlockAngle = 60.0f;

	// 0.7이라면 피해 -70%
	UPROPERTY(EditAnywhere, Category = "Shield")
	float BlockReduction = 0.7f;

	UPROPERTY(EditAnywhere, Category = "Shield")
	UAnimMontage* BlockMontage = nullptr;

	UPROPERTY(EditAnywhere, Category = "Shield")
	USoundBase* BlockSound = nullptr;



	// [돌진]
	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float ChargeMinDistance = 400.0f;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float ChargeMaxDistance = 1200.0f;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float ChargeCooldown = 6.0f;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float ChargeWindupTime = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float ChargeTime = 0.8f;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float ChargeSpeed = 1500.0f;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float RecoverTime = 0.6f;

	// 피해 = Damage × 이 값 => 8 × 1.5 = 12
	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float ChargeDamageMultiplier = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float ChargeHitRadius = 120.0f;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float ChargeKnockback = 600.0f;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	float StunDuration = 0.8f;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	UAnimMontage* ChargeWindupMontage = nullptr;

	UPROPERTY(EditAnywhere, Category = "Shield|Charge")
	UAnimMontage* ChargeMontage = nullptr;

private:
	bool IsFrontHit(const ACombatCharacter* Attacker) const;
	void TryStartCharge();
	void TickCharge();
	void SetState(EShieldState NewState);


	TWeakObjectPtr<ACombatCharacter> ChargeTarget;
	EShieldState State = EShieldState::Normal;
	float StateTime = 0.f;
	float ChargeCooldownRemaining = 0.f;
	float NextDecideTime = 0.f;

	float SavedWalkSpeed = 0.f;
	FVector ChargeDir = FVector::ForwardVector;
	bool bChargeHit = false;
	bool bEngaged = false;
public:
	virtual bool CanTrack() const override;

};
