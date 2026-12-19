#pragma once

#include "CoreMinimal.h"
#include "Projectiles/Zone.h"
#include "TrapZone.generated.h"

/**
 * 
 */
UCLASS()
class ZOMBIEHUNTER1_API ATrapZone : public AZone
{
	GENERATED_BODY()
	
public:
	ATrapZone();

	void SetDamage(int32 NewDamage) { Damage = NewDamage; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnZoneTick(const TArray<ACombatCharacter*>& Inside) override;

	UPROPERTY(VisibleAnywhere)
	UDecalComponent* Decal;

	// 깔린 뒤 밟아도 안 터지는 시간
	UPROPERTY(EditAnywhere, Category = "Trap")
	float ArmTime = 0.8f;

	// 함정에 걸리면 멈춰야한다. 그래서 이동속도 감소 100% 
	UPROPERTY(EditAnywhere, Category = "Trap")
	float SlowRate = 1.f;

	UPROPERTY(EditAnywhere, Category = "Trap")
	float SlowDuration = 1.5f;

private:
	TWeakObjectPtr<ACombatCharacter> Rooted;

	int32 Damage = 0;
	float ArmLeft = 0.f; // 잠시 안 터지기 위해 버티는 시간
	bool bTriggered = false;
};
