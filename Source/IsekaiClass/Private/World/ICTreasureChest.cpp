#include "World/ICTreasureChest.h"

#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "World/State/ICWorldStateSubsystem.h"

AICTreasureChest::AICTreasureChest()
{
    Action = TEXT("TreasureChest");
    InteractionText = NSLOCTEXT("ICTreasure", "Open", "보물상자 열기");
}

void AICTreasureChest::BeginPlay()
{
    Super::BeginPlay();
    if (auto* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr)
        State->OnWorldRestored.AddUniqueDynamic(this, &ThisClass::RefreshCollectedVisibility);
    RefreshCollectedVisibility();
}

void AICTreasureChest::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (auto* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr)
        State->OnWorldRestored.RemoveDynamic(this, &ThisClass::RefreshCollectedVisibility);
    Super::EndPlay(EndPlayReason);
}

bool AICTreasureChest::IsOpened() const
{
    const auto* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    return State && State->HasOpenedTreasure(ChestID);
}

FText AICTreasureChest::GetInteractionText() const
{
    return IsOpened() ? FText::GetEmpty() : Super::GetInteractionText();
}

void AICTreasureChest::RefreshCollectedVisibility()
{
    const bool bCollected = IsOpened();
    if (bCollected == bHiddenByCollection) return;
    if (bCollected)
    {
        bHiddenBeforeCollection = IsHidden();
        bCollisionBeforeCollection = GetActorEnableCollision();
    }
    bHiddenByCollection = bCollected;
    SetActorHiddenInGame(bCollected || bHiddenBeforeCollection);
    SetActorEnableCollision(!bCollected && bCollisionBeforeCollection);
}

bool AICTreasureChest::TryInteract_Implementation(AICPlayerController* Controller)
{
    auto* State = Controller ? Controller->GetWorldState() : nullptr;
    if (!State || !Controller->bCreated || State->HasOpenedTreasure(ChestID)) return false;
    const auto* Row = ICAtlas::Chest(ChestID);
    const auto* Reward = Row ? ICAtlas::ChestReward(Row->RewardID) : nullptr;
    if (!Row || !Reward || Row->Type != ChestType || !ICAtlas::Region(Row->RegionID))
    {
        Controller->ShowLocalized(NSLOCTEXT("ICTreasure", "Invalid", "상자 ID와 유형, 보상 데이터를 확인하세요."));
        return true;
    }

    auto Next = State->ExportState();
    auto* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    bool bLearned = false;
    for (FName RecipeID : Reward->UnlockRecipeIDs)
    {
        FICDefinitionResult Result;
        const auto* Recipe = Definitions->Find<FICRecipeRow>(RecipeID, Result);
        bLearned |= Recipe && !Recipe->bUnlockedByDefault && !Next.UnlockedRecipeIDs.Contains(RecipeID);
    }
    if (!FICRewardService::ApplyFixedReward(Next, *Reward, Definitions))
    {
        Controller->ShowLocalized(NSLOCTEXT("ICTreasure", "RewardFailed", "보상을 받을 수 없어요. 가방 공간을 확인하세요."));
        return true;
    }
    Next.Codex.OpenedTreasureIDs.Add(ChestID);
    Next.DiscoveredRegionIDs.Add(Row->RegionID);
    if (!State->CommitGameplayTransaction(Next, FGuid::NewGuid())) return false;

    if (!Reward->Items.IsEmpty()) State->OnItemsReceived.Broadcast(Reward->Items);
    if (!Reward->UnlockRecipeIDs.IsEmpty())
        Controller->ShowLocalized(bLearned ? NSLOCTEXT("ICTreasure", "NewRecipe", "새 조합법을 배웠어요.") :
            NSLOCTEXT("ICTreasure", "KnownRecipe", "이미 알고 있는 조합법이에요. 상자는 도감에 기록했어요."));
    else Controller->ShowLocalized(NSLOCTEXT("ICTreasure", "Collected", "보물상자를 도감에 기록했어요."));
    OnChestOpened();
    RefreshCollectedVisibility();
    Controller->AutoSavePlayer();
    return true;
}
