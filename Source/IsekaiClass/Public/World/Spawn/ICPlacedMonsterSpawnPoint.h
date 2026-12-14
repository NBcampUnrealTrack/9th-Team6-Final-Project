// 월드에 직접 배치한 몬스터 출현 지점을 나타냅니다.
// 스폰될 몬스터와 위치, 범위 등 개별 배치 설정을 생성 시스템에 전달합니다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/Rows/World/ICSpawnerRow.h"
#include "ICPlacedMonsterSpawnPoint.generated.h"

class AICEnemyBase;

/** Runtime lifetime follows the placed monster's level, including after death. */
UCLASS(Transient,NotBlueprintable)
class ISEKAICLASS_API AICPlacedMonsterSpawnPoint : public AActor
{
    GENERATED_BODY()
public:
    AICPlacedMonsterSpawnPoint();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    FGuid PlacementGuid;
    UPROPERTY() FName SpawnerID;
    UPROPERTY() FICSpawnSlotDefinition Slot;
    UPROPERTY() TSubclassOf<AICEnemyBase> MonsterClass;
};
