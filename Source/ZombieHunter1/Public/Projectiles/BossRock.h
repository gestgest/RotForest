#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Characters/CombatCharacter.h"
#include "BossRock.generated.h"

class UStaticMeshComponent;
class UProjectileMovementComponent;
class UNiagaraSystem;

UCLASS()
class ZOMBIEHUNTER1_API ABossRock : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ABossRock();

	// 던지는 시늉.
	void Launch(const FVector& InTarget, float FlightTime, int32 InDamage, ETeam InTeam);
protected:
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* Mesh;

	UPROPERTY(VisibleAnywhere)
	UProjectileMovementComponent* Movement;

	UPROPERTY(EditAnywhere, Category = "Rock")
	UNiagaraSystem* Effect = nullptr;

	UPROPERTY(EditAnywhere, Category = "Rock")
	USoundBase* Sound = nullptr;

	UPROPERTY(EditAnywhere, Category = "Rock")
	float Radius = 300.f;

	UPROPERTY(EditAnywhere, Category = "Rock")
	float Power = 900.f;

	UPROPERTY(EditAnywhere, Category = "Rock")
	float Height = 500.f;

private:
	FTimerHandle LandTimer;
	FVector Target = FVector::ZeroVector;
	int32 Damage = 0;
	ETeam Team = ETeam::Enemy;

	// 부딪힌 경우 (Damage)
	void Land();
};
