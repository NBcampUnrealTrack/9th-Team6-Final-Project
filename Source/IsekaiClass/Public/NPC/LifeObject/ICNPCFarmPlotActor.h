// NPC가 일정에 따라 관리하는 밭의 모습과 상호작용을 처리합니다.
// NPC의 밭일 연출과 저장된 작물 외형을 실제 맵에 표시합니다.

#pragma once

#include "CoreMinimal.h"
#include "NPC/LifeObject/ICNPCWorkRewardActor.h"
#include "Data/Rows/Life/ICCropRow.h"
#include "ICNPCFarmPlotActor.generated.h"

class UStaticMeshComponent;

/**
 * NPC가 일정에 맞춰 찾아가 밭일 애니메이션을 재생하는 장소입니다.
 * 이전 저장의 작물 단계는 기존 밭의 외형을 표시할 때 사용합니다.
 */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICNPCFarmPlotActor : public AICNPCWorkRewardActor
{
    GENERATED_BODY()
public:
    AICNPCFarmPlotActor();
    virtual void BeginPlay() override;

    /** Stable per-field ID. Falls back to the level actor name. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="IC|NPC Farm") FName PlotID;
    /** 기존 밭 블루프린트에 기록된 작물 목록입니다. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|NPC Farm") TArray<FName> PlantableCropIDs;
    /** Serialized legacy setting. Storage production is configured in its own data table. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|NPC Farm", meta=(ClampMin="0.0", ClampMax="1.0")) float HarvestRewardChance = 0.6f;
    /** Serialized legacy rewards. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|NPC Farm|Fallback") TArray<TSoftObjectPtr<UStaticMesh>> FallbackStageMeshes;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|NPC Farm|Fallback") TArray<FICNPCWorkReward> FallbackHarvestRewards;
    /** Stage mesh only; keeps the inherited interaction/collision mesh intact. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|NPC Farm") TObjectPtr<UStaticMeshComponent> CropVisual;

    UFUNCTION(BlueprintPure, Category="IC|NPC Farm") int32 GetNPCGrowthStage() const;
    UFUNCTION(BlueprintPure, Category="IC|NPC Farm") bool IsMature() const;
    UFUNCTION(BlueprintCallable, Category="IC|NPC Farm") void RefreshFarmPresentation();

private:
    FName GetPlotKey() const;
    FName GetActiveCropID() const;
    int32 GetStageCount() const;
};
