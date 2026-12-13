// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Projectiles/Zone.h"
#include "FireZone.generated.h"

class ACombatCharacter;
class UNiagaraComponent;

UCLASS()
class ZOMBIEHUNTER1_API AFireZone : public AZone
{
	GENERATED_BODY()
	
public:	
	AFireZone();

	void Init(int NewDamage, ACombatCharacter* NewOwner);
protected:
	virtual void OnZoneTick(const TArray<ACombatCharacter*>& Inside) override;

	UPROPERTY(VisibleAnywhere)
	UNiagaraComponent* Effect;

private:
	float Damage;

};
