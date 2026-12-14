// 필요한 재료와 작업대, 제작 결과 및 배울 조건을 지정합니다.
// 제작 화면과 실제 제작 처리에서 같은 레시피의 재료·결과를 사용합니다.

#pragma once
#include "Life/Crafting/ICCraftingComponent.h"
#include "Data/Rows/Life/ICProductionTypes.h"
#include "World/State/Types/ICCharacterStateTypes.h"
#include "ICRecipeRow.generated.h"

/** Item kinds may be mixed to meet one total, e.g. any ten fish. */
USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICRecipeIngredientGroup
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FText DisplayName;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FName> ItemIDs;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="1")) int32 Count=1;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICGemFusionOutput
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ItemID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0")) float Weight = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0",ClampMax="2")) int32 GradeIndex = 0;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICRecipeRow : public FPlayerRecipeDefinition
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ProductionID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName MasteryTrack;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bCollectAtStation = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bExperimental = false;
    /** Authored recipes require a chest/quest reward even when ingredients are entered manually. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bRequiresRecipeDiscovery = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="1",ClampMax="3")) int32 StationTier = 1;
    /** Zero preserves the mastery-track default; positive values award XP for this recipe. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) int32 CompletionMasteryXP = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICGemFusionOutput> GemOutputs;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName RequiredDiscoveredItem;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICItemAmount> Ingredients;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICRecipeIngredientGroup> IngredientGroups;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICProductionToolRequirement> Tools;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) double WorkDurationPlaySeconds = 5;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EICProductionResultKind ResultKind = EICProductionResultKind::BagItems;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICItemAmount> Results;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICConditionGroup> UnlockConditions;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName HomeID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> InstallationAnchorIDs;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftClassPtr<AActor> InstalledActorClass;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) int32 StorageCapacityAdded = 40;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EICMainStat RequiredMainStat=EICMainStat::CON;
    UPROPERTY(EditAnywhere, BlueprintReadWrite,meta=(ClampMin="0")) int32 RequiredMainStatValue=0;
    /** Number of additional chests already installed; -1 does not gate this recipe. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 RequiredExtraStorage=INDEX_NONE;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName InstalledContainerID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAtlasProduction = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bRollResultGrade = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bMaterialQualityAffectsResult = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 RequiredMasteryLevel = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName StationType;
    /** Atlas progression region used to order and filter recipe cards. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName DisplayRegionID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName HousingVariant;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 HousingCount = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName CreatedStationType;
};
