// Fill out your copyright notice in the Description page of Project Settings.


#include "Projectiles/FireZone.h"
#include "Characters/Enemy/Enemy.h"

#include "NiagaraComponent.h"


// Sets default values
AFireZone::AFireZone()
{
	Effect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Effect"));
	Effect->SetupAttachment(RootComponent);
}

void AFireZone::Init(int32 NewDamage, ACombatCharacter* NewOwner)
{
	Damage = NewDamage;
	AZone::Init(NewOwner);
}

void AFireZone::OnZoneTick(const TArray<ACombatCharacter*>& Inside)
{
	for (ACombatCharacter* Target : Inside)
	{
		if (AEnemy* Enemy = Cast<AEnemy>(Target))
		{
			Enemy->TakeHit(Damage, OwnerCharacter.Get());
		}
		// 적이 화염장판 적는경우
	}
}
