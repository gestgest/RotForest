// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Enemy/Enemy.h"
#include "EnemyPuffball.generated.h"

/**
 * 
 */
UCLASS()
class ZOMBIEHUNTER1_API AEnemyPuffball : public AEnemy
{
	GENERATED_BODY()
	
public:
	AEnemyPuffball();

private:
	void Explode();

};
