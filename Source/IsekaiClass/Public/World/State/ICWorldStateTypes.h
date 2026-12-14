// 캐릭터, 가방, 퀘스트, 시간과 지역 상태를 한 저장 구조로 묶습니다.
// 각 시스템의 데이터를 스냅샷으로 모아 저장과 복원에서 같은 형식을 사용합니다.

#pragma once

#include "CoreMinimal.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "World/State/Types/ICCharacterStateTypes.h"
#include "World/State/Types/ICInventoryStateTypes.h"
#include "World/State/Types/ICQuestStateTypes.h"
#include "World/State/Types/ICWorldProgressStateTypes.h"
#include "World/State/Types/ICClockStateTypes.h"
#include "World/State/Types/ICLifeStateTypes.h"
#include "World/State/Types/ICCodexStateTypes.h"
#include "Life/World/ICHouseBuildTypes.h"
#include "ICWorldStateTypes.generated.h"

USTRUCT(BlueprintType)
struct FICWorldState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, SaveGame) bool bPlayerCreated = false;
    UPROPERTY(SaveGame) FICHouseBuildState PlayerHouse;
    UPROPERTY(BlueprintReadOnly, SaveGame) FString PlayerName;
    UPROPERTY(BlueprintReadOnly, SaveGame) int32 Preset = 0;
    UPROPERTY(BlueprintReadOnly, SaveGame) int32 Job = 0;
    UPROPERTY(BlueprintReadOnly, SaveGame) FName FirstSkill;
    UPROPERTY(BlueprintReadOnly, SaveGame) FICCreationAnswers CreationAnswers;
    UPROPERTY(BlueprintReadOnly, SaveGame) int32 Gold=200;
    UPROPERTY(BlueprintReadOnly, SaveGame) FVector PlayerPosition = FVector(0, 0, 120);
    UPROPERTY(BlueprintReadOnly, SaveGame) FRotator PlayerRotation = FRotator::ZeroRotator;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, FICCharacterState> Characters;
    UPROPERTY(BlueprintReadOnly, SaveGame) FICInventoryState Inventory;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, FICQuestState> Quests;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FName> UnlockedWarps;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, double> MonsterKilledAt;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FName> DefeatedBosses;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, double> ResourceReadyAt;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, double> ResourceReadyAtGameMinute;
    UPROPERTY(SaveGame) TMap<FName, int32> FishingCatchesSinceClue;
    UPROPERTY(SaveGame) TMap<FName, int32> RanchLifetimeHarvests;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName,FICRanchAnimalState> RanchAnimals;
    UPROPERTY(BlueprintReadOnly,SaveGame) TMap<FName,double> FurnitureLootReadyAt;
    UPROPERTY(SaveGame) int64 NPCStorageSettledMinute = -1;
    UPROPERTY(BlueprintReadOnly, SaveGame) TArray<FICDropState> Drops;

    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FGuid, FICProductionJobState> ProductionJobs;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, FICCropState> Crops;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, FICNPCFarmPlotState> NPCFarmPlots;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, FICSpawnSlotState> SpawnSlots;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, FICResourcePointState> ResourcePoints;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, FICContainerOwnershipState> ContainerOwnership;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, FICStorageInstallationState> StorageInstallations;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FName> DiscoveredRegionIDs;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FName> DiscoveredAnchorIDs;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FName> CodexEntryIDs;
    UPROPERTY(BlueprintReadOnly, SaveGame) FICCodexState Codex;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FName> UnlockedRecipeIDs;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, int32> ProgressionStages;
    UPROPERTY(SaveGame) TMap<FName, FString> AchievementProgressJSON;
    UPROPERTY(SaveGame) TSet<FString> AchievementEventReceipts;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, bool> Flags;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FGuid> CompletedTransactionIDs;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FGuid> ProcessedEventIDs;
    UPROPERTY(BlueprintReadOnly, SaveGame) bool bEndingCleared = false;
    UPROPERTY(BlueprintReadOnly, SaveGame) FName EndingKind;
};

USTRUCT(BlueprintType)
struct FICSaveSafety
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bInCombat = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bInDialogue = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bInEvent = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bDead = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bEffectPending = false;
};


USTRUCT(BlueprintType)
struct FICSavePreview
{
    GENERATED_BODY()
    // Legacy region hint. Slot presentation resolves the actual region from saved coordinates.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FString Location;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<FName> PartyIds;
    UPROPERTY(BlueprintReadOnly, SaveGame) TArray<uint8> ThumbnailPNG;
};

USTRUCT(BlueprintType)
struct FICSaveSlotInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 Slot = 0;
    UPROPERTY(BlueprintReadOnly) bool bExists = false;
    UPROPERTY(BlueprintReadOnly) bool bValid = false;
    UPROPERTY(BlueprintReadOnly) bool bUsesBackup = false;
    UPROPERTY(BlueprintReadOnly) FString PlayerName;
    UPROPERTY(BlueprintReadOnly) FDateTime SavedAt;
    UPROPERTY(BlueprintReadOnly) int32 Preset = 0;
    UPROPERTY(BlueprintReadOnly) FICSavePreview Preview;
    UPROPERTY(BlueprintReadOnly) FName RegionID;
    UPROPERTY(BlueprintReadOnly) FICClockState Clock;
};
