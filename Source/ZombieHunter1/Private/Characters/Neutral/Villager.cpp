// Fill out your copyright notice in the Description page of Project Settings.

#include "Characters/Neutral/Villager.h"
#include "Characters/CombatRegistrySubsystem.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"

#include "EngineUtils.h"
#include "AIController.h"
#include "NavigationSystem.h"

AVillager::AVillager()
{
	PrimaryActorTick.bCanEverTick = true;

	TeamType = ETeam::Ally;

	// 걷는 방향으로 자연스럽게 회전 (동료와 동일한 설정)
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 360.0f, 0.0f);

	// 스폰되면 자동으로 AI 컨트롤러가 빙의
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// 주민은 비무장 — UCombatAnimInstance가 이 값으로 비무장 idle/walk 블렌드를 고른다
	bArmed = false;

	// 머리 위 HP 바 — 적/동료처럼 맞으면 닳는 게 보이게. 위젯 클래스는 BP에서 지정(안 하면 그냥 안 보임).
	CreateHPBarComponent();
}

void AVillager::BeginPlay()
{
	Super::BeginPlay();

	SetHP(MaxHP);

	AICon = Cast<AAIController>(GetController());
	if (!AICon)
	{
		SpawnDefaultController();
		AICon = Cast<AAIController>(GetController());
	}

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	OnHPChanged.AddUObject(this, &AVillager::OnSelfHPChanged);
}

void AVillager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsDead)
	{
		return;
	}

	if (TickStun(DeltaTime))
	{
		return;
	}

	// 도망 중인 경우
	if (bFleeing)
	{
		FleeRemaining -= DeltaTime;
		if (FleeRemaining > 0.f)
		{
			return;
		}
		
		bFleeing = false;
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
		OnFleeEnded();
		return;
	}

	UpdateBehavior(DeltaTime);
}


void AVillager::OnDeath()
{
	// 이동을 끊고, 시체가 길을 막지 않게 콜리전을 끈 뒤 잠시 후 제거 (ACompanion::OnDeath와 같은 패턴)
	if (AICon)
	{
		AICon->StopMovement();
	}

	StopAnimMontage();

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	SetLifeSpan(CorpseLifeSpan);
}

void AVillager::OnSelfHPChanged(int32 NewHP, int32 Delta)
{
	// 한대 맞은 경우
	if (Delta < 0 && NewHP > 0)
	{
		StartFlee();
	}
}

// 도망 시작
void AVillager::StartFlee()
{
	if (!AICon)
	{
		return;
	}

	bFleeing = true;
	FleeRemaining = FleeDuration;

	FVector RunDir = GetActorLocation() - FindFleeFrom();
	RunDir.Z = 0.0f;
	if (!RunDir.Normalize())
	{
		// 보는 방향 정반대로
		RunDir = -GetActorForwardVector();
	}

	const FVector Target = GetActorLocation() + RunDir * FleeDistance;

	// nav
	FNavLocation OnNav;
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (NavSys && NavSys->ProjectPointToNavigation(Target, OnNav, FVector(300.f, 300.f, 300.f)))
	{
		// 50 정도 오차면 그냥 도착
		AICon->MoveToLocation(OnNav.Location, 50.f); 
	}
	else
	{
		AICon->MoveToLocation(Target, 50.f);
	}
}

// 적 있는 위치
FVector AVillager::FindFleeFrom() const
{
	const FVector MyLocation = GetActorLocation();

	if (const UCombatRegistrySubsystem* Registry = GetWorld()->GetSubsystem<UCombatRegistrySubsystem>())
	{
		if (const ACombatCharacter* Nearest = Registry->FindNearestOfEnemy(MyLocation, ETeam::Enemy, FleeScanRadius))
		{
			return Nearest->GetActorLocation();
		}
	}

	if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		return Player->GetActorLocation();
	}
	return MyLocation; 
}
