// 월드에 직접 배치한 몬스터 출현 지점을 나타냅니다.
// 스폰될 몬스터와 위치, 범위 등 개별 배치 설정을 생성 시스템에 전달합니다.

#include "World/Spawn/ICPlacedMonsterSpawnPoint.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

AICPlacedMonsterSpawnPoint::AICPlacedMonsterSpawnPoint()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("SpawnOrigin"));
    PrimaryActorTick.bCanEverTick=false;
    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
}

void AICPlacedMonsterSpawnPoint::EndPlay(const EEndPlayReason::Type Reason)
{
    if(auto* Spawns=GetWorld()->GetSubsystem<UICSpawnSubsystem>())Spawns->UnregisterPlacedMonster(this);
    Super::EndPlay(Reason);
}
