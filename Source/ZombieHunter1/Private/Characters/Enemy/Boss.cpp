#include "Characters/Enemy/Boss.h"
#include "Characters/Ally/MyPlayer.h"
#include "Characters/CombatRegistrySubsystem.h"

#include "GameFramework/CharacterMovementComponent.h"

#include "Engine/OverlapResult.h"

#include "Map/InfiniteMapGenerator.h" // 클리어 기록을 남길 곳 (POIStates)
#include "Core/ZombieSlayerGameMode.h" // 좀비 강화

#include "Items/WeaponPickup.h" // 바닥에 떨굴 전리품
#include "Items/ItemDataAsset.h"

#include "UI/MyCanvas.h"

#include "Kismet/GameplayStatics.h" // FinishSpawningActor


void ABoss::BeginPlay()
{
    Super::BeginPlay();
    HomeLocation = GetActorLocation();

    if (AZombieSlayerGameMode* GM = GetWorld()->GetAuthGameMode<AZombieSlayerGameMode>())
    {
        GM->ApplyRotToBoss(this);
        ResetForSpawn();
    }
}

void ABoss::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdateEncounter();
    UpdatePattern(DeltaTime);
    UpdateReturn();
}

void ABoss::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (bInCombat)
    {
        bInCombat = false;
        if (UMyCanvas* Canvas = GetPlayerCanvas())
        {
            Canvas->EndBossEncounter(this);
        }
    }
    Super::EndPlay(EndPlayReason);
}

// 추격
// 추격
ACombatCharacter* ABoss::FindTrackTarget()
{
    UCombatRegistrySubsystem* Reg = GetWorld()->GetSubsystem<UCombatRegistrySubsystem>();

    // 보스존 안의 가장 가까운 대상
    if (ACombatCharacter* Near = Reg ? Reg->FindNearestOfEnemy(HomeLocation, ETeam::Ally, ReturnRange) : nullptr)
    {
        return Near;
    }

    ACombatCharacter* Charged = PatternTarget.Get();
    if (Charged && !Charged->GetIsDead() && IsInsideReturn(Charged->GetActorLocation()))
    {
        return Charged;
    }
    return nullptr;
}

void ABoss::OnDeath()
{
    Super::OnDeath();   // AI정지 + 몽타주중단 + 이동차단 + 콜리전해제 + 경험치 + DeadEnemySignal

    SetLifeSpan(5.0f);  // 보스는 풀 반납이 없으니 시체를 직접 치운다

    // 드롭은 마을 소속과 무관하다 — bHomeSet 체크보다 위에 둬야 소속 없는 보스도 전리품을 남긴다
    SpawnDropPickup();

    if (AZombieSlayerGameMode *GM = GetWorld()->GetAuthGameMode<AZombieSlayerGameMode>())
    {
        GM->OnBossKilled();
    }


    // 여기서 기록하지 않으면 청크가 언로드될 때 시체까지 Destroy되고,
    // 다시 방문했을 때 생성기가 아무것도 모른 채 풀피 보스를 새로 세운다.
    if (!bHomeSet)
    {
        return;
    }

    //죽였다는 값 설정
    if (AInfiniteMapGenerator* Generator = HomeGenerator.Get())
    {
        Generator->MarkBossKilled(HomeChunk);
    }
}





// [init]
void ABoss::SetHome(AInfiniteMapGenerator* InGenerator, const FIntPoint& InCenterChunk, float InArenaRadius)
{
    HomeGenerator = InGenerator;
    HomeChunk = InCenterChunk;
    bHomeSet = (InGenerator != nullptr);

    if (InArenaRadius > 0.0f)
    {
        ReturnRange = InArenaRadius;
    }
}

void ABoss::SetHP(int32 new_hp)
{
    Super::SetHP(new_hp);

    // 이미 2페이지라면 또는 죽었다면
    if (bPhase2 || IsDead)
    {
        return;
    }

    // 2페이지
    if (new_hp <= MaxHP * Phase2HPRatio)
    {
        bPhase2 = true;
        OnPhase2();
    }
}

// [Tick]
void ABoss::UpdatePattern(float DeltaTime)
{
    if (IsDead || !bInCombat)
    {
        if (bInPattern)
        {
            EndPattern();
        }
        return;
    }

    PatternTime += DeltaTime;

    if (bInPattern)
    {
        TickPattern(DeltaTime);
    }
    else
    {
        DecidePattern(DeltaTime);
    }

}

void ABoss::UpdateEncounter()
{
    // this는 월드 안에 사는 객체 => 즉 객체를 넣으면 알아서 월드를 알 수 있다.
    AMyPlayer* Player = Cast<AMyPlayer>(UGameplayStatics::GetPlayerCharacter(this, 0));

    bool bShouldCombat = false;

    // 플레이어가 죽지 않았다면
    if (!IsDead && Player && !Player->GetIsDead())
    {
        // 범위를 벗어나면 UI 종료
        const float Radius = bInCombat ? LeaveCombatRadius : CombatRadius;
        bShouldCombat = FVector::DistSquared2D(GetActorLocation(), Player->GetActorLocation()) <= FMath::Square(Radius);
    }

    if (bShouldCombat == bInCombat)
    {
        return;
    }
    bInCombat = bShouldCombat;

    UMyCanvas* Canvas = GetPlayerCanvas();
    if (!Canvas)
    {
        return;
    }

    // 전투중
    if (bInCombat)
    {
        Canvas->StartBossEncounter(this, BossName);
    }
    else
    {
        Canvas->EndBossEncounter(this);
    }
}

void ABoss::UpdateReturn()
{
    if (IsDead || bInPattern)
    {
        return;
    }

    const float HomeArriveRadius = 300.0f; // 집 도착 판정 반지름
    const float HomeDist = FVector::Dist2D(GetActorLocation(), HomeLocation);

    // 만약 집으로 돌아가는 중이라면
    if (bReturningHome)
    {
        // 도착
        if (HomeDist <= HomeArriveRadius)
        {
            bReturningHome = false;
            if (AAIController* AI = Cast<AAIController>(GetController()))
            {
                AI->StopMovement();
            }
            bPhase2 = false;
            ResetForSpawn();
        }
        return;
    }

    // 집 근처면 대기
    if (HomeDist <= HomeArriveRadius)
    {
        //bReturningHome = false;
        //if (AAIController* AI = Cast<AAIController>(GetController()))
        //{
        //    AI->StopMovement();
        //}
        //bPhase2 = false; // 피 회복했으니 1페이지
        //ResetForSpawn();

        return;
    }

    // 울타리를 너무 넘어간 경우 울타리 안에 쫒을 대상이 없으면 복귀
    if (HomeDist > ReturnRange + 500.0f || !FindTrackTarget())
    {
        StartReturnHome();
    }
}


void ABoss::StartReturnHome()
{
    bReturningHome = true;
    PatternTarget.Reset();

    if (AAIController* AI = Cast<AAIController>(GetController()))
    {
        AI->ClearFocus(EAIFocusPriority::Gameplay);
        AI->MoveToLocation(HomeLocation);
    }
    
}

void ABoss::SpawnDropPickup()
{
    UWorld* World = GetWorld();
    if (!World || !DropPickupClass || DropTable.Num() == 0)
    {
        return;
    }
    // 떨굴 무기 한 자루를 고른다
    UWeaponDataAsset* Drop = DropTable[FMath::RandRange(0, DropTable.Num() - 1)];
    if (!Drop)
    {
        return;
    }

    const FTransform SpawnTM(FRotator::ZeroRotator, GetActorLocation());

    // 지연 스폰: WeaponPickup의 BeginPlay가 WeaponItemData->Mesh를 읽어 외형을 꽂는다.
    // 그 전에 데이터를 넣어야 무기가 보인다.
    AWeaponPickup* Pickup = World->SpawnActorDeferred<AWeaponPickup>(
        DropPickupClass, SpawnTM, this, nullptr,
        ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

    if (!Pickup)
    {
        return;
    }

    Pickup->WeaponItemData = Drop;

    UGameplayStatics::FinishSpawningActor(Pickup, SpawnTM);

    // 청크가 언로드될 때 같이 치워지게 등록 — 안 하면 아무도 안 치우는 미아가 된다
    if (AInfiniteMapGenerator* Generator = HomeGenerator.Get())
    {
        Generator->RegisterChunkActor(HomeChunk, Pickup);
    }
}



bool ABoss::IsInsideReturn(const FVector& Location) const
{
    return FVector::DistSquared2D(HomeLocation, Location) <= FMath::Square(ReturnRange);
}


bool ABoss::CanTrack() const
{
    // 집으로 돌아가는 경우가 아닌 경우
    return !bInPattern && !bReturningHome;
}


void ABoss::StartPattern(ACombatCharacter* Target)
{
    bInPattern = true;
    PatternTime = 0.f;
    PatternTarget = Target;
}

void ABoss::EndPattern()
{
    bInPattern = false;
    PatternTime = 0.f;
    OnPatternEnd();
}

UMyCanvas* ABoss::GetPlayerCanvas() const
{
    AMyPlayer* Player = Cast<AMyPlayer>(UGameplayStatics::GetPlayerCharacter(this, 0));
    return Player ? Player->GetCanvasWidget() : nullptr;
}
