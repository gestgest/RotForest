// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Enemy/Enemy.h"
#include "EnemyPuffball.generated.h"

class ASlowZone;
class UNiagaraSystem;

UCLASS()
class ZOMBIEHUNTER1_API AEnemyPuffball : public AEnemy
{
	GENERATED_BODY()
	
public:
	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void StartAttack() override;
	virtual void HandleAttackNotify(FName NotifyName) override;
	virtual void OnDeath() override;
	virtual void OnRevive() override;

	UPROPERTY(EditAnywhere, Category = "Puffball")
	USoundBase* ExplosionSound = nullptr;

	UPROPERTY(EditAnywhere, Category = "Puffball")
	UNiagaraSystem* ExplosionEffect = nullptr;

	// 이 태그가 붙은 컴포넌트를 키움. 없으면 메시 전체
	UPROPERTY(EditAnywhere, Category = "Puffball")
	FName CapTag = TEXT("Cap");

	// 터진 자리에 깔 장판. 기본값: BP_SlowZone_Ink
	UPROPERTY(EditAnywhere, Category = "Puffball")
	TSubclassOf<ASlowZone> ZoneClass;

	UPROPERTY(EditAnywhere, Category = "Puffball")
	float ExplosionRadius = 350.f;

	UPROPERTY(EditAnywhere, Category = "Puffball")
	float InflateTime = 1.5f;

	// 부풀기 끝의 머리 크기 => 1.3이라면 130%
	UPROPERTY(EditAnywhere, Category = "Puffball")
	float InflateScale = 1.5f;

	// 부푸는 중 타겟이 이 거리(cm) 밖이면 다시 줄어든다
	UPROPERTY(EditAnywhere, Category = "Puffball")
	float DeflateDistance = 450.f;

	// 줄어드는 속도 => 1이라면 부푸는 속도와 같음
	UPROPERTY(EditAnywhere, Category = "Puffball")
	float DeflateRate = 1.f;


	UPROPERTY(EditAnywhere, Category = "Puffball")
	bool bDrawDebug = false;
	

private:
	UPROPERTY()
	USceneComponent* CapComponent = nullptr;

	void Explode();
	void TickInflate(float DeltaTime);
	void SetInflateVisual(float Alpha);
	void SpawnZone(const FVector& Center);
	void StopInflate();

	FVector CapBaseScale = FVector::OneVector;

	float InflateElapsed = 0.f;
	// 부풀고 있는지
	bool bInflating = false;
};
