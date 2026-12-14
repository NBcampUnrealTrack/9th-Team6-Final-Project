// 저장할 게임 상태의 기준이 되는 곳입니다.
// 가방이나 캐릭터 정보가 바뀌면 후보 상태를 검사해 확정하고 필요한 시스템에 변경을 알립니다.

#pragma once
#include "CoreMinimal.h"
#include "Debug/ICLog.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "World/State/ICWorldStateTypes.h"
#include "ICWorldStateSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICCharacterChanged, FName, CharacterId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FICStateChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FICCombatDamageReceived, AActor*, Victim, float, Amount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FICMonsterRewardReceived, int32, Gold, const TArray<FICItemAmount>&, Items, FName, MonsterID, int32, Essence);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICItemsReceived, const TArray<FICItemAmount>&, Items);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICGoldReceived, int32, Amount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICChestRecipesLearned, int32, Count);

UCLASS()
class ISEKAICLASS_API UICWorldStateSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintAssignable) FICCharacterChanged OnCharacterChanged;
    UPROPERTY(BlueprintAssignable) FICStateChanged OnInventoryChanged;
    UPROPERTY(BlueprintAssignable) FICStateChanged OnWorldRestored;
    UPROPERTY(BlueprintAssignable) FICStateChanged OnPlayerGoldChanged;
    UPROPERTY(BlueprintAssignable) FICStateChanged OnDropsChanged;
    UPROPERTY(BlueprintAssignable) FICCombatDamageReceived OnCombatDamageReceived;
    UPROPERTY(BlueprintAssignable) FICMonsterRewardReceived OnMonsterRewardReceived;
    UPROPERTY(BlueprintAssignable) FICItemsReceived OnItemsReceived;
    UPROPERTY(BlueprintAssignable) FICGoldReceived OnGoldReceived;
    UPROPERTY(BlueprintAssignable) FICChestRecipesLearned OnChestRecipesLearned;

    static FName PlayerId() { IC_TRACE_FUNCTION(); return TEXT("CHR_PLAYER"); }
    static bool IsCharacterIdValid(FName ID);
    UFUNCTION(BlueprintPure, Category="IC|State") FICCharacterState GetSnapshot(FName CharacterId) const;
    UFUNCTION(BlueprintPure, Category="IC|State") FICInventoryState GetInventorySnapshot() const { IC_TRACE_FUNCTION(); return State.Inventory; }
    UFUNCTION(BlueprintPure, Category="IC|State") FICWorldState ExportState() const { IC_TRACE_FUNCTION(); return State; }
    /** 읽기 전용 표시 계산이 현재 상태를 복제하지 않고 바로 조회할 때 씁니다. */
    const FICWorldState& GetStateView() const { return State; }
    const FICCharacterState* GetStoredCharacter(FName ID) const { IC_TRACE_FUNCTION(); return State.Characters.Find(ID); }
    const FICSpawnSlotState* GetStoredSpawnSlot(FName Key) const { return State.SpawnSlots.Find(Key); }
    void RecordNPCConversation(FName ID);
    UFUNCTION(BlueprintCallable, Category="IC|State") bool EnsureCharacter(FName ID, EICCharacterKind Kind);
    /** Build an unspawned NPC state for atomic rewards and streaming-safe initialization. */
    static bool BuildInitialNPCState(FName ID, class UICDefinitionSubsystem* Definitions, FICCharacterState& Out);
    UFUNCTION(BlueprintCallable, Category="IC|State") bool SetCharacterState(const FICCharacterState& Character);
    UFUNCTION(BlueprintCallable, Category="IC|State") bool SetAffinity(FName ID, int32 Value);
    UFUNCTION(BlueprintCallable, Category="IC|State") bool SetMainStat(FName ID, EICMainStat Stat, int32 Value);
    UFUNCTION(BlueprintCallable, Category="IC|State") bool SetVitals(FName ID, float HP, float MP, float SP);
    UFUNCTION(BlueprintCallable, Category="IC|State") bool SetCharacterMode(FName ID, EICCharacterMode Mode);
    UFUNCTION(BlueprintCallable, Category="IC|State") bool SetPartySlot(FName ID, int32 Slot);
    UFUNCTION(BlueprintCallable, Category="IC|State") bool CommitInventoryState(const FICInventoryState& Inventory);
    bool CommitCharacterAndInventory(const FICCharacterState& Character, const FICInventoryState& Inventory);
    bool CommitGameplayTransaction(const FICWorldState& Candidate, FGuid TransactionID);
    int64 GetNPCStorageSettledMinute() const { return State.NPCStorageSettledMinute; }
    bool HasCreatedPlayer() const { return State.bPlayerCreated; }
    bool CommitNPCStorageProduction(FICInventoryState&& Inventory, int64 SettledMinute, bool bInventoryChanged);
    UFUNCTION(BlueprintCallable, Category="IC|State") bool SetPlayerTransform(FVector Position, FRotator Rotation);
    UFUNCTION(BlueprintCallable, Category="IC|State") bool RegisterStateParticipant(FName ID, UObject* Participant);
    UFUNCTION(BlueprintCallable, Category="IC|State") void UnregisterStateParticipant(FName ID, UObject* Participant);
    bool SetPlayerGold(int32 Value);
    bool FlushParticipants();
    bool CanRestoreState(const FICWorldState& Candidate) const;
    bool RestoreState(const FICWorldState& Candidate);
    bool IsRestoringState() const{return bRestoringState;}
    UFUNCTION(BlueprintPure, Category="IC|State") static bool ValidateStateWithReason(const FICWorldState& Candidate, FString& FailureReason);
    static bool ValidateState(const FICWorldState& Candidate);
    static bool ValidateAdditionalState(const FICWorldState& Candidate, FString& FailureReason);
    static bool ValidateStateClock(const FICWorldState& Candidate, const FICClockState& Clock);
    UFUNCTION(BlueprintPure, Category="IC|State") double GetProductionRemainingSeconds(FGuid JobID, double PlaySecond) const;
    static bool ValidateInventoryShape(const FICInventoryState& Inventory, TSet<FGuid>* ExistingIDs = nullptr);
    // 일괄 수집 중에만 이전 월드 사본으로 되돌릴 수 있습니다.
    bool StoreSpawnSnapshot(FName Key, const FICSpawnSlotState& Snapshot);
    bool ApplyWorldProgress(const FICWorldState& Candidate);
    const FICHouseBuildState& GetPlayerHouse() const { return State.PlayerHouse; }
    const TMap<FName, FICQuestState>& GetQuestStates() const { return State.Quests; }
    const FICCodexState& GetCodexState() const { return State.Codex; }
    bool HasOpenedTreasure(FName ID) const { return State.Codex.OpenedTreasureIDs.Contains(ID); }
    const double* GetResourceReadyAtGameMinute(FName Point) const { return State.ResourceReadyAtGameMinute.Find(Point); }
    double GetResourceReadyAtPlaySecond(FName Point) const { return State.ResourceReadyAt.FindRef(Point); }
    const FICCropState* GetCropRecord(FName Point) const { return State.Crops.Find(Point); }
    const FICNPCFarmPlotState* GetNPCFarmPlotRecord(FName PlotID) const { return State.NPCFarmPlots.Find(PlotID); }
    bool HasCropAt(FName Point) const { return GetCropAt(Point) != nullptr; }
    const FICCropState* GetCropAt(FName Point) const
    {
        const FICCropState* Crop = GetCropRecord(Point);
        return Crop && !Crop->IsHarvested() ? Crop : nullptr;
    }
    bool SetPlayerHouse(const FICHouseBuildState& House);
private:
    bool bCollectingSnapshots=false;
    bool bRestoringState=false;
    static void RecordAcquiredItems(FICWorldState& World);
    bool AdvanceOfflineCharacter(FName ID);
    UPROPERTY() FICWorldState State;
    TMap<FName, TWeakObjectPtr<UObject>> Participants;
};
