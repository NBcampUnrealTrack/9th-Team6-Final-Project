// 가방, 장비, 단축 슬롯과 아이템 입출고를 관리합니다.
// 새 가방 상태가 유효한지 먼저 확인하고 성공한 상태만 저장 시스템에 전달합니다.

#pragma once
#include "CoreMinimal.h"
#include "Inventory/Enhancement/ICEnhancementTypes.h"
#include "Debug/ICLog.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Inventory/Types/ICPlayerItemTypes.h"
#include "Inventory/Types/ICInventoryTypes.h"
#include "Data/Rows/Items/ICItemRows.h"
#include "World/State/ICWorldStateTypes.h"
#include "ICInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPlayerInventoryChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPlayerInventoryMessage, const FText&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FPlayerLootResult, FName, ItemID, int32, Accepted, int32, Remainder);

UCLASS(ClassGroup=(Player), meta=(BlueprintSpawnableComponent))
class ISEKAICLASS_API UICInventoryComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UICInventoryComponent();
    class UICDefinitionSubsystem* GetDefinitions() const;
    void BindDefinitions(class UICDefinitionSubsystem* Service) { DefinitionService=Service; }
    void BeginStaging(class UICDefinitionSubsystem* Service,int32 Class);
    void BindWorldState(class UICWorldStateSubsystem* InWorldState);
    UFUNCTION(BlueprintPure) FICInventoryState GetSnapshot() const;
    bool ApplySnapshot(const FICInventoryState& Snapshot) { IC_TRACE_FUNCTION(); return Commit(Snapshot); }
    bool ValidateSnapshot(const FICInventoryState& Snapshot) const;
    bool BuildConsumption(FName ID, int32 Count, FICInventoryState& OutSnapshot) const;
    bool BuildQuestItemConsumption(FName ID, int32 Count, FICInventoryState& OutSnapshot) const;
    UPROPERTY(BlueprintAssignable) FPlayerInventoryChanged OnChanged;
    UPROPERTY(BlueprintAssignable) FPlayerInventoryMessage OnMessage;
    UPROPERTY(BlueprintAssignable) FPlayerLootResult OnLootResult;
    UPROPERTY(BlueprintReadOnly) int32 CurrentClass = 0;
    const struct FICItemRow* Find(FName ID) const;
    UFUNCTION(BlueprintPure,Category="IC|Items") bool GetItemDefinition(FName ID,FPlayerItemDefinition& Definition) const;
    UFUNCTION(BlueprintCallable) void ResetInventory();
    UFUNCTION(BlueprintCallable) int32 TryAddItem(FName ID, int32 Count);
    int32 TryAddItemInstance(const FPlayerItemInstance& Item);
    UFUNCTION(BlueprintCallable) bool AddItem(FName ID, int32 Count, bool bAllowPartial = true);
    bool AddGradedMaterial(FName ID, int32 Count, EPlayerItemGrade Grade);
    UFUNCTION(BlueprintPure) int32 CountItem(FName ID) const;
    UFUNCTION(BlueprintCallable) bool Consume(FName ID, int32 Count);
    UFUNCTION(BlueprintCallable) bool MoveSlot(int32 From, int32 To);
    UFUNCTION(BlueprintCallable) bool SplitStack(int32 From, int32 Amount);
    UFUNCTION(BlueprintCallable) bool ToggleLock(int32 Index);
    UFUNCTION(BlueprintCallable) bool Discard(int32 Index);
    UFUNCTION(BlueprintCallable) bool Equip(int32 Index);
    UFUNCTION(BlueprintCallable) bool EquipForCharacter(FName CharacterID, int32 BagIndex);
    UFUNCTION(BlueprintPure,Category="IC|Equipment") bool MeetsEquipmentRequirements(FName CharacterID,FName ItemID,FText& Reason) const;
    UFUNCTION(BlueprintCallable) bool UnequipForCharacter(FName CharacterID, EPlayerEquipSlot Slot);
    /** Permanently removes the selected stack. Quest and locked items are protected. */
    UFUNCTION(BlueprintCallable) bool TrashItem(int32 BagIndex);
    bool TrashOneItem(int32 BagIndex);
    UFUNCTION(BlueprintCallable, Category="IC|Weapons") bool CycleWeapon();
    UFUNCTION(BlueprintPure, Category="IC|Weapons") EICWeaponFamily GetEquippedWeaponFamily() const;
    UFUNCTION(BlueprintPure, Category="IC|Weapons") EICWeaponFamily GetSelectedWeaponFamily() const;
    UFUNCTION(BlueprintPure, Category="IC|Weapons") bool IsWeaponSheathed() const;
    /** Sword, bow, magic staff, healing wand. Includes the currently held weapon. */
    UFUNCTION(BlueprintPure, Category="IC|Weapons") TArray<FPlayerItemInstance> GetWeaponLoadout() const;
    UFUNCTION(BlueprintCallable, Category="IC|Weapons") bool UnequipWeapon(EICWeaponFamily Family);
    bool BuildNextWeaponState(FICInventoryState& Next) const;
    /** Atomically selects and reveals a loadout weapon at the draw notify. */
    bool DrawWeaponForTransition(FGuid InstanceID);
    bool SetWeaponSheathed(bool bSheathed);
    UFUNCTION(BlueprintCallable) bool Unequip(EPlayerEquipSlot Slot);
    UFUNCTION(BlueprintCallable) bool EnhanceEquipment(int32 BagIndex,UPARAM(ref) int32& Gold);
    UFUNCTION(BlueprintPure,Category="Enhancement") TArray<FICEnhancementTarget> GetEnhancementTargets() const;
    UFUNCTION(BlueprintPure,Category="Enhancement") bool GetEnhancementOffer(FGuid InstanceID,FName OreID,double& Probability,int32& GoldCost,int32& OreCount,FText& Reason) const;
    /** Return value means the attempt committed; success is separate so failed rolls still consume the displayed costs. */
    UFUNCTION(BlueprintCallable,Category="Enhancement") bool TryEnhanceWeapon(FGuid InstanceID,FName OreID,bool& bSucceeded,FText& Message);
    bool GetFixedEquipmentModifiers(FName ItemID, int32 Upgrade, TArray<FICStatModifier>& Out) const;
    bool GetItemEquipmentModifiers(const FPlayerItemInstance& Item, TArray<FICStatModifier>& Out) const;
    UFUNCTION(BlueprintPure) FPlayerEquipmentStats GetEquipmentStats() const;
    UFUNCTION(BlueprintCallable) void SortBag();
    UFUNCTION(BlueprintCallable) bool BindQuickSlot(int32 QuickIndex, int32 BagIndex);
    UFUNCTION(BlueprintCallable) bool ClearQuickSlot(int32 QuickIndex);
    bool ClearQuickSlotsForItem(FName ItemID);
    UFUNCTION(BlueprintCallable) bool ExpandUsingTicket();
    UFUNCTION(BlueprintCallable) void EnsureStorage(FName ContainerID);
    /** Adds an item to a specific 40-slot storage in a caller-owned snapshot. No commit is made. */
    bool AddItemToStorage(FICInventoryState& Snapshot, FName ContainerID, FName ItemID, int32 Count) const;
    /** Compatibility entry point. A single chest always has forty slots. */
    UFUNCTION(BlueprintCallable, Category="IC|Home") bool SetHomeStorageStage(int32 Stage);
    UFUNCTION(BlueprintCallable) bool Transfer(FName ContainerID, int32 Index, bool bToStorage);
    UFUNCTION(BlueprintPure) int32 GetTransferableCount(FName ContainerID,int32 Index,bool bToStorage) const;
    UFUNCTION(BlueprintCallable) bool TransferAmount(FName ContainerID,int32 Index,int32 Count,bool bToStorage,FText& Reason);
    bool CollectStorageContents(FName ContainerID, TArray<FICItemAmount>& Received, FText& Reason);
    UFUNCTION(BlueprintCallable) bool ExchangeItems(const TMap<FName, int32>& Costs, FName ResultID, int32 ResultCount);
    UFUNCTION(BlueprintPure) bool ValidateDefinitions() const;
    bool ValidateState() const;
private:
    UPROPERTY() TObjectPtr<class UICWorldStateSubsystem> WorldState;
    UPROPERTY() TObjectPtr<class UICDefinitionSubsystem> DefinitionService;
    FICInventoryState StagingState;
    bool bStaging=false;
    bool Commit(const FICInventoryState& Snapshot);
    bool TrashAmount(int32 Index, int32 Amount);
    UFUNCTION() void WorldInventoryChanged();
    int32 Insert(FPlayerContainer& Container, FName ID, int32 Count, const FPlayerItemInstance* Original = nullptr) const;
    bool Remove(FPlayerContainer& Container, FName ID, int32 Count) const;
    bool RollRandomOptions(FPlayerItemInstance& Item,const FICItemRow& Definition) const;
    EICWeaponFamily GetItemWeaponFamily(const FPlayerItemInstance& Item) const;
    bool SelectLoadoutWeapon(FICInventoryState& Snapshot, int32 Slot) const;
    bool Fail(const TCHAR* Text);
    friend class UICProductionSubsystem;
    friend class FICRewardService;
    friend class AICDroppedItem;
    bool CommitLoot(const FICInventoryState& Inventory,FName ItemID,int32 Overflow);
};
