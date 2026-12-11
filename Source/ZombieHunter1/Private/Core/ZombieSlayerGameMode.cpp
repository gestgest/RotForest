// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ZombieSlayerGameMode.h"

#include "Map/InfiniteMapGenerator.h"

#include "Sound/SoundBase.h"
#include "Characters/CombatRegistrySubsystem.h" // 보스까지 포함해 적 전체를 훑기 위해


//begin
void AZombieSlayerGameMode::StartPlay()
{
    Super::StartPlay();

    // 무한맵 생성기 캐시 — 스폰 링이 마을(안전지대)을 피하도록 질의할 대상.
    // 없는 레벨(무한맵이 아닌 맵)이면 null로 남고, 마을 회피 없이 기존과 동일하게 동작한다.
    TArray<AActor*> FoundGenerators;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AInfiniteMapGenerator::StaticClass(), FoundGenerators);
    if (FoundGenerators.Num() > 0)
    {
        MapGenerator = Cast<AInfiniteMapGenerator>(FoundGenerators[0]);
    }

    AZombieSlayerGameMode::init();

    AZombieSlayerGameMode::Spawn();

    GetWorldTimerManager().SetTimer(
        SpawnTimerHandle,           // 타이머 핸들
        this,                        // 호출할 객체
        &AZombieSlayerGameMode::Spawn,  // 호출할 함수
        SpawnInterval,                        // 간격
        true                         // 반복 여부 (true = 반복)
    );

    // 리쉬 검사: 뒤처져 지형을 잃는 적을 주기적으로 회수
    GetWorldTimerManager().SetTimer(
        LeashTimerHandle,
        this,
        &AZombieSlayerGameMode::RecycleFarEnemies,
        LeashCheckInterval,
        true
    );

    GetWorldTimerManager().SetTimer(
        RotTimerHandle,
        this,
        &AZombieSlayerGameMode::UpdateRot,
        RotUpdateInterval,
        true
    );
}



void AZombieSlayerGameMode::init()
{
    EnemySize = 0;
    CoinSize = 0;

    for (const FEnemySpawnEntry& Entry : EnemySpawnTable)
    {
        if (!Entry.EnemyClass)
        {
            continue;
        }
        for (int32 i = 0; i < Entry.PoolCount; i++)
        {
            InitEnemy(Entry.EnemyClass);
        }
    }

    for (int32 i = 0; i < Max_Coin_Size; i++)
    {
        InitCoin(i);
    }
}


void AZombieSlayerGameMode::InitEnemy(TSubclassOf<AEnemy> Class)
{
    FVector SpawnLocation = FVector(0, 0, 90);
    FRotator SpawnRotation = FRotator::ZeroRotator;

    // SpawnParameters 설정
    FActorSpawnParameters spawnParams;
    spawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // Enemy 스폰
    AEnemy* NewEnemy = GetWorld()->SpawnActor<AEnemy>(
        Class,
        SpawnLocation,
        SpawnRotation,
        spawnParams
    );

    if (NewEnemy)
    {
        NewEnemy->SetID(EnemyPool.Num());
#if WITH_EDITOR
        NewEnemy->SetFolderPath(TEXT("Spawned/Enemies")); // 아웃라이너 정리용 (에디터 전용)
#endif
        // (1) DormantByClass.FindOrAdd(Class.Get()) == DormantByClass[Class.Get()]
        // (2)  DormantByClass[Class.Get()].Add()
        DormantByClass.FindOrAdd(Class.Get()).Add(EnemyPool.Num());
        EnemyPool.Add(NewEnemy);  // 풀에 추가
        NewEnemy->EnterPoolDormancy();  // 숨김 + 콜리전/이동/틱 정지 (숨김만으론 중력에 낙하)
    }

}

void AZombieSlayerGameMode::InitCoin(int32 Index)
{
    FVector SpawnLocation = FVector(0, 0, 90);
    FRotator SpawnRotation = FRotator::ZeroRotator;

    // SpawnParameters 설정
    FActorSpawnParameters spawnParams;
    spawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ACoin* newCoin = GetWorld()->SpawnActor<ACoin>(
        CoinClass,
        SpawnLocation,
        SpawnRotation,
        spawnParams
    );

    newCoin->setID(Index);
    newCoin->SetCanGet(false);

    if (newCoin)
    {
#if WITH_EDITOR
        newCoin->SetFolderPath(TEXT("Spawned/Coins")); // 아웃라이너 정리용 (에디터 전용)
#endif
        CoinPool.Add(newCoin);
        newCoin->SetActorHiddenInGame(true);  // 비활성화
    }
}

void AZombieSlayerGameMode::Spawn()
{
    UpdateWave();
    SpawnEnemy();
    SpawnCoin();
}

void AZombieSlayerGameMode::UpdateWave()
{
    WavePhaseTime += SpawnInterval;

    // bursh 타임을 알리는 까마귀 소리
    if (!bInBurst && !bWarned && WavePhaseTime >= ClamDuration - BurstWarningTime)
    {
        if (BurstWarningSound)
        {
            UGameplayStatics::PlaySound2D(this, BurstWarningSound);
        }

        bWarned = true;
        DebugWave(TEXT("까마귀 예고"));
    }
    const float PhaseLength = bInBurst ? BurstDuration : ClamDuration;

    // Toggle
    if (WavePhaseTime >= PhaseLength)
    {
        bInBurst = !bInBurst;
        WavePhaseTime = 0;
        bWarned = false;

        bForceFill = bInBurst;
        DebugWave(bInBurst ? TEXT("러쉬 시작") : TEXT("휴식 시작"));
    }
}




// 풀에서 대기 중(숨김)인 적을 레벨 상한까지만 깨워 시야 밖 링에 배치한다.
void AZombieSlayerGameMode::SpawnEnemy()
{
    AMyPlayer* MyPlayer =
        Cast<AMyPlayer>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
    if (!MyPlayer)
    {
        return;
    }
    const FVector PlayerLocation = MyPlayer->GetActorLocation();
    if (bInBurst)
    {
        SpawnBurst(PlayerLocation, MyPlayer->GetLevel());
    }
    else
    {
        SpawnDefaultEnemy(PlayerLocation, MyPlayer->GetLevel());
    }
}

// spawnCoin에 넣음
void AZombieSlayerGameMode::RecycleFarCoins(const FVector& PlayerLocation)
{
    for (int32 i = 0; i < CoinPool.Num(); i++)
    {
        ACoin * Coin = CoinPool[i];
        // null인지, 숨겼는지
        if (!IsValid(Coin) || Coin->IsHidden())
        {
            continue;
        }

        // 거리 비교
        const FVector CoinLocation = Coin->GetActorLocation();
        const bool bTooFar = FVector::Dist2D(CoinLocation, PlayerLocation) > LeashDistance;
        if (bTooFar)
        {
            DestroyCoin(i);
        }
    }
}

// 무한맵 리쉬: 플레이어에서 너무 멀어졌거나(청크 언로드로 지형 상실 직전) 이미 낙하한 적을
// 플레이어 근처 NavMesh 위로 재배치한다. 
void AZombieSlayerGameMode::RecycleFarEnemies()
{
    AMyPlayer* myPlayer =
        Cast<AMyPlayer>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
    if (!myPlayer)
    {
        return;
    }

    const FVector playerLocation = myPlayer->GetActorLocation();
    const FVector upVector(0, 0, 90.0f);

    for (AEnemy* enemy : EnemyPool)
    {
        // 풀 대기 중이거나 죽어서 사망 연출 중인 적은 건드리지 않는다
        if (!IsValid(enemy) || enemy->IsHidden() || enemy->GetIsDead())
        {
            continue;
        }

        const FVector enemyLocation = enemy->GetActorLocation();
        const bool bTooFar = FVector::Dist2D(enemyLocation, playerLocation) > LeashDistance;
        const bool bFalling = enemyLocation.Z < FallZThreshold;
        if (!bTooFar && !bFalling)
        {
            continue;
        }

        // 도주하다가 적을 못 잡은 경우 그냥 반납하지말고 순간이동 시키자.

        // 시야 밖 스폰 링으로 재배치 — 눈앞 순간이동이 보이지 않게. 실패하면 다음 주기에 재시도.
        FNavLocation resultLocation;
        if (FindReachablePointInRing(playerLocation, resultLocation))
        {
            enemy->TeleportForLeash(resultLocation.Location + upVector);
            ApplyRotToEnemy(enemy);
            enemy->ResetForSpawn(); // 리쉬된 적은 새 적 취급
        }
    }

    // 멀리 떨어진 코인도 같은 주기에 회수
    RecycleFarCoins(playerLocation);
}

void AZombieSlayerGameMode::UpdateRot()
{
    RotElapsedTime += RotUpdateInterval;
    
    // RotGraceTime 시간까지는 난이도 오르지 않기
    if (RotElapsedTime > RotGraceTime)
    {
        RotFromTime += RotPerMinute * (RotUpdateInterval / 60.0f);
    }

    // 보스: 목표 = 잡은 수 × BossRotPerKill
    const float BossTarget = BossKillCount * BossRotPerKill;
    const float BossRampSpeed = BossRotPerKill / FMath::Max(BossRotRampTime, 0.01f); // 0 나눗셈 방지
    RotFromBossCurrent = FMath::FInterpConstantTo(RotFromBossCurrent, BossTarget, RotUpdateInterval, BossRampSpeed); // 직선 그래프

    // 디버깅
    if (bDebugRot && GEngine)
    {
        GEngine->AddOnScreenDebugMessage(7001, RotUpdateInterval + 0.5f, FColor::Green,
            FString::Printf(TEXT("Rot %.2f (Time %.2f + Boss %.2f, Kills %d) %.0fs"),
                GetRot(), RotFromTime, RotFromBossCurrent, BossKillCount, RotElapsedTime));
    }
}

// 적에게 적용 (하나하나)
void AZombieSlayerGameMode::ApplyRotToEnemy(AEnemy* Enemy) const
{
    const float Rot = GetRot();
    const float HPMul = 1.0f + Rot * HPPerRot;
    const float DamageMul = 1.0f + Rot * DamagePerRot;

    Enemy->ApplyStatMultiplier(HPMul, DamageMul);
}

void AZombieSlayerGameMode::SpawnBurst(const FVector& PlayerLocation, int32 Level)
{
    // 레벨1 => 5, 레벨4 => 17 (기본값 기준)
    const int32 MaxActive = FMath::Min(
        Max_Enemy_Size,
        StartEnemyCount + (Level - 1) * EnemyPerLevel);

    int32 ToSpawn = 0;
    for (int32 i = EnemySize; i < MaxActive; i++)
    {
        if (bForceFill || FMath::FRand() < BurstEnemyChance)
        {
            ToSpawn++;
        }
    }
    bForceFill = false;

    int32 Spawned = 0;
    for (int32 i = 0; i < ToSpawn; i++)
    {
        AEnemy* Enemy = FindDormantEnemy(Level);
        if (!Enemy)
        {
            break;
        }

        FNavLocation ResultLocation;

        // 주변 스폰 가능한데를 찾아봐
        if (!FindReachablePointInRing(PlayerLocation, ResultLocation))
        {
            continue;
        }
        WakeEnemyAt(Enemy, ResultLocation.Location);
        Spawned++;
    }

    if (Spawned > 0)
    {
        DebugWave(FString::Printf(TEXT("적 %d 생성"), Spawned));
    }
}

// 평범한 생성
void AZombieSlayerGameMode::SpawnDefaultEnemy(const FVector & PlayerLocation, int32 Level)
{
    if (FMath::FRand() >= EnemyChance)
    {
        return;
    }

    const int32 EnemyCount = FMath::RandRange(DefaultSpawnEnemyMin, DefaultSpawnEnemyMax);

    int32 Spawned = 0;
    for (int32 i = 0; i < EnemyCount; i++)
    {
        AEnemy* Enemy = FindDormantEnemy(Level);
        if (!Enemy)
        {
            break;
        }

        // 스폰 가능한 지점을 찾아보자
        FNavLocation Center;
        if (!FindReachablePointInRing(PlayerLocation, Center))
        {
            continue;
        }
        WakeEnemyAt(Enemy, Center.Location);
        Spawned++;
    }

    if (Spawned > 0)
    {
        DebugWave(FString::Printf(TEXT("적 %d 생성"), Spawned));
    }
}

// 쉬고 있는 적을 찾아라
AEnemy* AZombieSlayerGameMode::FindDormantEnemy(int32 Level) const
{
    // 몬스터 종류
    TArray<AEnemy*> Candidates;
    TArray<float> Weights;
    float TotalWeight = 0.f;

    for (const FEnemySpawnEntry& Entry : EnemySpawnTable)
    {
        // 적정레벨이 아니면 제외
        if (!Entry.EnemyClass || Level < Entry.MinLevel || Entry.Weight <= 0.f)
        {
            continue;
        }

        const TArray<int32>* Dormant = DormantByClass.Find(Entry.EnemyClass.Get());

        if (!Dormant || Dormant->Num() == 0)
        {
            continue;
        }

        AEnemy* Enemy = EnemyPool[Dormant->Last()];
        if (!IsValid(Enemy))
        {
            continue;
        }

        Candidates.Add(Enemy);
        Weights.Add(Entry.Weight);
        TotalWeight += Entry.Weight;
    }

    if (Candidates.Num() == 0)
    {
        return nullptr;
    }

    // 랜덤 가중치
    float Roll = FMath::FRandRange(0.f, TotalWeight);
    for (int32 i = 0; i < Candidates.Num(); i++)
    {
        Roll -= Weights[i];
        if (Roll <= 0.f)
        {
            return Candidates[i];
        }
    }
    return Candidates.Last();
}

void AZombieSlayerGameMode::WakeEnemyAt(AEnemy* Enemy, const FVector& Location)
{
    const FVector UpVector(0, 0, 90.0f);

    if (TArray<int32>*Dormant = DormantByClass.Find(Enemy->GetClass()))
    {
        // EnemyPool[Dormant->Last()] == Enemy 사실 이거 안해도 가능하다.
        if (Dormant->Num() > 0 && EnemyPool[Dormant->Last()] == Enemy)
        {
            Dormant->Pop();
        }
    }
    Enemy->OnAIController();

    // pivot이 정 가운데라서 90
    Enemy->SetActorLocation(Location + UpVector);
    Enemy->WakeFromPool();
    ApplyRotToEnemy(Enemy);
    Enemy->ResetForSpawn();

    EnemySize++;
}

// [러쉬]/[휴식] 태그 + 현재 적/코인 수 => bDebugWave 켜야 보임
void AZombieSlayerGameMode::DebugWave(const FString& Message) const
{
    if (!bDebugWave || !GEngine)
    {
        return;
    }

    const TCHAR* Tag = bInBurst ? TEXT("[러쉬]") : TEXT("[휴식]");
    const FColor Color = bInBurst ? FColor::Red : FColor::Cyan;

    GEngine->AddOnScreenDebugMessage(-1, 3.0f, Color,
        FString::Printf(TEXT("%s %s (적 %d / 코인 %d)"), Tag, *Message, EnemySize, CoinSize));
}

void AZombieSlayerGameMode::ApplyRotToBoss(AEnemy* Boss) const
{
    const float Rot = GetRot();
    const float HPMul = 1.0f + Rot * BossHPPerRot;
    const float DamageMul = 1.0f + Rot * BossDamagePerRot;

    Boss->ApplyStatMultiplier(HPMul, DamageMul);
}   


// 플레이어 기준 SpawnMinDistance~SpawnMaxDistance 링 안에서 NavMesh 위 지점을 찾는다.
// 장애물 위나 NavMesh 빈 곳에 찍힐 수 있어 여러 번 시도한다.
bool AZombieSlayerGameMode::FindReachablePointInRing(const FVector& Center, FNavLocation& OutLocation) const
{
    UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    if (!NavSys)
    {
        return false;
    }

    for (int32 Attempt = 0; Attempt < 20; Attempt++)
    {
        const float Angle = FMath::FRandRange(0.0f, 2.0f * PI);
        const float Dist = FMath::FRandRange(SpawnMinDistance, SpawnMaxDistance);

        const FVector Candidate = Center + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, 0.0f);

        if (NavSys->ProjectPointToNavigation(Candidate, OutLocation, FVector(400.0f, 400.0f, 1000.0f)))
        {
            // 투영 과정에서 링 안쪽(=시야 안)으로 크게 끌려왔으면 무효 — 팝인 방지
            if (FVector::Dist2D(OutLocation.Location, Center) >= SpawnMinDistance * 0.8f)
            {
                // 마을은 안전지대 — 지점이 마을 발자국 안이면 버리고 재시도 (좀비마을은 허용)
                if (MapGenerator && MapGenerator->IsLocationInVillage(OutLocation.Location))
                {
                    continue;
                }
                return true;
            }
        }
    }
    return false;
}


void AZombieSlayerGameMode::SpawnCoin()
{
    AMyPlayer* MyPlayer =
        Cast<AMyPlayer>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
    if (!MyPlayer)
    {
        return;
    }

    if (FMath::FRand() >= CoinChance)
    {
        return;
    }


    // 레벨1 => 5, 레벨2 => 10, 레벨4 이상 => 20 (기본값 기준)
    const int32 MaxActive = FMath::Min(
        Max_Coin_Size,
        StartCoinCount + (MyPlayer->GetLevel() - 1) * CoinPerLevel
    );

    // [속도] 이번에 새로 만들 최대 개수 => 기본 1, 보스 1마리당 +CoinPerBossKill
    const int32 MaxSpawnThisTick = 1 + BossKillCount * CoinPerBossKill;
    int32 SpawnedThisTick = 0;

    const FVector UpVector(0, 0, 90.0f);


    // 쉬는 코인을 찾아보자
    for (ACoin* Coin : CoinPool)
    {
        // 꽉 찬 경우
        if (CoinSize >= MaxActive || SpawnedThisTick >= MaxSpawnThisTick)
        {
            break;
        }

        if (!IsValid(Coin) || !Coin->IsHidden())
        {
            continue;
        }

        // 이것도 확률인데 흐음...

        FNavLocation ResultLocation;

        //NavMesh 위 영역 찾기
        if (!FindReachablePointInRing(MyPlayer->GetActorLocation(), ResultLocation))
        {
            continue;
        }
        Coin->SetActorLocation(ResultLocation.Location + UpVector);
        Coin->SetActorEnableCollision(true);
        Coin->SetActorHiddenInGame(false);
        Coin->SetCanGet(true);

        CoinSize++;
        SpawnedThisTick++;
    }

    if (SpawnedThisTick > 0)
    {
        DebugWave(FString::Printf(TEXT("코인 %d 생성"), SpawnedThisTick));
    }

}

//signal을 받아야지 될듯
void AZombieSlayerGameMode::DieEnemy(int Index)
{
    //범위 검사 || null 검사
    if (!EnemyPool.IsValidIndex(Index) || !IsValid(EnemyPool[Index]))
    {
        return;                      // 풀 소속이 아닌 적(보스)은 여기서 걸러짐
    }
    AEnemy* Enemy = EnemyPool[Index];

    if (Enemy->IsHidden())
    {
        return;
    }   

    
    EnemySize--;
    Enemy->EnterPoolDormancy();  // 풀로 반납 (숨김 + 콜리전/이동/틱 정지)
    DormantByClass.FindOrAdd(Enemy->GetClass()).Add(Index);
}

//signal을 받아야지 될듯
void AZombieSlayerGameMode::DestroyCoin(int index)
{
    // 코인이 없거나 숨겨졌다면
    if (!CoinPool.IsValidIndex(index) || !IsValid(CoinPool[index]) || CoinPool[index]->IsHidden())
    {
        return;
    }

    CoinSize--;
    // null이 아니면, 근데 숨겨져있다면
    CoinPool[index]->SetCanGet(false);
    CoinPool[index]->SetActorEnableCollision(false); // 물리 비활성화
    CoinPool[index]->SetActorHiddenInGame(true);  // 비활성화
}

// 플레이어가 죽으면(OnDeath) 적들의 시간을 멈추고,
// 부활하면(OnRevive) 다시 흐르게 한다. 플레이어 자신은 안 얼리므로 죽음 애니메이션은 그대로 재생된다.
void AZombieSlayerGameMode::SetEnemiesFrozen(bool bFrozen)
{
    // 풀(enemyPool)이 아니라 레지스트리를 도는 이유: 보스는 맵 생성기가 스폰하므로 풀에 없다.
    // 풀에서 꺼내지 않는 적이 앞으로 더 생겨도 이 함수는 그대로 두면 된다.
    if (UCombatRegistrySubsystem* Registry = GetWorld()->GetSubsystem<UCombatRegistrySubsystem>())
    {
        TArray<ACombatCharacter*> Enemies;
        Registry->GetAllOfTeam(ETeam::Enemy, Enemies);

        for (ACombatCharacter* Character : Enemies)
        {
            if (AEnemy* Enemy = Cast<AEnemy>(Character))
            {
                Enemy->SetFrozen(bFrozen);
            }
        }
    }

    // 죽어 있는 동안 새 적이 스폰되거나 리쉬 재배치가 돌면 연출이 깨진다 — 타이머도 같이 멈춘다.
    if (bFrozen)
    {
        GetWorldTimerManager().PauseTimer(SpawnTimerHandle);
        GetWorldTimerManager().PauseTimer(LeashTimerHandle);
        GetWorldTimerManager().PauseTimer(RotTimerHandle);
    }
    else
    {
        GetWorldTimerManager().UnPauseTimer(SpawnTimerHandle);
        GetWorldTimerManager().UnPauseTimer(LeashTimerHandle);
        GetWorldTimerManager().UnPauseTimer(RotTimerHandle);
    }
}


void AZombieSlayerGameMode::OnBossKilled()
{
    BossKillCount++;
}

