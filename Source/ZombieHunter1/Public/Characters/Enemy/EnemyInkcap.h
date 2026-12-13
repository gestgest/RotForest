// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Enemy/Enemy.h"
#include "AI/RangedAction.h"
#include "EnemyInkcap.generated.h"

class ASlowZone;

UCLASS()
class ZOMBIEHUNTER1_API AEnemyInkcap : public AEnemy
{
	GENERATED_BODY()
	
public:
	virtual void Tick(float DeltaTime) override;
	virtual void TakeHit(int32 Amount, ACombatCharacter* Attacker) override;
	virtual void Stun(float Duration) override;

protected:
	virtual void BeginPlay() override;
	virtual void StartAttack() override;
	virtual void HandleAttackNotify(FName NotifyName) override;
	virtual bool CanTrack() const override { return false; }
	virtual void OnDeath() override;
	virtual void OnRevive() override;

	UPROPERTY(EditAnywhere, Category = "Inkcap")
	TSubclassOf<ASlowZone> ZoneClass;

	UPROPERTY(EditAnywhere, Category="Inkcap")
	float Cooldown = 6.0f;

	// 이 거리(cm)를 유지
	UPROPERTY(EditAnywhere, Category = "Inkcap")
	float KeepDistance = 600.0f;

	// 오차범위 : 150이라면 450~750에서 멈춤
	UPROPERTY(EditAnywhere, Category = "Inkcap")
	float DistanceTolerance = 150.0f;

	UPROPERTY(EditAnywhere, Category = "Inkcap")
	float RetreatStep = 300.0f;

	UPROPERTY(EditAnywhere, Category = "Inkcap")
	float CancelDelay = 1.0f;

private:
	void Decide();
	void CancelCast();
	void ClearZone();
	void OnCastEnded(UAnimMontage* Montage, bool bInterrupted);
	void SpawnZone();
	void ResetInkcap();

	TWeakObjectPtr<ASlowZone> Zone;
	ERangedAction State = ERangedAction::Approach;
	TWeakObjectPtr<ACombatCharacter> CastTarget;

	float CooldownRemaining = 0.f;

	// 시전중이냐. 애니메이션 진행중
	bool bCasting = false;

	float NextDecideTime = 0.f;

};
