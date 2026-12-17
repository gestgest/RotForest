// Fill out your copyright notice in the Description page of Project Settings.


#include "Zones/ChurchHealZone.h"

#include "Characters/Ally/MyPlayer.h"
#include "Characters/Companion.h"
#include "Characters/PartyComponent.h"

#include "TimerManager.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"

AChurchHealZone::AChurchHealZone()
{
	Cooldown = 60.f;
}

// 25% 기준으로 측정
int32 AChurchHealZone::GetCostFor(AMyPlayer* Player) const
{
	TArray<ACombatCharacter*> Targets;
	GetHealTargets(Player, Targets);

	int32 Total = 0;
	for (ACombatCharacter* Target : Targets)
	{
		const int32 MaxHP = FMath::Max(1, Target->GetMaxHP());
		const int32 Missing = MaxHP - Target->GetHP();

		// 올림 나눗셈 => 26%면 2구간
		const int32 Steps = (Missing * HealPriceSteps + MaxHP - 1) / MaxHP;
		Total += Cost * Steps;
	}
	return Total;
}
FText AChurchHealZone::GetCostText(AMyPlayer* Player) const
{
	return Player ? Super::GetCostText(Player) : FText::GetEmpty();
}

bool AChurchHealZone::CanInteract(AMyPlayer* Player, FText& OutFailMsg) const
{
	TArray<ACombatCharacter*> Targets;
	GetHealTargets(Player, Targets);
	if (Targets.Num() == 0)
	{
		OutFailMsg = FText::FromString(TEXT("치료가 필요한 사람이 없습니다."));
		return false;
	}
	return true;
}

void AChurchHealZone::HandleInteract(AMyPlayer* Player)
{
	TArray<ACombatCharacter*> Targets;
	GetHealTargets(Player, Targets); // 탐색

	// 힐 모션 주기
	for (ACombatCharacter* Target : Targets)
	{
		Target->SetHP(Target->GetMaxHP());

		if (!HealEffect)
		{
			continue;
		}

		const FVector Position(0.f, 0.f, -Target->GetSimpleCollisionHalfHeight() / 2);
		UNiagaraComponent* Effect = UNiagaraFunctionLibrary::SpawnSystemAttached(HealEffect, Target->GetRootComponent(), 
			NAME_None, Position, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);

		if (Effect && HealEffectDuration > 0.f)
		{
			FTimerHandle Handle;
			Target->GetWorldTimerManager().SetTimer(
				Handle, Effect, &UNiagaraComponent::Deactivate, // 시간이 되면 끄는 함수를 호출해줘
				HealEffectDuration, false);
		}
	}

	// 매세지
	const FText Msg = FText::Format(FText::FromString(TEXT("{0}명을 치료했습니다.")), Targets.Num());
	Player->ShowNotification(Msg, ENotifyType::Gain);
}

// 플레이어 + 살아있는 동료 중 HP가 깎인 사람이 있는지
// ㄴ bool은 안 써도 된다. 어차피 없으면 OutTargets가 없으니
void AChurchHealZone::GetHealTargets(AMyPlayer* Player, TArray<ACombatCharacter*>& OutTargets) const
{
	OutTargets.Reset();
	if (!Player)
	{
		return;
	}

	TArray<ACombatCharacter*> Members;
	Members.Add(Player);

	if (UPartyComponent* Party = Player->GetParty())
	{
		for (ACompanion* Companion : Party->GetCompanions())
		{
			Members.Add(Companion);
		}
	}

	// 다친사람이 있는지
	for (ACombatCharacter* Member : Members)
	{
		// 죽지않고 다친경우
		if (IsValid(Member) && !Member->GetIsDead() && Member->GetHP() < Member->GetMaxHP())
		{
			OutTargets.Add(Member);
		}
	}
}
