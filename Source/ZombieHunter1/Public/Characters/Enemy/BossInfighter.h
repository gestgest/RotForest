#pragma once

#include "CoreMinimal.h"
#include "Characters/Enemy/Boss.h"

class UNiagaraSystem;
class ABossRock;

// 패턴
enum class EInfighterPattern : uint8
{
	None,
	Charge,
	Slam,
	Rock
};


// 패턴이라 안하고 step이라 하는 이유. 돌진, 땅찍기와 같은 걸 패턴이라고 하려고
// 아래 작은 범위를 step으로 설정하자.
enum class EInfighterStep : uint8
{
	// Chase는 따로 bool 변수로 표시함
	ChargeWindup, // 준비 동작
	Charge, // 돌진
	SlamWindup, 
	RockWindup, 
	Recover // 돌진 이후 멈추기
};

#include "BossInfighter.generated.h"

UCLASS()
class ZOMBIEHUNTER1_API ABossInfighter : public ABoss
{
	GENERATED_BODY()

protected:
	virtual void DecidePattern(float DeltaTime) override;
	virtual void TickPattern(float DeltaTime) override;
	virtual void OnPatternEnd() override;

	// [변수 : 패턴]

	// 패턴 확률
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	float PatternChance = 0.3f;

	// 이 거리 안이면 펀치 위주 => 가깝다의 정의
	UPROPERTY(EditDefaultsOnly, Category = "Pattern")
	float CloseRange = 300.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern")
	float RecoverTime = 1.0f;

	// 연계 패턴 뒤 빈틈
	UPROPERTY(EditDefaultsOnly, Category = "Pattern")
	float BigRecoverTime = 1.8f;

	// [돌진]
	// 돌진 탐지 최대 범위
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	float ChargeTriggerMaxDistance = 2000.0f;

	// 돌진 전 대기 시간
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	float WindupTime = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	float ChargeSpeed = 5000.0f;

	// 돌진시간 => 20000 가속도면 31m
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	float ChargeTime = 1.3f;


	// 돌진 데미지 배수
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	float ChargeDamageMultiplier = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	float ChargeHitRadius = 120.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	float ChargeDamagedHeight = 600.0f;

	// 충돌 범위
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	float ChargePower = 1400.0f;

	// 대기 함수
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	UAnimMontage* WindupMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	UAnimMontage* ChargeMontage = nullptr;

	// 공격 적중 시 재생할 사운드
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Charge")
	USoundBase* ChargeSound = nullptr;

	// [땅때리기]

	// 들어올려서 찍기까지 => SlamMontage의 내리찍는 프레임과 맞추기
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Slam")
	float SlamWindupTime = 1.2f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Slam")
	float SlamRadius = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Slam")
	float SlamDamageMultiplier = 3.5f;

	// 범위 피해 공통 넉백 (땅때리기, 바위)
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Slam")
	float SlamPower = 900.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Slam")
	float SlamHeight = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Slam")
	UAnimMontage* SlamMontage = nullptr;

	// 찍는 순간 이펙트 (먼지, 균열). 반경 500 기준 크기
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Slam")
	UNiagaraSystem* SlamEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Slam")
	USoundBase* SlamSound = nullptr;

	// HP가 0에 가까울 때 범위 => 풀피는 SlamRadius
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Slam")
	float SlamMaxRadius = 750.0f;

	// 주사위 간격
	UPROPERTY(EditAnywhere, Category = "Pattern")
	float PatternInterval = 1.2f;

	// [연속] 2페이즈 패턴 한 번의 동작 수 => 2~4
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Combo")
	int32 ComboCountMin = 2;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Combo")
	int32 ComboCountMax = 4;

	// 2번째 동작부터 돌진 준비 시간
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Combo")
	float ChargeComboWindupTime = 0.3f;


	// [바위] 가장 먼 대상이 이 거리 이상이면 던질 수 있음
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rock")
	float RockMinDistance = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rock")
	float RockMaxDistance = 3000.0f;

	// 던질 수 있을 때 연속 대신 바위를 고를 확률
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rock")
	float RockChance = 0.5f;

	// 들어올려서 던지기까지 => RockMontage의 던지는 프레임과 맞추기
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rock")
	float RockWindupTime = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rock")
	float RockFlightTime = 0.9f;

	// 보스 위치에서 이만큼 위에서 출발
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rock")
	float RockSpawnHeight = 250.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rock")
	float RockDamageMultiplier = 2.0f;

	// 기본값: BP_BossRock
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rock")
	TSubclassOf<ABossRock> RockClass;

	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Rock")
	UAnimMontage* RockMontage = nullptr;


	// HP가 0에 가까울 때 땅찍기 들어올리는 시간 => 풀피는 SlamWindupTime
	UPROPERTY(EditDefaultsOnly, Category = "Pattern|Slam")
	float SlamMinWindupTime = 0.6f; //min


private:
	void BeginPattern(ACombatCharacter* Target);
	void BeginRock(ACombatCharacter* Target);
	void NextAction();
	void SetStep(EInfighterStep NewStep);
	void FinishPattern();
	void ThrowRock();

	// [돌진]
	void TickCharge();
	void OnChargeFinished();

	// [땅때리기]
	void DoSlam();
	void OnSlamFinished();
	float GetSlamRadius() const; // 반지름이 순차적으로 커지기 때문
	float GetSlamWindupTime() const; // 2번 3번은 빠르게 쳐야하기 때문

	void HitArea(const FVector& Center, float Radius, float DamageMultiplier);
	void PlayImpact(UNiagaraSystem* Effect, USoundBase* Sound, const FVector& Location, float Scale);
	FVector GetFeetLocation() const;

	// 가장 먼 적
	ACombatCharacter* FindFarthestTarget(float MaxDistance) const;

	EInfighterPattern CurrentPattern = EInfighterPattern::None;
	EInfighterStep Step = EInfighterStep::ChargeWindup; // 패턴상태
	int RepeatIndex = 0; // 연속 땅치기, 연속 돌진
	int32 RepeatCount = 1; // 이번 패턴의 동작 수 => 1페이즈 1, 2페이즈 2~4

	FVector ChargeDir = FVector::ZeroVector;
	FVector RockTarget = FVector::ZeroVector; // 착지 지점
	bool bChargeHit = false;
	float SaveWalkSpeed = 0.f;
	float CurrentRecoverTime = 0.f;
};
