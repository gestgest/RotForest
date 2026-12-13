// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Characters/CombatCharacter.h"
#include "Zone.generated.h"

class ACombatCharacter;

UCLASS()
class ZOMBIEHUNTER1_API AZone : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AZone();

	void Init(ACombatCharacter* NewOwner);
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnZoneTick(const TArray<ACombatCharacter*> & Insize) {}

	bool IsTarget(ACombatCharacter* Character) const;

	TWeakObjectPtr<ACombatCharacter> OwnerCharacter;
	ETeam OwnerTeam = ETeam::Enemy;

	UPROPERTY(EditAnywhere, Category = "Zone")
	float Radius = 300.f;

	UPROPERTY(EditAnywhere, Category = "Zone")
	float Duration = 5.f;

	// 검사 시간
	UPROPERTY(EditAnywhere, Category="Zone")
	float Interval = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Zone|Debug")
	bool bDrawDebug = false;

	UPROPERTY(EditAnywhere, Category = "Zone|Debug")
	FColor DebugColor = FColor::White;

private:
	void CheckZone();
	FTimerHandle CheckTimer;
};
