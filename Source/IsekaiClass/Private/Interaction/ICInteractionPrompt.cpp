// 플레이어가 보고 있는 대상에 맞는 상호작용 안내를 선택합니다.
// 대상의 종류와 상태를 보고 열기, 대화, 채집처럼 알맞은 문구를 HUD에 제공하는 경로입니다.

#include "Interaction/ICInteractionPrompt.h"

#include "Codex/ICPetFence.h"
#include "Components/TextRenderComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Life/ICResourceRow.h"
#include "Data/Text/ICLocalization.h"
#include "Engine/GameInstance.h"
#include "Inventory/Actors/ICDroppedItem.h"
#include "Life/Crafting/ICCraftingStation.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Life/World/ICAquarium.h"
#include "Life/World/ICLifeActor.h"
#include "Life/World/ICPlayerHomeActors.h"
#include "Life/World/ICRanchAnimal.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NPC/World/ICNPCContainerActor.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "UI/Framework/ICText.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/Warp/ICPartyWarpComponent.h"
#include "World/Warp/ICWarpStone.h"

namespace ICInteractionPrompt
{
namespace
{
FText NamedAction(const TCHAR* Key, const FText& Name)
{
    const FText Label = ICText::Get(Key);
    return Name.IsEmpty() ? Label : FText::Format(INVTEXT("{0} · {1}"), Label, ICLocalization::Localize(Name));
}

const TCHAR* StationAction(FName Type, FName Action)
{
    if (Type == TEXT("SEW")) return TEXT("Prompt_Sew");
    if (Type == TEXT("WOOD")) return TEXT("Prompt_Carpentry");
    if (Type == TEXT("ENHANCE")) return TEXT("Prompt_Gemcraft");
    if (Type == TEXT("COOK") || (Type.IsNone() && Action == TEXT("Kitchen"))) return TEXT("Prompt_Cook");
    if (Type == TEXT("SMOKE")) return TEXT("Prompt_Smoke");
    if (Type == TEXT("FERMENT")) return TEXT("Prompt_Ferment");
    if (Type == TEXT("DRY")) return TEXT("Prompt_Dry");
    return TEXT("Prompt_Craft");
}

FICInteractionPrompt LifeAction(const AICLifeActor& Life, const AICPlayerController& Player)
{
    if (Life.LifeType == EICDefinitionType::FishingPoint)
    {
        if (Player.IsUsingGamepad()) return {ICText::Get(TEXT("FishingControlsPad")), false};
        const auto* Pawn = Cast<AICPlayerCharacter>(Player.GetPawn());
        const auto* Actions = Pawn ? Pawn->LifeActions.Get() : nullptr;
        if (Actions && Actions->IsFishingRodEquipped())
        {
            if (Actions->IsFishingRodReady()) return {ICText::Get(TEXT("FishingCastPrompt")), false, false, INVTEXT("J")};
            return {ICText::Get(TEXT("FishingRodPreparing")), false};
        }
        return {ICText::Get(TEXT("FishingDrawPrompt")), false, false, INVTEXT("H")};
    }
    if (Life.LifeType == EICDefinitionType::Crop)
    {
        if (Life.IsHarvestable()) return {NamedAction(TEXT("Prompt_Harvest"), Life.InteractionText)};
        if (Life.GetGrowthStage() >= 0) return {ICLocalization::Localize(Life.GetInteractionText()), false};
        if (Life.bPlantingPlot) return {ICText::Get(TEXT("Prompt_Plant"))};
    }
    if (Life.LifeType == EICDefinitionType::Resource)
    {
        const auto* GI = Player.GetGameInstance();
        const auto* Definitions = GI ? GI->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
        FICDefinitionResult Lookup;
        const auto* Row = Definitions ? Definitions->Find<FICResourceRow>(Life.DefinitionID, Lookup) : nullptr;
        const TCHAR* Key = TEXT("Prompt_Gather");
        if (Row && Row->Activity == EICLifeActivity::Mining) Key = TEXT("Prompt_Mine");
        if (Row && Row->Activity == EICLifeActivity::Woodcutting) Key = TEXT("Prompt_Log");
        return Life.IsResourceAvailable() ? FICInteractionPrompt{NamedAction(Key, Life.InteractionText)}
            : FICInteractionPrompt{ICText::Get(TEXT("Prompt_ResourceWaiting")), false};
    }
    return {ICLocalization::Localize(Life.GetInteractionText())};
}
}

FICInteractionPrompt Describe(const AActor& Actor, const AICPlayerController& Player)
{
    if (const auto* Drop = Cast<AICDroppedItem>(&Actor))
        return {NamedAction(TEXT("Prompt_Pickup"), Drop->Label ? Drop->Label->Text : FText::GetEmpty())};
    if (const auto* NPC = Cast<AICNPCBase>(&Actor))
    {
        if (NPC->IsSleepingForInteraction()) return {ICLocalization::Localize(NPC->GetInteractionText()), false};
        const auto& Definition = NPC->GetNPCDefinition();
        const FText Name = Definition.NameKey.IsEmpty() ? FText::FromName(Definition.ID) : FText::FromStringTable(
            TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"), Definition.NameKey);
        return {NamedAction(TEXT("NPC_Talk"), Name)};
    }
    if (Actor.IsA<AICRanchAnimal>()) return {ICText::Get(TEXT("Prompt_RanchHarvest"))};
    if (const auto* Life = Cast<AICLifeActor>(&Actor)) return LifeAction(*Life, Player);

    const auto* Object = Cast<AICInteractionActor>(&Actor);
    if (!Object) return {};
    const auto* Character = Cast<AICPlayerCharacter>(Player.GetPawn());
    if (const auto* Furniture = Cast<AICLifeObjectActor>(Object))
    {
        if (Furniture->ObjectType == EICLifeObjectType::Seat && Furniture->bPlayerCanSit)
        {
            if (Character && Character->LifeActions && Character->LifeActions->GetActiveSeat() == Furniture)
                return {ICText::Get(TEXT("Prompt_Stand"))};
            if (Furniture->IsPlayerLocked() || Furniture->IsOccupiedByAnyNPC())
                return {ICLocalization::Localize(Furniture->GetInteractionText()), false};
            return {ICText::Get(TEXT("Prompt_Sit"))};
        }
        if (Furniture->ObjectType == EICLifeObjectType::Bed)
        {
            const auto* State = Player.GetWorldState();
            const bool bHasAccess = Furniture->OwnerNPCID.IsNone() || (State &&
                State->GetSnapshot(Furniture->OwnerNPCID).Affinity > Furniture->PlayerRequiredAffinity);
            if (!Furniture->bPlayerCanSleep || Furniture->IsPlayerLocked() || Furniture->IsOccupiedByAnyNPC() || !bHasAccess)
                return {ICLocalization::Localize(Furniture->GetInteractionText()), false};
            return {ICText::Get(TEXT("Prompt_Sleep"))};
        }
    }
    if (const auto* Container = Cast<AICNPCContainerActor>(Object))
    {
        if (!Container->CanAccessContainer(&Player)) return {ICLocalization::Localize(Container->LockedMessage), false};
        if (Container->bPickupOnly && !Container->IsFurnitureLootAvailable())
            return {ICLocalization::Localize(Container->GetInteractionText()), false};
        return {ICText::Get(Container->bPickupOnly ? TEXT("Prompt_SearchFurniture") : TEXT("Prompt_OpenContainer"))};
    }
    if (const auto* Station = Cast<AICCraftingStation>(Object))
        return {ICText::Get(StationAction(Station->StationType, Station->Action))};
    if (const auto* Stone = Cast<AICWarpStone>(Object))
    {
        const bool bUnlocked = Character && Character->PartyWarp && Character->PartyWarp->IsWarpUnlocked(Stone->GetEffectiveWarpID());
        return {ICText::Get(bUnlocked ? TEXT("Prompt_WarpMap") : TEXT("Prompt_WarpActivate"))};
    }
    if (Object->IsA<AICAquarium>()) return {ICText::Get(TEXT("Prompt_ChangeFish"))};
    if (Object->IsA<AICPlayerStorage>() || (Object->Action == TEXT("Storage") && Object->bHome))
        return {ICText::Get(TEXT("Prompt_OpenStorage"))};

    const FName Action = Object->Action;
    if (Action == TEXT("Sleep")) return {ICText::Get(TEXT("Prompt_Sleep"))};
    if (Action == TEXT("Storage")) return {ICText::Get(TEXT("Prompt_OpenContainer")), Object->bAccessGranted};
    if (Action == TEXT("Kitchen") || Action == TEXT("Forge")) return {ICText::Get(StationAction(NAME_None, Action))};
    if (Action == TEXT("PetSynthesis")) return {ICText::Get(TEXT("Prompt_Synthesis"))};
    if (Action == TEXT("Loot") || Action == TEXT("Quest")) return {ICText::Get(TEXT("Prompt_Collect"))};
    return {ICLocalization::Localize(Object->GetInteractionText())};
}
}
