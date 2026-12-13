// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Jobs/JobComponent.h"
#include "CombatCharacter.generated.h"

class UAnimMontage;
struct FBranchingPointNotifyPayload;
class UWidgetComponent;
class UChildActorComponent;
class UWeaponDataAsset;

/** 무기 슬롯 전용 로그 카테고리.
 *  출력 로그 창 → Categories 드롭다운에서 'LogWeapon'만 체크하면 무기 관련 로그만 볼 수 있다.
 *  (LogTemp에 섞어 쓰면 다른 노란 경고에 묻힌다) */
DECLARE_LOG_CATEGORY_EXTERN(LogWeapon, Log, All);

// 인자: 새 HP, 변화량(피해면 음수)
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnHPChanged, int32, int32);

UENUM(BlueprintType)
enum class ETeam : uint8
{
	Ally     UMETA(DisplayName = "아군"),   // 플레이어, 동료
	Enemy    UMETA(DisplayName = "적"),
	Neutral  UMETA(DisplayName = "중립"),  
};

UCLASS(Abstract)
class ZOMBIEHUNTER1_API ACombatCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ACombatCharacter();

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public: //핵심 함수
	// [Begin]
	virtual void CreateJobComponent();

	// [Init]
	// 직업에 맞는 능력 부여. => JobComponent에서 호출
	void ApplyJobStats(FJobStats Stats);

	// [공격]
	// 공격 몽타주를 반환. => 대체로 공격할때 호출
	UAnimMontage* GetAttackMontageForJob(EJobType JobType) const;

	virtual void Stun(float Duration);




protected: //핵심 함수의 부품

	// Virtual : 살아있음 → 죽음 전환 시 1회. 자식클래스가 AI 정지/콜리전 해제/연출 등을 구현.
	virtual void OnDeath() {}

	// 죽음 → 부활(풀 재사용 등) 전환 시 1회. 죽을 때 껐던 것들을 되돌린다. 
	virtual void OnRevive() {}

	UFUNCTION()
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);


	/** 공격 몽타주 Notify가 들어왔을 때 호출.
	 *  기본 구현은 현재 직업의 OnAttackNotify()로 넘긴다(플레이어/동료가 쓰던 동작).
	 *  직업이 없는 캐릭터(AEnemy)만 이걸 재정의해 자기 방식으로 타격한다. */
	virtual void HandleAttackNotify(FName NotifyName);

	
	// [변수]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Level = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Exp = 0;

	// 1레벨 → 2레벨에 필요한 경험치
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 ExpBase = 20;

	// 레벨당 필요 경험치 증가량 (필요량 = ExpBase + (Level-1) × ExpGrowth)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 ExpGrowth = 10;

	// SetHP로만 소통하자
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 HP = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Damage = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 MaxHP = 50;

	// 죽었는지 여부. HP<=0이면 true.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	bool IsDead = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackRange = 100.0f;

	// 받은 피해
	float DamageTakenMultiplier = 1.0f;

	// [공격 시간]
	// 마지막 공격 이후 누적 시간(TickAttack이 관리).
	float TimeSinceLastAttack = 0.0f;

	//공격 방향. TickAttack이 호출
	FVector AttackAimDir = FVector::ZeroVector;

	// 공격 포인트. 이 변수를 기준으로 움직여도 포인트를 고정해서 공격함.
	FVector AttackAimPoint = FVector::ZeroVector;
	bool bHasAttackAimPoint = false;

	// 현재 좌클릭 커서 위치. TickAttack에서 AttackAimPoint를 설정
	FVector DesiredAimPoint = FVector::ZeroVector;
	bool bHasDesiredAimPoint = false;



	/** 무기 슬롯이 스폰할 액터 클래스(Weapon_BP). 양손 슬롯이 같은 클래스를 쓴다 —
	 *  무기 액터는 빈 껍데기이고, 안의 메시는 직업이 런타임에 갈아끼우기 때문. 캐릭터 BP에서 지정. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSubclassOf<AActor> WeaponActorClass;

	/** 오른손 무기가 붙을 스켈레톤 소켓 이름. 캐릭터마다 스켈레톤이 다르면 BP에서 바꾼다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FName DefaultWeaponSocket = TEXT("weapon");

	// 무기 슬롯. 붙는 소켓은 무기 DA의 SocketName
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	UChildActorComponent* WeaponSlot = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Shield")
	USkeletalMesh* ShieldMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Shield")
	FName ShieldSocketName = TEXT("socket_shield");

	UPROPERTY(EditDefaultsOnly, Category = "Shield")
	USkeletalMeshComponent* ShieldMeshComponent = nullptr;



	/** JobAttackMontages에 없다면 호출되는 디폴트 공격 몽타주.  */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	UAnimMontage* DefaultAttackMontage = nullptr;

	/** 직업별 공격 몽타주 => 몽타주[키] */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TMap<EJobType, UAnimMontage*> JobAttackMontages;

	// 자동 공격 간격(초) => 직업이 없는 Enemy은 이거를 참조한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackInterval = 0.4f;


	// 현재 부착된 직업 컴포넌트(런타임 생성). 직업 없는 캐릭터는 null.
	UPROPERTY(BlueprintReadOnly, Category = "Job")
	UJobComponent* CurrentJob = nullptr;



	// 지금 장착한 무기. 장비는 캐릭터가 소유한다 — 직업이 바뀌어도 들고 있던 무기는 남는다.
	// Transient — 한 판 동안만 유효한 값이라 애셋/세이브에 굳으면 안 된다(BonusDamage와 같은 성격).
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Weapon")
	UWeaponDataAsset* EquippedWeapon = nullptr;

	// 지금 든 무기의 강화 단계. 무기를 바꾸면 0
	int32 EquippedWeaponLevel = 0;


	/** 지금 장착 중인 손의 메시 컴포넌트. EquipWeaponInHand가 갱신한다.
	 *  (궁수의 활 시위 애니처럼) 무기 메시를 직접 만져야 하는 직업이 이걸 집어간다. */
	UPROPERTY(BlueprintReadOnly, Category = "Weapon")
	USkeletalMeshComponent* WeaponMeshComponent = nullptr;

	// 머리 위 HP 바(스크린 스페이스). 서브클래스 "생성자"가 CreateHPBarComponent()를 불러야 생긴다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	UWidgetComponent* HPBarComponent = nullptr;

	// 전투 캐릭터의 상태/공격 디버그를 화면에 그린다
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Debug")
	bool bDebugCombat = false;


	// [함수]
	// [생성자]
	// 반드시 서브클래스 생성자에서만 호출할 것 => Companion 같은 생성자
	// ㄴ MyPlayer는 따로 UI가 있다.
	void CreateHPBarComponent();

	// [Begin]
	void InitWeaponSlot();


	// [Tick]
	// 공격 판단 쿨타임 함수. 자식 클래스의 Tick에서 호출.
	bool TickAttack(float DeltaTime, bool bWantsToAttack);

	// SetHP가 호출.
	void UpdateHPBar();
	bool TickStun(float DeltaTime);

	// 무기 슬롯을 Socket에 붙인다
	bool AttachWeaponSlot(FName Socket);

	// 전사일 때 발동. 방패 들기
	void RefreshShieldMesh();

	// HP 변화에 따라 IsDead를 바꾸고 OnDeath/OnRevive 훅을 전환 시점에 1회씩 호출. 
	void SetDead(bool bNewDead);
	
	//aim point 활성화.
	void SetDesiredAimPoint(const FVector& Point);

	void ClearDesiredAimPoint();



private:

	// map으로 한 이유 : 둔화장판이 여러 개인데 하나에 빠져나간 경우, 하나를 O(1)로 찾기위해
	TMap<TObjectKey<AActor>, float> SlowSources; 
	float CurrentSlow = 1.f; // 둔화율
	float BaseWalkSpeed = 0.f; // 기본 속도
	float StunRemaining = 0.f;

	// 메시 애님 인스턴스의 OnPlayMontageNotifyBegin에 바인딩 → HandleAttackNotify로 전달. 
	UFUNCTION()
	void OnMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& Payload);

	// 둔화
	void RefreshSlow();


public: //Property
	// 시작 시 부착할 직업 클래스. 비우면 직업 없이 동작한다(적 등). 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Job")
	TSubclassOf<UJobComponent> DefaultJobClass;

	// 무장 상태 
	// UCombatAnimInstance가 매 프레임 이 값을 bArmed 변수로 미러링해 AnimBP에 공급한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	bool bArmed = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	ETeam TeamType;


	void SetDamageReduction(float Reduction);
	void ClearDamageReduction();
	// 둔화
	void AddSlow(const AActor* Source, float SpeedMultiplier);
	void RemoveSlow(const AActor* Source);


	//여기서 호출하면 인라인화된다.
	int32 GetMaxHP() { return MaxHP; }
	int32 GetHP() { return HP; }
	int32 GetDamage() { return Damage; }
	int32 GetExpToNextLevel() const;
	int32 GetLevel() const { return Level; }

	bool GetIsDead() { return IsDead; }
	bool IsStunned() const { return StunRemaining > 0.f; }

	UJobComponent* GetJobComponent() const { return CurrentJob; }
	USkeletalMeshComponent* GetWeaponMeshComponent() const { return WeaponMeshComponent; }

	FOnHPChanged OnHPChanged;


	// 죽음 상태, HP바 갱신 
	UFUNCTION(BlueprintCallable, Category = "Combat")
	virtual void SetHP(int32 new_hp);

	void SetMaxHP(int32 NewMaxHP);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	virtual void AddHP(int32 add_hp);

	virtual void AddExp(int32 Amount);
	
	virtual void ApplyLevelUp();
	virtual ACombatCharacter* GetSkillTarget() const { return nullptr; }

	


	void EquipWeapon(USkeletalMesh* NewMesh);

	// 무기를 갈아끼우고 손 슬롯 반영까지 한다.
	// 무기 획득처(픽업/상점/보상)는 전부 이 함수 하나로 들어온다.
	bool EquipWeaponItem(UWeaponDataAsset* Item);

	// 이 무기를 지금 것과 바꿀 가치가 있는지. 직업이 맞고 공격력이 더 높아야 한다.
	bool WantsWeaponItem(UWeaponDataAsset* Item) const;

	// 지금 장착 무기의 메시를 직업이 지정한 손에 다시 끼운다.
	void RefreshWeaponMesh();

	int32 GetEquippedWeaponLevel() const { return EquippedWeaponLevel; }
	
	// 든 무기를 1단계 강화. 무기가 없으면 false => 대체로 true다
	bool UpgradeEquippedWeapon();

	// 장착한 무기의 공격력. 무기가 없으면 0.
	int32 GetEquippedWeaponPower() const;

	void ResetEquippedWeaponLevel() { EquippedWeaponLevel = 0; }

	UWeaponDataAsset* GetEquippedWeapon() const { return EquippedWeapon; }




	// 직업(Job)
	// 실제 적용할 자동 공격 간격(초). 직업 값이 유효하면 그것, 아니면 아래 AttackInterval 폴백. 
	UFUNCTION(BlueprintPure, Category = "Combat|Stats")
	float GetAttackInterval() const;


	// 공격을 시작한 순간에 고정해 둔 공격 방향(월드, 수평).
	// 타격 프레임(Notify)엔 몸이 이미 다른 데를 보고 있을 수 있어 이 값으로 때린다.
	FVector GetAttackAimDir() const;

	static bool CanAttackTeam(ETeam Attacker, ETeam Victim);

};
