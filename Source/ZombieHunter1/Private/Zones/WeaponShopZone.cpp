#include "Zones/WeaponShopZone.h"
#include "Characters/Ally/MyPlayer.h"
#include "Items/ItemDataAsset.h"
#include "Items/WeaponPickup.h"
#include "Components/SkeletalMeshComponent.h"

AWeaponShopZone::AWeaponShopZone()
{
	DisplayMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("DisplayMesh"));
	DisplayMesh->SetupAttachment(RootComponent);
	DisplayMesh->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
	DisplayMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	bOneShot = true;
}

void AWeaponShopZone::BeginPlay()
{
	if (WeaponPool.Num() > 0)
	{
		FRandomStream Stream(static_cast<int32>(GetTypeHash(GetActorLocation().GridSnap(100.0))));
		SaleWeapon = WeaponPool[Stream.RandRange(0, WeaponPool.Num() - 1)];
	}
	if (SaleWeapon)
	{
		DisplayMesh->SetSkeletalMeshAsset(SaleWeapon->Mesh);
	}
	
	// 부모 begin에 zonetitle, getcostfor가 있기 때문에 그렇다.
	Super::BeginPlay();
}

int32 AWeaponShopZone::GetCostFor(AMyPlayer* Player) const
{
	return SaleWeapon ? FMath::RoundToInt(SaleWeapon->Price * BuyPriceMultiplier) : 0;
}

bool AWeaponShopZone::CanInteract(AMyPlayer* Player, FText& OutFailMsg) const
{
	if (!SaleWeapon || !PickupClass)
	{
		OutFailMsg = FText::FromString(TEXT("팔 수 있는 무기가 없습니다."));
		return false;
	}
	return true;
}


void AWeaponShopZone::HandleInteract(AMyPlayer* Player)
{
	// 발밑에 픽업으로 떨궈 줍기
	const FTransform SpawnTM(Player->GetActorLocation());
	AWeaponPickup* Pickup = GetWorld()->SpawnActorDeferred<AWeaponPickup>
		(PickupClass, SpawnTM, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	if (Pickup)
	{
		Pickup->WeaponItemData = SaleWeapon;
		Pickup->FinishSpawning(SpawnTM);
	}

	DisplayMesh->SetVisibility(false);
	SaleWeapon = nullptr;
}

FText AWeaponShopZone::GetZoneTitle() const
{
	if (bConsumed || !SaleWeapon)
	{
		return FText::FromString(TEXT("품절"));
	}
	return SaleWeapon->Name;
}

FText AWeaponShopZone::GetConsumedMsg() const
{
	return FText::FromString(TEXT("품절된 무기입니다."));
}


