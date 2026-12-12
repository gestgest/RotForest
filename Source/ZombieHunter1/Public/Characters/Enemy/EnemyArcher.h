// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Enemy/Enemy.h"
#include "AI/RangedAction.h"
#include "EnemyArcher.generated.h"

enum class EArcherState : uint8
{
	Approach, // 멀다 => 부모 추격
	Flank,  // 사거리 안인데 벽에 막힘
	Retreat, // 너무 가깝다
	Hold, // 쏴라
};

UCLASS()
class ZOMBIEHUNTER1_API AEnemyArcher : public AEnemy
{
	GENERATED_BODY()
	
public:
	AEnemyArcher();

	virtual void Tick(float DeltaTime) override;
protected:
	virtual void StartAttack() override;
	virtual void HandleAttackNotify(FName NotifyName) override;
	virtual bool CanTrack() const override { return false; }
	virtual void OnDeath() override;
	virtual void OnRevive() override;

	UPROPERTY(EditAnywhere, Category="Archer")
	TSubclassOf<AProjectile> ArrowClass;

	// 이 거리(cm) 안으로 오면 뒤로 물러남
	UPROPERTY(EditAnywhere, Category = "Archer")
	float KeepAwayDistance = 500.0f;

	// 조준 시간(초) => 이 시간 뒤 발사
	UPROPERTY(EditAnywhere, Category = "Archer")
	float AimTime = 0.6f;

	// 한 번에 물러나는 거리(cm)
	UPROPERTY(EditAnywhere, Category = "Archer")
	float RetreatStep = 300.0f;

	UPROPERTY(EditAnywhere, Category = "Archer")
	float ArrowSpeed = 1500.0f;

	// 발사 위치 => 앞 60, 위 60
	UPROPERTY(EditAnywhere, Category = "Archer")
	float MuzzleOffset = 60.0f;

	UPROPERTY(EditAnywhere, Category = "Archer")
	float MuzzleHeight = 60.0f;

private:
	void Decide();
	void FireArrow();
	void ResetArcher();

	ERangedAction State = ERangedAction::Approach;

	TWeakObjectPtr<ACombatCharacter> AimTarget;
	bool bAiming = false;
	float AimRemaining = 0.f;

	// 절약용
	float NextDecideTime = 0.f;
	float ShotCooldown = 0.f;
};
