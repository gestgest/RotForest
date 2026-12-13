// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Projectiles/Zone.h"
#include "SlowZone.generated.h"

class UDecalComponent;

UCLASS()
class ZOMBIEHUNTER1_API ASlowZone : public AZone
{
	GENERATED_BODY()
	
public:	
	ASlowZone();


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnZoneTick(const TArray<ACombatCharacter*>& Inside) override;

	UPROPERTY(VisibleAnywhere)
	UDecalComponent* Decal;

	// 0.5라면 이동속도 -50%
	UPROPERTY(EditAnywhere, Category = "SlowZone")
	float SlowRate = 0.5f;

private:
	TSet<TWeakObjectPtr<ACombatCharacter>> Affected;

};
