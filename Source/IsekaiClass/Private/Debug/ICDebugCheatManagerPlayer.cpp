// 플레이어 능력치와 진행 상태를 확인하거나 조절하는 개발용 치트입니다.
// 입력값과 대상 플레이어를 확인하고 개발 검증에 필요한 상태를 구성합니다.

#include "Debug/ICDebugCheatManager.h"

#if !UE_BUILD_SHIPPING
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Life/ICFishingPointRow.h"
#include "Data/Rows/Rewards/ICRewardRows.h"
#include "Debug/ICLog.h"
#include "Engine/GameInstance.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Misc/DefaultValueHelper.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Time/ICTimeSubsystem.h"
#include "Debug/ICDebugCheatText.h"
#include "World/ICAtlasCatalog.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/Warp/ICPartyWarpComponent.h"

namespace
{
const FICAtlasRegionRow* FindCheatRegion(const FString& Input)
{
    FString Number = Input;
    Number.RemoveFromStart(TEXT("R"), ESearchCase::IgnoreCase);
    if (Number.IsEmpty() || Number.Len() > 2) return nullptr;
    for (TCHAR Digit : Number)
        if (Digit < TEXT('0') || Digit > TEXT('9')) return nullptr;
    const int32 Index = FCString::Atoi(*Number);
    if (Index < 1 || Index > 17) return nullptr;
    return ICAtlas::Region(FName(*FString::Printf(TEXT("R%02d"), Index)));
}

bool HasRegionToken(FName ID, FName Region)
{
    const FString Token = TEXT("_") + Region.ToString() + TEXT("_");
    return (TEXT("_") + ID.ToString() + TEXT("_")).Contains(Token, ESearchCase::CaseSensitive);
}

const TMap<FName, EICMainStat> MainStats = {
    {TEXT("STR"), EICMainStat::STR}, {TEXT("DEX"), EICMainStat::DEX},
    {TEXT("INT"), EICMainStat::INT}, {TEXT("CON"), EICMainStat::CON}, {TEXT("LUK"), EICMainStat::LUK}
};

struct FCheatVital
{
    float FICCharacterState::* Current;
    float FICCharacterState::* Maximum;
};

const TMap<FName, FCheatVital> Vitals = {
    {TEXT("HP"), {&FICCharacterState::HP, &FICCharacterState::MaxHP}},
    {TEXT("MP"), {&FICCharacterState::MP, &FICCharacterState::MaxMP}},
    {TEXT("SP"), {&FICCharacterState::SP, &FICCharacterState::MaxSP}}
};
}
#endif

void UICDebugCheatManager::ICWarp(const FString& Region)
{
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    const auto* Destination = FindCheatRegion(Region);
    if (!Destination)
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatRegionInvalid")));
        return;
    }
    auto* Player = Cast<AICPlayerCharacter>(PC->GetPawn());
    const auto* State = PC->GetWorldState();
    if (!Player || !Player->PartyWarp || !State || !State->GetStoredCharacter(UICWorldStateSubsystem::PlayerId()))
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatPlayerRequired")));
        return;
    }
    FString Reason;
    if (!Player->PartyWarp->DebugWarpParty(Destination->WarpID, Reason))
    {
        UE_LOG(LogICWorldState, Log, TEXT("[Cheat.WarpRejected] Region=%s Reason=%s"), *Destination->RegionID.ToString(), *Reason);
        PC->ShowLocalized(ICCheatText::Format(TEXT("CheatWarpFailed"), Destination->GetDisplayName()));
        return;
    }
    PC->ShowLocalized(ICCheatText::Format(TEXT("CheatWarpDone"), Destination->GetDisplayName()));
#endif
}

void UICDebugCheatManager::ICMaxAffinity(const FString& Region)
{
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    const auto* Target = FindCheatRegion(Region);
    if (!Target)
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatRegionInvalid")));
        return;
    }
    auto* State = PC->GetWorldState();
    if (!State || !State->GetStoredCharacter(UICWorldStateSubsystem::PlayerId()))
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatPlayerRequired")));
        return;
    }
    auto* GI = PC->GetGameInstance();
    auto* Definitions = GI ? GI->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    TArray<FName> IDs;
    const FText Failure = ICCheatText::Get(TEXT("CheatAffinityFailed"));
    if (!Definitions || !Definitions->GetDefinitionIDs(EICDefinitionType::NPC, IDs).bSuccess || !State->FlushParticipants())
    {
        PC->ShowLocalized(Failure);
        return;
    }

    constexpr int32 MaxAffinity = 500;
    int32 Count = 0;
    bool bChanged = false;
    FICWorldState Next = State->ExportState();
    for (FName ID : IDs)
    {
        FICDefinitionResult Lookup;
        const auto* NPC = Definitions->Find<FICNPCRow>(ID, Lookup);
        if (!NPC || NPC->RegionID != Target->RegionID || NPC->Type == EICNPCType::Background) continue;
        ++Count;
        if (auto* Existing = Next.Characters.Find(ID))
        {
            bChanged |= Existing->Affinity != MaxAffinity;
            Existing->Affinity = MaxAffinity;
            continue;
        }
        FICCharacterState NewCharacter;
        if (!UICWorldStateSubsystem::BuildInitialNPCState(ID, Definitions, NewCharacter))
        {
            UE_LOG(LogICWorldState, Log, TEXT("[Cheat.AffinityRejected] Cannot initialize NPC=%s"), *ID.ToString());
            PC->ShowLocalized(Failure);
            return;
        }
        NewCharacter.Affinity = MaxAffinity;
        Next.Characters.Add(ID, MoveTemp(NewCharacter));
        bChanged = true;
    }

    const FText RegionName = Target->GetDisplayName();
    if (Count == 0)
        PC->ShowLocalized(ICCheatText::Format(TEXT("CheatAffinityEmpty"), RegionName));
    else if (!bChanged || State->CommitGameplayTransaction(Next, FGuid::NewGuid()))
        PC->ShowLocalized(ICCheatText::Format(TEXT("CheatAffinityDone"), RegionName, Count, MaxAffinity));
    else
        PC->ShowLocalized(Failure);
#endif
}

void UICDebugCheatManager::ICGiveRegionRecipes(const FString& Region)
{
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    const auto* Target = FindCheatRegion(Region);
    if (!Target)
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatRegionInvalid")));
        return;
    }
    auto* State = PC->GetWorldState();
    if (!State || !State->GetStoredCharacter(UICWorldStateSubsystem::PlayerId()))
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatPlayerRequired")));
        return;
    }
    auto* GI = PC->GetGameInstance();
    auto* Definitions = GI ? GI->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    TArray<FName> RecipeIDs, FishingPointIDs;
    const FText Failure = ICCheatText::Get(TEXT("CheatRegionGrantFailed"));
    if (!Definitions || !Definitions->GetDefinitionIDs(EICDefinitionType::Recipe, RecipeIDs).bSuccess ||
        !Definitions->GetDefinitionIDs(EICDefinitionType::FishingPoint, FishingPointIDs).bSuccess)
    {
        PC->ShowLocalized(Failure);
        return;
    }

    TSet<FName> RegionalUnlocks;
    for (FName ID : ICAtlas::ChestIDs(Target->RegionID))
    {
        const auto* Chest = ICAtlas::Chest(ID);
        if (!Chest || Chest->Type != EICTreasureType::B) continue;
        if (const auto* Reward = ICAtlas::ChestReward(Chest->RewardID))
            RegionalUnlocks.Append(Reward->UnlockRecipeIDs);
    }
    FICDefinitionResult Lookup;
    for (FName ID : FishingPointIDs)
    {
        const auto* Point = Definitions->Find<FICFishingPointRow>(ID, Lookup);
        if (!Point || Point->RegionID != Target->RegionID || Point->RecipeClueItemID.IsNone()) continue;
        if (const auto* Clue = Definitions->Find<FICItemRow>(Point->RecipeClueItemID, Lookup); Clue && !Clue->RecipeUnlockID.IsNone())
            RegionalUnlocks.Add(Clue->RecipeUnlockID);
    }
    auto Next = State->ExportState();
    const int32 Before = Next.UnlockedRecipeIDs.Num();
    for (FName ID : RecipeIDs)
    {
        const auto* Recipe = Definitions->Find<FICRecipeRow>(ID, Lookup);
        if (Recipe && !Recipe->bUnlockedByDefault &&
            (RegionalUnlocks.Contains(ID) || Recipe->DisplayRegionID == Target->RegionID ||
                (Recipe->DisplayRegionID.IsNone() && HasRegionToken(ID, Target->RegionID))))
            Next.UnlockedRecipeIDs.Add(ID);
    }
    const int32 Added = Next.UnlockedRecipeIDs.Num() - Before;
    PC->ShowLocalized((Added == 0 || State->ApplyWorldProgress(Next))
        ? ICCheatText::Format(TEXT("CheatRegionRecipes"), Target->GetDisplayName(), Added) : Failure);
#endif
}

void UICDebugCheatManager::ICGiveRegionItems(const FString& Region)
{
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    const auto* Target = FindCheatRegion(Region);
    if (!Target)
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatRegionInvalid")));
        return;
    }
    auto* State = PC->GetWorldState();
    auto* Inventory = PC->GetInventory();
    const APawn* Player = PC->GetPawn();
    const auto* Time = PC->GetTime();
    if (!Inventory || !Player || !Time || !State || !State->GetStoredCharacter(UICWorldStateSubsystem::PlayerId()))
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatPlayerRequired")));
        return;
    }
    auto* Definitions = Inventory->GetDefinitions();
    TArray<FName> ItemIDs;
    const FText Failure = ICCheatText::Get(TEXT("CheatRegionGrantFailed"));
    if (!Definitions || !Definitions->GetDefinitionIDs(EICDefinitionType::Item, ItemIDs).bSuccess || !State->FlushParticipants())
    {
        PC->ShowLocalized(Failure);
        return;
    }

    auto Next = State->ExportState();
    auto* Bag = NewObject<UICInventoryComponent>(this);
    Bag->BeginStaging(Definitions, Inventory->CurrentClass);
    if (!Bag->ApplySnapshot(Inventory->GetSnapshot()))
    {
        PC->ShowLocalized(Failure);
        return;
    }
    auto* Builder = NewObject<UICInventoryComponent>(this);
    FICDropState Overflow;
    Overflow.ID = FGuid::NewGuid();
    Overflow.Position = Player->GetActorLocation();
    Overflow.CreatedPlaySecond = Time->GetClock().PlaySecond;
    Overflow.bStorageRecovery = true;
    constexpr int32 Quantity = 30;
    int32 Types = 0;
    for (FName ID : ItemIDs)
    {
        if (!HasRegionToken(ID, Target->RegionID)) continue;
        Builder->BeginStaging(Definitions, Inventory->CurrentClass);
        if (!Builder->AddItem(ID, Quantity, false))
        {
            UE_LOG(LogICInventory, Log, TEXT("[Cheat.RegionItemsRejected] Item=%s"), *ID.ToString());
            PC->ShowLocalized(Failure);
            return;
        }
        const auto Created = Builder->GetSnapshot();
        auto Items = Created.Bag.Slots;
        Items.Append(Created.QuestItems);
        for (auto& Item : Items)
        {
            if (Item.IsEmpty()) continue;
            const int32 Remaining = Bag->TryAddItemInstance(Item);
            if (Remaining <= 0) continue;
            if (!Created.QuestItems.IsEmpty())
            {
                PC->ShowLocalized(Failure);
                return;
            }
            if (Remaining < Item.Count) Item.InstanceID = FGuid::NewGuid();
            Item.Count = Remaining;
            Overflow.Contents.Add(MoveTemp(Item));
        }
        ++Types;
    }

    const bool bHasOverflow = !Overflow.Contents.IsEmpty();
    if (bHasOverflow) Next.Drops.Add(MoveTemp(Overflow));
    Next.Inventory = Bag->GetSnapshot();
    if (Types > 0 && !State->CommitGameplayTransaction(Next, FGuid::NewGuid()))
    {
        PC->ShowLocalized(Failure);
        return;
    }
    PC->ShowLocalized(ICCheatText::Format(bHasOverflow ? TEXT("CheatRegionItemsOverflow") : TEXT("CheatRegionItems"),
        Target->GetDisplayName(), Types, Quantity));
#endif
}

void UICDebugCheatManager::ICSetStat(FName Stat, const FString& Value)
{
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    auto* State = PC->GetWorldState();
    auto* Player = Cast<AICPlayerCharacter>(PC->GetPawn());
    auto* ASC = Player ? Player->GetICAbilitySystem() : nullptr;
    const FName PlayerID = UICWorldStateSubsystem::PlayerId();
    if (!State || !State->GetStoredCharacter(PlayerID) || !ASC)
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatPlayerRequired")));
        return;
    }
    FICCharacterState Snapshot = ASC->Capture();
    if (Snapshot.CharacterId != PlayerID || Snapshot.HP <= 0)
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatPlayerRequired")));
        return;
    }

    const auto* MainStat = MainStats.Find(Stat);
    const auto* Vital = Vitals.Find(Stat);
    const bool bMaximum = Value.Equals(TEXT("MAX"), ESearchCase::IgnoreCase);
    double Number = 0.;
    if ((!MainStat && !Vital) ||
        (!bMaximum && (!FDefaultValueHelper::ParseDouble(Value, Number) || !FMath::IsFinite(Number))))
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatStatUsage")));
        return;
    }
    if (MainStat)
    {
        constexpr int32 Limit = 10000;
        if (bMaximum) Number = Limit;
        if (Number < 1 || Number > Limit || Number != FMath::FloorToDouble(Number) ||
            !Snapshot.MainStats.Set(*MainStat, static_cast<int32>(Number)))
        {
            PC->ShowLocalized(ICCheatText::Format(TEXT("CheatStatRange"), 1, Limit));
            return;
        }
    }
    else
    {
        const float Limit = Snapshot.*(Vital->Maximum);
        if (bMaximum) Number = Limit;
        if (Number < 0 || Number > Limit)
        {
            PC->ShowLocalized(ICCheatText::Format(TEXT("CheatStatRange"), 0, Limit));
            return;
        }
        Snapshot.*(Vital->Current) = static_cast<float>(Number);
    }
    Snapshot.Equipment.Reset();
    if (!State->SetCharacterState(Snapshot))
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatStatFailed")));
        return;
    }
    if (Stat == TEXT("HP") && Snapshot.HP <= 0) Player->HandleZeroHP();
    PC->ShowLocalized(ICCheatText::Format(TEXT("CheatStatDone"), Stat.ToString().ToUpper(), Number));
#endif
}

void UICDebugCheatManager::ICStats()
{
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    const auto* Player = Cast<AICPlayerCharacter>(PC->GetPawn());
    const auto* ASC = Player ? Player->GetICAbilitySystem() : nullptr;
    const FICCharacterState Snapshot = ASC ? ASC->Capture() : FICCharacterState();
    if (Snapshot.CharacterId != UICWorldStateSubsystem::PlayerId())
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatPlayerRequired")));
        return;
    }
    const auto& Stats = Snapshot.MainStats;
    PC->ClientMessage(FString::Printf(TEXT("STR %d | DEX %d | INT %d | CON %d | LUK %d"),
        Stats.STR, Stats.DEX, Stats.INT, Stats.CON, Stats.LUK));
    PC->ClientMessage(FString::Printf(TEXT("HP %.2f/%.2f | MP %.2f/%.2f | SP %.2f/%.2f"),
        Snapshot.HP, Snapshot.MaxHP, Snapshot.MP, Snapshot.MaxMP, Snapshot.SP, Snapshot.MaxSP));
#endif
}
