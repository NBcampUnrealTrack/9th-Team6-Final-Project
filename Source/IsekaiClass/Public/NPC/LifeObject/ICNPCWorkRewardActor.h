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
