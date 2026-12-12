// Fill out your copyright notice in the Description page of Project Settings.

#include "Zones/CompanionSpawnZone.h"
#include "Characters/Ally/MyPlayer.h"
#include "Characters/PartyComponent.h"
#include "Core/ZombieGameInstance.h"
#include "Engine/Engine.h"

bool ACompanionSpawnZone::CanInteract(AMyPlayer* Player, FText& OutFailMsg) const
{
	UPartyComponent* Party = Player ? Player->GetParty() : nullptr;
	if (!Party)
	{
		return false;
	}

	// e동료가 꽉 찼다면
	if (!Party->CanRecruit(GetWorld()))
	{
		OutFailMsg = FText::FromString(TEXT("동료 인원이 가득 찼습니다."));
		return false;
	}
	return true;

}

// 동료 모집
void ACompanionSpawnZone::HandleInteract(AMyPlayer* Player)
{
	if (UPartyComponent* Party = Player->GetParty())
	{
		Party->RecruitCompanion(GetJobComponent());
	}

}

//ACompanionSpawnZone::
void ACompanionSpawnZone::SetIconMeshComponent(USkeletalMeshComponent* Comp)
{
	IconMeshComp = Comp;
}

void ACompanionSpawnZone::ChangeIconMesh()
{
	TSubclassOf<UJobComponent> JobClass = GetJobComponent();
	if (JobClass && IconMeshComp)
	{
		// CDO에 묻는 것이므로 "지금 장착한 무기"가 아니라 "이 직업의 기본 무기"를 물어야 한다.
		IconMeshComp->SetSkeletalMeshAsset(JobClass.GetDefaultObject()->GetDefaultWeaponMesh());
	}

	UpdateGaugeWidget();
}

//나의 잡 컴포넌트 : 여기서 주를 이룬다.
TSubclassOf<UJobComponent> ACompanionSpawnZone::GetJobComponent()
{
	TSubclassOf<UJobComponent>* Found = JobComponents.Find(JobType);
	return Found ? *Found : nullptr; //value값을 줘라
}

FText ACompanionSpawnZone::GetZoneTitle() const
{
	if (const UZombieGameInstance* GI = GetGameInstance<UZombieGameInstance>())
	{
		return GI->GetJobDisplayName(JobType);
	}

	return Super::GetZoneTitle();
}

void ACompanionSpawnZone::SetJobType(EJobType NewJobType)
{
	JobType = NewJobType;
	ChangeIconMesh();
}
