// 맵에서 NPC 작업 보상과 상호작용할 수 있는 오브젝트입니다.
// 플레이어가 보상을 확인할 때 NPC의 작업 결과와 가방 지급 상태를 연결합니다.

#pragma once

#include "CoreMinimal.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "ICNPCWorkRewardActor.generated.h"

/** Legacy reward data kept for loading existing workstation blueprints. */
USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICNPCWorkReward
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reward") FName ItemID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reward", meta=(ClampMin="1")) int32 Count = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reward", meta=(ClampMin="0.0")) float Weight = 1.f;
};

/**
 * Base class of authored NPC workstations. Stock generation is driven separately
 * by DT_IC_NPCStorageProduction.
 */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICNPCWorkRewardActor : public AICLifeObjectActor
{
    GENERATED_BODY()
public:
    /** Serialized legacy setting. Workstation use only plays the presentation. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|NPC Reward", meta=(ClampMin="0.0", ClampMax="1.0")) float RewardChance = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|NPC Reward") TArray<FICNPCWorkReward> Rewards;

};
