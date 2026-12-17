// Fill out your copyright notice in the Description page of Project Settings.

#include "Zones/GaugeZone.h"

#include "Characters/Ally/MyPlayer.h"
#include "Characters/Neutral/BuildingNpc.h"
#include "Characters/CombatCharacter.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"

#include "Kismet/GameplayStatics.h"

#include "UI/ZoneGaugeWidget.h"

#include "Engine/Engine.h"

// Sets default values
AGaugeZone::AGaugeZone()
{
	PrimaryActorTick.bCanEverTick = true;

	// 박스 트리거
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	RootComponent = TriggerBox;
	TriggerBox->SetBoxExtent(FVector(150.0f, 150.0f, 100.0f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 시각화용 발판 메시(메시는 BP에서 지정)
	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(RootComponent);
	PadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GaugeWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("GaugeWidget"));
	GaugeWidgetComp->SetupAttachment(RootComponent);
	GaugeWidgetComp->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	GaugeWidgetComp->SetWidgetSpace(EWidgetSpace::Screen);
	GaugeWidgetComp->SetDrawSize(FVector2D(260.0f, 70.0f));
	GaugeWidgetComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// Called when the game starts or when spawned
void AGaugeZone::BeginPlay()
{
	Super::BeginPlay();

	// 유니티의 OntriggerEnter, Exit 함수 설정
	//if (TriggerBox)
	//{
	//	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AGaugeZone::OnTriggerBeginOverlap);
	//	TriggerBox->OnComponentEndOverlap.AddDynamic(this, &AGaugeZone::OnTriggerEndOverlap);
	//}

	SpawnNpc();
	UpdateGaugeWidget();
}

void AGaugeZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 대화중에 언로드돼도 플레이어에 남지 않게
	if (IsValid(CurrentPlayer))
	{
		CurrentPlayer->ClearCurrentZone(this);
	}
	// 이 오브젝트가 사라진 경우 npc도 사라진다.
	if (AActor* NpcActor = Npc.Get())
	{
		NpcActor->Destroy();
	}

	Super::EndPlay(EndPlayReason);
}

// Called every frame
void AGaugeZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 완성 후 쿨다운 진행
	if (CooldownRemaining > 0.0f)
	{
		CooldownRemaining = FMath::Max(0.0f, CooldownRemaining - DeltaTime);
		UpdateGaugeWidget();
	}
}

void AGaugeZone::Interact(AMyPlayer* Player)
{
	if (!IsValid(Player) || !IsInteractable())
	{
		return;
	}

	if (bConsumed)
	{
		NotifyFail(Player, GetConsumedMsg());
		return;
	}
	// 아 아직 쿨타임이 남았다면
	if (CooldownRemaining > 0.0f)
	{
		const FText Msg = FText::Format(FText::FromString(TEXT("{0}초 후에 다시 이용할 수 있습니다.")), FMath::CeilToInt(CooldownRemaining));
		NotifyFail(Player, Msg);
		return;
	}

	FText FailMsg;
	if (!CanInteract(Player, FailMsg))
	{
		NotifyFail(Player, FailMsg);
		return;
	}
	const int32 Price = GetCostFor(Player);
	if (!Player->TrySpendMoney(Price))
	{
		FailMsg = FText::Format(FText::FromString(TEXT("돈이 부족합니다. ({0} 금화 필요)")), Price);
		NotifyFail(Player, FailMsg);
		return;
	}

	HandleInteract(Player);
	UGameplayStatics::PlaySoundAtLocation(this, SuccessSound, GetActorLocation());

	if (bOneShot)
	{
		bConsumed = true;
	}
	else
	{
		CooldownRemaining = Cooldown;
	}

	UpdateGaugeWidget();
}

void AGaugeZone::SetFocusedPlayer(AMyPlayer* Player)
{
	CurrentPlayer = Player;
	UpdateGaugeWidget();
}

void AGaugeZone::RestorePadState(int32 InCost, bool bInConsumed)
{
	bConsumed = bInConsumed;
	UpdateGaugeWidget();
}

void AGaugeZone::UpdateGaugeWidget()
{
	if (!GaugeWidgetComp)
	{
		return;
	}

	if (UZoneGaugeWidget* Gauge = Cast<UZoneGaugeWidget>(GaugeWidgetComp->GetWidget()))
	{
		Gauge->SetTitle(GetZoneTitle());
		Gauge->SetCostText(GetCostText(CurrentPlayer));

		Gauge->SetBarVisible(Cooldown > 0.f);
		// 쿨타임이 있다면
		if (Cooldown > 0.f)
		{ 
			Gauge->SetPercent(bConsumed ? 0.0f : 1.0f - CooldownRemaining / Cooldown);
		}
	}
}


void AGaugeZone::NotifyFail(AMyPlayer* Player, const FText& Msg)
{
	if (!Msg.IsEmpty())
	{
		Player->ShowNotification(Msg, ENotifyType::Blocked);
	}
	// 실패 사운드
	UGameplayStatics::PlaySoundAtLocation(this, FailSound, GetActorLocation());
}

void AGaugeZone::SpawnNpc()
{
	if (!NpcClass)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	ACombatCharacter* Spawned = GetWorld()->SpawnActor<ACombatCharacter>
		(NpcClass, GetActorLocation() + NpcOffset, GetActorRotation(), Params);

	if (!Spawned)
	{
		return;
	}

	// 빙의 때 Owner가 AI 컨트롤러로 바뀌므로 발판으로 되돌림
	Spawned->SetOwner(this);

#if WITH_EDITOR
	Spawned->SetFolderPath(TEXT("Spawned/Map"));
#endif

	Npc = Spawned;

	// 살아있는지 죽어있는지 알려주는 옵저버 함수
	Spawned->OnHPChanged.AddUObject(this, &AGaugeZone::OnNpcHPChanged); 
}
void AGaugeZone::OnNpcHPChanged(int32 NewHP, int32 /*Delta*/)
{
	if (NewHP <= 0)
	{
		DisableZone();
	}
}

// 죽으면 npc 비활성화
void AGaugeZone::DisableZone()
{
	bDisabled = true;

	if (IsValid(CurrentPlayer))
	{
		CurrentPlayer->ClearCurrentZone(this);
	}

	GaugeWidgetComp->SetVisibility(false);
}

FText AGaugeZone::GetCostText(AMyPlayer* Player) const
{
	if (bConsumed)
	{
		return FText::GetEmpty();
	}
	return FText::Format(FText::FromString(TEXT("{0}")), GetCostFor(Player));
}

bool AGaugeZone::IsInteractable() const
{
	if (bDisabled)
	{
		return false;
	}
	const ABuildingNpc* BuildingNpc = Cast<ABuildingNpc>(Npc.Get());
	return !BuildingNpc || BuildingNpc->CanTalk();
}
