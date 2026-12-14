// 생산 작업이나 작물처럼 지속적으로 보관할 생활 상태를 정의합니다.
// 맵에서 대상이 잠시 사라져도 시간과 작업 결과를 이어갈 수 있게 합니다.

#pragma once
#include "CoreMinimal.h"
#include "Data/Rows/Life/ICProductionTypes.h"
#include "Inventory/Types/ICInventoryTypes.h"
#include "ICLifeStateTypes.generated.h"

UENUM(BlueprintType)
enum class EICProductionJobStatus : uint8 { Running , Ready , Completed , Cancelled  };

USTRUCT(BlueprintType)
struct FICMaterialReservationState
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FGuid ItemInstanceID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName ItemID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 Count = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) EICProductionMaterialTiming Timing = EICProductionMaterialTiming::ConsumeOnSuccess;
};


USTRUCT(BlueprintType)
struct FICProductionJobState
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FGuid JobID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName OwnerCharacterID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName ProductionID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName RecipeID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName WorkAnchorID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) EICProductionJobStatus Status = EICProductionJobStatus::Running;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double StartedAtPlaySecond = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double CompletesAtPlaySecond = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<FICMaterialReservationState> Materials;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 ReservedGold = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double ReservedSP = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bCostsCommitted = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bResultsCommitted = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FGuid CompletionTransactionID;
    UPROPERTY(SaveGame) bool bAtlasJob = false;
    UPROPERTY(SaveGame) bool bMasteryAwarded = false;
    UPROPERTY(SaveGame) int32 ResultGrade = 0;
    UPROPERTY(SaveGame) double DurationPlaySeconds = 0;
    UPROPERTY(SaveGame) bool bEnhancementJob = false;
    UPROPERTY(SaveGame) FPlayerItemInstance EnhancementWeapon;
    UPROPERTY(SaveGame) bool bEnhancementSucceeded = false;
    UPROPERTY(SaveGame) int32 EnhancementXP = 0;
};

USTRUCT(BlueprintType)
struct FICCropState
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName CropID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName OwnerCharacterID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double PlantedAtGameMinute = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double HarvestableAtGameMinute = 0;
    /** Older saves recorded a timestamp after harvesting, which now marks the crop as spent. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double RegrowthAtGameMinute = 0;
    /** Prevents a harvested natural crop from spawning again. */
    UPROPERTY(SaveGame) bool bHarvested = false;

    bool IsHarvested() const { return bHarvested || RegrowthAtGameMinute > 0; }
};

/** Persistent state for an NPC-managed field. This is intentionally separate from player crops. */
USTRUCT(BlueprintType)
struct FICNPCFarmPlotState
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName CropID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 GrowthStage = 0;
    /** Incremented after a harvest so the same calendar day may tend the new crop. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 Cycle = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 LastTendedDay = INDEX_NONE;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 LastGrowthDay = INDEX_NONE;
};

USTRUCT(BlueprintType)
struct FICRanchAnimalState
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) FName DefinitionID;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) FGuid IncarnationID;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) float HP=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) bool bDefeated=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) double RespawnAtGameMinute=0;
};
