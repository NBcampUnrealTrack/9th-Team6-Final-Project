// 주민의 생산 활동과 보관함에 물품이 생기는 기록을 관리합니다.
// 시간과 생산 규칙에 따라 NPC 저장 상태에 반영합니다.

#include "NPC/World/ICNPCStorageProductionSubsystem.h"

#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"

namespace
{
    constexpr int64 MinutesPerDay = 1440;

    int64 LastDueDay(int64 Minute, int32 TimeOfDay)
    {
        const int64 Day = Minute / MinutesPerDay;
        return Minute % MinutesPerDay < TimeOfDay ? Day - 1 : Day;
    }
}

void UICNPCStorageProductionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Collection.InitializeDependency<UICWorldStateSubsystem>();
    auto* Clock = Collection.InitializeDependency<UICTimeSubsystem>();
    Clock->OnGameMinutesAdvanced.AddUniqueDynamic(this, &ThisClass::HandleMinutesAdvanced);
    Clock->OnTimeJumped.AddUniqueDynamic(this, &ThisClass::HandleTimeJump);
}

void UICNPCStorageProductionSubsystem::Deinitialize()
{
    if (auto* Clock = GetGameInstance()->GetSubsystem<UICTimeSubsystem>())
    {
        Clock->OnGameMinutesAdvanced.RemoveDynamic(this, &ThisClass::HandleMinutesAdvanced);
        Clock->OnTimeJumped.RemoveDynamic(this, &ThisClass::HandleTimeJump);
    }
    Super::Deinitialize();
}

void UICNPCStorageProductionSubsystem::SettleCurrentMinute()
{
    const double Now = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    Settle(Now, Now);
}

void UICNPCStorageProductionSubsystem::HandleMinutesAdvanced(int32 Minutes)
{
    const double Now = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    Settle(Now, FMath::Max(0.0, Now - Minutes));
}

void UICNPCStorageProductionSubsystem::HandleTimeJump(double FromGameMinute, double ToGameMinute)
{
    Settle(ToGameMinute, FromGameMinute);
}

void UICNPCStorageProductionSubsystem::Settle(double GameMinute, double InitialGameMinute)
{
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State->HasCreatedPlayer() || State->IsRestoringState() ||
        !FMath::IsFinite(GameMinute) || GameMinute >= static_cast<double>(MAX_int64)) return;
    const int64 Now = FMath::FloorToInt64(GameMinute);
    const int64 SavedMinute = State->GetNPCStorageSettledMinute();
    if (Now <= SavedMinute) return;

    if (!bTriedLoadingTable)
    {
        bTriedLoadingTable = true;
        ProductionTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/NPC/DT_IC_NPCStorageProduction.DT_IC_NPCStorageProduction"));
    }
    if (!ProductionTable || ProductionTable->GetRowStruct() != FICNPCStorageProductionRow::StaticStruct()) return;

    // Existing saves start with their current day. A time skip can still catch up
    // from the day it started, without an iteration for every missed day.
    const int64 Previous = SavedMinute >= 0 ? SavedMinute : FMath::FloorToInt64(InitialGameMinute / MinutesPerDay) * MinutesPerDay - 1;
    TOptional<FICInventoryState> Snapshot;
    UICInventoryComponent* Stager = nullptr;
    bool bChanged = false;
    for (const auto& Entry : ProductionTable->GetRowMap())
    {
        const auto& Row = *reinterpret_cast<const FICNPCStorageProductionRow*>(Entry.Value);
        if (Row.ContainerID.IsNone() || Row.ItemID.IsNone() || Row.GameMinuteOfDay < 0 || Row.GameMinuteOfDay >= MinutesPerDay ||
            Row.Count <= 0 || Row.MaxStoredCount <= 0 || Row.MaxStoredCount > 3960) continue;
        int64 EligiblePrevious = Previous;
        if (!Row.UnlockQuestID.IsNone())
        {
            const auto* Unlock = State->GetQuestStates().Find(Row.UnlockQuestID);
            if (!Unlock || !Unlock->bCompleted) continue;
            // No retroactive production for all the days before the reunion.
            EligiblePrevious = FMath::Max(EligiblePrevious, FMath::FloorToInt64(Unlock->CompletedAtGameMinute));
        }
        const int64 Due = LastDueDay(Now, Row.GameMinuteOfDay) - LastDueDay(EligiblePrevious, Row.GameMinuteOfDay);
        if (Due <= 0) continue;
        if (!Snapshot.IsSet())
        {
            Snapshot.Emplace(State->GetInventorySnapshot());
            Stager = NewObject<UICInventoryComponent>(this);
            Stager->BeginStaging(GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>(), 0);
        }

        const FPlayerContainer* Storage = Snapshot->Storage.Find(Row.ContainerID);
        int32 InStock = 0;
        if (Storage)
            for (const auto& Slot : Storage->Slots)
                if (Slot.ItemID == Row.ItemID) InStock += Slot.Count;
        const int32 Count = static_cast<int32>(FMath::Min<int64>(FMath::Min<int64>(Due, 3960) * Row.Count, Row.MaxStoredCount - InStock));
        if (Count <= 0) continue;

        // The shared insertion API can partially fill a container on failure.
        // Stage just this box and publish it only if the delivery fits.
        FICInventoryState Delivery;
        if (Storage) Delivery.Storage.Add(Row.ContainerID, *Storage);
        if (!Stager->AddItemToStorage(Delivery, Row.ContainerID, Row.ItemID, Count)) continue;
        Snapshot->Storage.Add(Row.ContainerID, MoveTemp(Delivery.Storage.FindChecked(Row.ContainerID)));
        bChanged = true;
    }

    State->CommitNPCStorageProduction(bChanged ? MoveTemp(Snapshot.GetValue()) : FICInventoryState(), Now, bChanged);
}
