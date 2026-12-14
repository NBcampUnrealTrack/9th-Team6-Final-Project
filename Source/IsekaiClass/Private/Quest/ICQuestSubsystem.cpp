// 퀘스트 수락, 진행, 완료와 보상 지급을 관리합니다.
// 현재 상태에 맞는 행동만 적용하고 저장된 진행 정보와 화면을 갱신합니다.

#include "Quest/ICQuestSubsystem.h"
#include "ICQuestObjectiveEvaluator.h"

#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Rewards/ICRewardRows.h"
#include "Debug/ICLog.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Subsystems/SubsystemCollection.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Framework/ICText.h"
#include "World/ICAtlasCatalog.h"
#include "World/State/ICWorldStateSubsystem.h"

namespace
{
bool IsRunningQuest(const FICQuestState& Quest)
{
    return Quest.bAccepted && Quest.bStarted && !Quest.bCompleted && !Quest.bAbandoned;
}

FICQuestObjectiveEvaluator MakeObjectiveEvaluator(const UICQuestSubsystem& Subsystem)
{
    return FICQuestObjectiveEvaluator(Subsystem.GetWorld());
}
}

void UICQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ConfigureServices(Collection.InitializeDependency<UICDefinitionSubsystem>(),
        Collection.InitializeDependency<UICWorldStateSubsystem>(),
        Collection.InitializeDependency<UICTimeSubsystem>());
}

void UICQuestSubsystem::Deinitialize()
{
    ConfigureServices(nullptr, nullptr, nullptr);
    Super::Deinitialize();
}

void UICQuestSubsystem::ConfigureServices(UICDefinitionSubsystem* InDefinitions,
    UICWorldStateSubsystem* InState, UICTimeSubsystem* InTime)
{
    if (State)
    {
        State->OnInventoryChanged.RemoveDynamic(this, &ThisClass::HandleInventoryChanged);
        State->OnWorldRestored.RemoveDynamic(this, &ThisClass::HandleWorldRestored);
        State->OnCharacterChanged.RemoveDynamic(this, &ThisClass::HandleCharacterChanged);
    }
    Definitions = InDefinitions;
    State = InState;
    Time = InTime;
    IsBaselineReady = false;
    if (State)
    {
        State->OnInventoryChanged.AddUniqueDynamic(this, &ThisClass::HandleInventoryChanged);
        State->OnWorldRestored.AddUniqueDynamic(this, &ThisClass::HandleWorldRestored);
        State->OnCharacterChanged.AddUniqueDynamic(this, &ThisClass::HandleCharacterChanged);
        InventoryBaseline = State->GetInventorySnapshot();
        IsBaselineReady = true;
    }
}

bool UICQuestSubsystem::CommitQuestState(const FICWorldState& Candidate, FGuid TransactionID)
{
    if (!State || !TransactionID.IsValid()) return false;
    TGuardValue<bool> Guard(IsProcessing, true);
    if (!State->CommitGameplayTransaction(Candidate, TransactionID)) return false;
    InventoryBaseline = State->GetInventorySnapshot();
    IsBaselineReady = true;
    return true;
}

namespace
{
const FName VillageLoanPayments(TEXT("VILLAGE_LOAN_PAYMENTS"));
constexpr int32 VillageLoanInstallments = 10;
}

int32 UICQuestSubsystem::GetVillageLoanBalance(const FICWorldState& World)
{
    const int32 Payments = FMath::Clamp(World.ProgressionStages.FindRef(VillageLoanPayments), 0, VillageLoanInstallments);
    return (VillageLoanInstallments - Payments) * VillageLoanInstallment;
}

bool UICQuestSubsystem::IsVillageLoanBlockingStory(const FICWorldState& World)
{
    // Debt controls house expansion, not unrelated story chapters. The campaign
    // defines its own prerequisites; retired quest IDs must not lock new stories.
    return false;
}

bool UICQuestSubsystem::PayVillageLoan(AICPlayerController& Player, int32 Amount)
{
    if (Amount <= 0 || Amount % VillageLoanInstallment != 0) return false;
    if (!State || Player.GetWorldState() != State || !State->FlushParticipants()) return false;
    auto Next = State->ExportState();
    const int32 Balance = GetVillageLoanBalance(Next);
    if (!Next.bPlayerCreated || Amount > Balance) return false;
    if (Next.Gold < Amount)
    {
        Player.ShowLocalized(FText::Format(ICText::Get(TEXT("VillagePaymentInsufficient")), FText::AsNumber(Amount)));
        return false;
    }
    Next.Gold -= Amount;
    const int32 Remaining = Balance - Amount;
    Next.ProgressionStages.FindOrAdd(VillageLoanPayments) =
        VillageLoanInstallments - Remaining / VillageLoanInstallment;
    if (!State->CommitGameplayTransaction(Next, FGuid::NewGuid())) return false;
    Player.SetGold(State->ExportState().Gold);
    EvaluateQuests();
    Player.ShowLocalized(Remaining == 0 ? ICText::Get(TEXT("VillageLoanPaid"))
        : FText::Format(ICText::Get(TEXT("VillageLoanRemaining")), FText::AsNumber(Remaining)));
    Player.AutoSavePlayer();
    return true;
}

bool UICQuestSubsystem::CanAccept(const FICQuestRow& Definition, const FICWorldState& World) const
{
    if (!World.bPlayerCreated)
    {
        return false;
    }
    if (!Definition.TradeCargo.IsNull() && !GetActiveTradeQuest().IsNone()) return false;
    if (const FICQuestState* Existing = World.Quests.Find(Definition.ID))
    {
        if ((Existing->bAccepted && !Existing->bCompleted)
            || (Existing->bCompleted && !Definition.bRepeatable))
        {
            return false;
        }
    }
    for (FName PrerequisiteID : Definition.PrerequisiteQuestIDs)
    {
        const FICQuestState* Prerequisite = World.Quests.Find(PrerequisiteID);
        if (!Prerequisite || !Prerequisite->bCompleted)
        {
            return false;
        }
    }
    if (Definition.bRequireAllClassmatesAtMaxAffinity)
    {
        TArray<FName> NPCIDs;
        if (!Definitions->GetDefinitionIDs(EICDefinitionType::NPC, NPCIDs).bSuccess) return false;
        int32 Classmates = 0;
        for (FName ID : NPCIDs)
        {
            FICDefinitionResult Result;
            const auto* NPC = Definitions->Find<FICNPCRow>(ID, Result);
            if (!NPC || NPC->bDeprecated || !NPC->bClassmate) continue;
            ++Classmates;
            const auto* Character = World.Characters.Find(ID);
            if (!Character || Character->Affinity < 500) return false;
        }
        if (Classmates == 0) return false;
    }
    if (Definition.AcceptanceConditions.IsEmpty())
    {
        return true;
    }
    const AICPlayerController* Controller = GetWorld()
        ? Cast<AICPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    const AICPlayerCharacter* Player = Controller
        ? Cast<AICPlayerCharacter>(Controller->GetPawn()) : nullptr;
    const UICAbilitySystemComponent* Ability = Player ? Player->GetICAbilitySystem() : nullptr;
    if (!Ability)
    {
        return false;
    }
    for (const FICConditionGroup& Group : Definition.AcceptanceConditions)
    {
        if (!Ability->Conditions(Group))
        {
            return false;
        }
    }
    return true;
}

bool UICQuestSubsystem::AcceptQuest(FName QuestID)
{
    if (IsProcessing) return false;
    return AcceptQuestInternal(QuestID);
}

bool UICQuestSubsystem::AcceptQuestFromNPC(FName QuestID, FName NPCID)
{
    return !IsProcessing && !NPCID.IsNone() && AcceptQuestInternal(QuestID, NPCID);
}

bool UICQuestSubsystem::AcceptQuestInternal(FName QuestID, FName OfferNPCID)
{
    if (!Definitions || !State || !Time)
    {
        return false;
    }
    FICQuestRow Definition;
    if (!Definitions->GetQuest(QuestID, Definition).bSuccess)
    {
        return false;
    }
    const bool bTrade = !Definition.TradeCargo.IsNull();
    if (bTrade && (OfferNPCID.IsNone() || OfferNPCID != Definition.OfferNPCID
        || Definition.TurnInNPCID.IsNone() || Definition.TurnInNPCID == OfferNPCID
        || Definition.CompletionMode != EICQuestCompletionMode::NPCInteraction)) return false;
    FICWorldState Candidate = State->ExportState();
    if (!CanAccept(Definition, Candidate))
    {
        return false;
    }
    if (!Definition.AcceptanceQuestItems.IsEmpty())
    {
        UICInventoryComponent* Staging = NewObject<UICInventoryComponent>(this);
        Staging->BeginStaging(Definitions, Candidate.Job);
        if (!Staging->ApplySnapshot(Candidate.Inventory))
        {
            return false;
        }
        // Keep quest items on abandon; only replenish missing grants on reacceptance.
        const FICQuestState* Previous = Candidate.Quests.Find(QuestID);
        TMap<FName, int32> GrantCounts;
        for (const FICItemAmount& Item : Definition.AcceptanceQuestItems)
        {
            if (Item.Count <= 0 || GrantCounts.FindRef(Item.ItemID) > MAX_int32 - Item.Count)
            {
                return false;
            }
            GrantCounts.FindOrAdd(Item.ItemID) += Item.Count;
        }
        for (const auto& Grant : GrantCounts)
        {
            FICItemRow ItemDefinition;
            if (!Definitions->GetItem(Grant.Key, ItemDefinition).bSuccess
                || ItemDefinition.Kind != EPlayerItemKind::Quest)
            {
                return false;
            }
            const int32 Count = Previous && Previous->bAbandoned
                ? FMath::Max(0, Grant.Value - FICQuestObjectiveEvaluator::CountOwnedItem(Candidate.Inventory, Grant.Key)) : Grant.Value;
            if (Count > 0 && !Staging->AddItem(Grant.Key, Count, false))
            {
                return false;
            }
        }
        Candidate.Inventory = Staging->GetSnapshot();
    }
    FName RunningQuest;
    for (auto& Pair : Candidate.Quests)
        if (IsRunningQuest(Pair.Value))
        {
            RunningQuest = Pair.Key;
            if (bTrade) Pair.Value.bStarted = false;
            break;
        }
    FICQuestState& Quest = Candidate.Quests.FindOrAdd(QuestID);
    Quest.bAccepted = true;
    Quest.bStarted = bTrade || RunningQuest.IsNone();
    Quest.ResumeQuestAfterTrade = bTrade ? RunningQuest : NAME_None;
    Quest.bAbandoned = false;
    Quest.bCompleted = false;
    Quest.bRewardClaimed = false;
    Quest.RewardTransactionID.Invalidate();
    Quest.Objectives.Reset();
    Quest.AcceptedAtGameMinute = Time->GetClock().GameMinute;
    // Acceptance and automatic tracking are one transaction. Existing progress stays intact.
    if (!CommitQuestState(Candidate, FGuid::NewGuid())) return false;
    UE_LOG(LogICWorldState, Log, TEXT("[Quest.Accepted] Quest=%s"), *QuestID.ToString());
    if (!IsProcessing)
    {
        EvaluateQuests();
    }
    return true;
}

bool UICQuestSubsystem::StartQuest(FName QuestID)
{
    if (!Definitions || !State || !Time || IsProcessing) return false;
    FICQuestRow Definition;
    FICWorldState Candidate = State->ExportState();
    FICQuestState* Selected = Candidate.Quests.Find(QuestID);
    if (!Selected || !Selected->bAccepted || Selected->bCompleted || Selected->bAbandoned
        || !Definitions->GetQuest(QuestID, Definition).bSuccess) return false;
    if (Selected->bStarted) return true;
    if (!GetActiveTradeQuest().IsNone()) return false;

    // Tracking changes the HUD target, never erases earned objective progress.
    for (auto& Pair : Candidate.Quests)
    {
        if (Pair.Value.bStarted && !Pair.Value.bCompleted)
        {
            Pair.Value.bStarted = false;
        }
    }
    Selected->bStarted = true;
    Selected->AcceptedAtGameMinute = Time->GetClock().GameMinute;
    if (!CommitQuestState(Candidate, FGuid::NewGuid())) return false;
    EvaluateQuests();
    return true;
}

FName UICQuestSubsystem::GetActiveTradeQuest() const
{
    if (!State || !Definitions) return NAME_None;
    for (const auto& Entry : State->GetQuestStates())
    {
        if (!IsRunningQuest(Entry.Value)) continue;
        FICDefinitionResult Result;
        const auto* Definition = Definitions->Find<FICQuestRow>(Entry.Key, Result);
        if (Definition && !Definition->TradeCargo.IsNull()) return Entry.Key;
    }
    return NAME_None;
}

TSoftObjectPtr<UStaticMesh> UICQuestSubsystem::GetActiveTradeCargo() const
{
    const FName TradeQuest = GetActiveTradeQuest();
    if (TradeQuest.IsNone()) return {};
    FICDefinitionResult Result;
    const auto* Definition = Definitions->Find<FICQuestRow>(TradeQuest, Result);
    return Definition ? Definition->TradeCargo : TSoftObjectPtr<UStaticMesh>();
}

void UICQuestSubsystem::ResumeQuestAfterTrade(FICWorldState& World, FICQuestState& Trade) const
{
    const FName ResumeID = Trade.ResumeQuestAfterTrade;
    Trade.ResumeQuestAfterTrade = NAME_None;
    if (ResumeID.IsNone()) return;
    if (auto* Previous = World.Quests.Find(ResumeID);
        Previous && Previous->bAccepted && !Previous->bCompleted && !Previous->bAbandoned)
    {
        Previous->bStarted = true;
    }
}

bool UICQuestSubsystem::AbandonQuest(FName QuestID)
{
    if (!Definitions || !State || IsProcessing) return false;
    FICQuestRow Definition;
    FICWorldState Candidate = State->ExportState();
    FICQuestState* Quest = Candidate.Quests.Find(QuestID);
    if (!Quest || !Quest->bAccepted || Quest->bCompleted
        || !Definitions->GetQuest(QuestID, Definition).bSuccess || !Definition.bAllowAbandon) return false;
    Quest->bAccepted = false;
    Quest->bStarted = false;
    Quest->bAbandoned = true;
    Quest->Objectives.Reset();
    Quest->AcceptedAtGameMinute = 0;
    ResumeQuestAfterTrade(Candidate, *Quest);
    return CommitQuestState(Candidate, FGuid::NewGuid());
}

bool UICQuestSubsystem::IsObjectiveComplete(const FICQuestObjectiveDefinition& Objective,
    const FICQuestState& Quest, const FICWorldState& World) const
{
    return MakeObjectiveEvaluator(*this).IsComplete(Objective, Quest, World);
}

bool UICQuestSubsystem::GetObjectiveProgress(const FICQuestObjectiveDefinition& Objective,
    const FICQuestState& Quest, const FICWorldState& World, int32& CurrentCount) const
{
    return MakeObjectiveEvaluator(*this).GetProgress(Objective, Quest, World, CurrentCount);
}

bool UICQuestSubsystem::IsObjectiveGroupComplete(const FICQuestObjectiveGroup& Group,
    const FICQuestState& Quest, const FICWorldState& World) const
{
    return MakeObjectiveEvaluator(*this).IsGroupComplete(Group, Quest, World);
}

bool UICQuestSubsystem::AreObjectivesComplete(const FICQuestRow& Definition,
    const FICQuestState& Quest, const FICWorldState& World) const
{
    return MakeObjectiveEvaluator(*this).AreObjectivesComplete(Definition, Quest, World);
}

bool UICQuestSubsystem::TryCompleteDeliveryGroup(const FICQuestRow& Definition,
    const FICQuestObjectiveGroup& Group, FICWorldState& Candidate) const
{
    FICQuestState& Quest = Candidate.Quests.FindChecked(Definition.ID);
    if (IsObjectiveGroupComplete(Group, Quest, Candidate)) return true;

    UICInventoryComponent* Staging = nullptr;
    for (const FICQuestObjectiveDefinition& Objective : Group.Objectives)
    {
        if (Objective.Type == EICQuestObjectiveType::DeliverCargo && !Definition.TradeCargo.IsNull()
            && Objective.Target.Type == EICDefinitionType::NPC && Objective.Target.ID == Definition.TurnInNPCID)
        {
            Quest.Objectives.Add(Objective.ObjectiveID, Objective.RequiredCount);
            if (Group.Policy == EICConditionPolicy::Any) break;
            continue;
        }
        if (Objective.Type != EICQuestObjectiveType::DeliverItem
            || IsObjectiveComplete(Objective, Quest, Candidate)) continue;
        if (!Staging)
        {
            Staging = NewObject<UICInventoryComponent>();
            Staging->BeginStaging(Definitions, Candidate.Job);
        }

        const int32 Remaining = Objective.RequiredCount - Quest.Objectives.FindRef(Objective.ObjectiveID);
        FICInventoryState UpdatedInventory;
        if (Remaining <= 0 || !Staging->ApplySnapshot(Candidate.Inventory)
            || !Staging->BuildQuestItemConsumption(Objective.Target.ID, Remaining, UpdatedInventory))
        {
            if (Group.Policy == EICConditionPolicy::All) return false;
            continue;
        }
        Candidate.Inventory = MoveTemp(UpdatedInventory);
        Quest.Objectives.Add(Objective.ObjectiveID, Objective.RequiredCount);
        if (Group.Policy == EICConditionPolicy::Any) break;
    }
    return IsObjectiveGroupComplete(Group, Quest, Candidate);
}

bool UICQuestSubsystem::PrepareDeliveryObjectives(const FICQuestRow& Definition,
    FICWorldState& World) const
{
    const FICQuestState* Quest = World.Quests.Find(Definition.ID);
    if (!Quest || !IsRunningQuest(*Quest)) return false;
    if (AreObjectivesComplete(Definition, *Quest, World)) return true;

    FICWorldState Working = World;
    for (const FICQuestObjectiveGroup& Group : Definition.ObjectiveGroups)
    {
        FICWorldState Trial = Working;
        if (!TryCompleteDeliveryGroup(Definition, Group, Trial))
        {
            if (Definition.ObjectiveGroupPolicy == EICConditionPolicy::All) return false;
            continue;
        }
        Working = MoveTemp(Trial);
        if (Definition.ObjectiveGroupPolicy == EICConditionPolicy::Any) break;
    }
    if (!AreObjectivesComplete(Definition, Working.Quests.FindChecked(Definition.ID), Working)) return false;
    World = MoveTemp(Working);
    return true;
}

bool UICQuestSubsystem::ApplyReward(FICWorldState& Candidate, const FICRewardRow& Reward)
{
    return FICRewardService::ApplyFixedReward(Candidate, Reward, Definitions);
}

bool UICQuestSubsystem::CompleteQuest(FName QuestID, const FICQuestRow& Definition,
    bool IsForced, const FICWorldState* PreparedWorld)
{
    if (!Definitions || !State || !Time)
    {
        return false;
    }
    FICWorldState Candidate = PreparedWorld ? *PreparedWorld : State->ExportState();
    FICQuestState* Quest = Candidate.Quests.Find(QuestID);
    if (!Quest || !Quest->bAccepted || !Quest->bStarted || Quest->bCompleted
        || (!IsForced && !AreObjectivesComplete(Definition, *Quest, Candidate)))
    {
        return false;
    }
    bool IsRewardApplied = true;
    if (!Definition.RewardID.IsNone())
    {
        FICRewardRow Reward;
        if (!Definitions->GetReward(Definition.RewardID, Reward).bSuccess
            || !ApplyReward(Candidate, Reward))
        {
            UE_LOG(LogICWorldState, Warning, TEXT("[Quest.RewardRejected] Quest=%s Reward=%s"),
                *QuestID.ToString(), *Definition.RewardID.ToString());
            if (!IsForced)
            {
                return false;
            }
            Candidate = State->ExportState();
            IsRewardApplied = false;
        }
    }
    Quest = Candidate.Quests.Find(QuestID);
    const FGuid TransactionID = FGuid::NewGuid();
    Quest->bCompleted = true;
    Quest->bStarted = false;
    Quest->bRewardClaimed = IsRewardApplied;
    Quest->RewardTransactionID = IsRewardApplied ? TransactionID : FGuid();
    Quest->CompletionCount++;
    Quest->CompletedAtGameMinute = Time->GetClock().GameMinute;
    if (Definition.bEndingQuest && !IsForced)
    {
        Candidate.bEndingCleared = true;
        Candidate.EndingKind = TEXT("Ending.Normal");
    }
    ResumeQuestAfterTrade(Candidate, *Quest);
    if (!CommitQuestState(Candidate, TransactionID))
    {
        return false;
    }
    UE_LOG(LogICWorldState, Log, TEXT("[Quest.Completed] Quest=%s Reward=%s"),
        *QuestID.ToString(), *Definition.RewardID.ToString());
    return true;
}

int32 UICQuestSubsystem::ForceCompleteActiveQuests()
{
    if (!Definitions || !State || !Time || IsProcessing)
    {
        return 0;
    }

    const FICWorldState World = State->ExportState();
    int32 CompletedCount = 0;
    for (const auto& Entry : World.Quests)
    {
        if (!Entry.Value.bAccepted || !Entry.Value.bStarted || Entry.Value.bCompleted)
        {
            continue;
        }

        FICQuestRow Definition;
        if (Definitions->GetQuest(Entry.Key, Definition).bSuccess
            && CompleteQuest(Entry.Key, Definition, true))
        {
            ++CompletedCount;
        }
    }
    return CompletedCount;
}

bool UICQuestSubsystem::TurnInQuest(FName QuestID, FName NPCID)
{
    if (!Definitions || !State || IsProcessing)
    {
        return false;
    }
    FICQuestRow Definition;
    if (NPCID.IsNone() || !Definitions->GetQuest(QuestID, Definition).bSuccess
        || Definition.CompletionMode != EICQuestCompletionMode::NPCInteraction
        || Definition.TurnInNPCID != NPCID)
    {
        return false;
    }
    FICWorldState Candidate = State->ExportState();
    if (!PrepareDeliveryObjectives(Definition, Candidate)
        || !CompleteQuest(QuestID, Definition, false, &Candidate))
    {
        return false;
    }
    EvaluateQuests();
    return true;
}

bool UICQuestSubsystem::CanOfferQuest(FName QuestID) const
{
    if (!Definitions || !State) return false;
    FICQuestRow Definition;
    return Definitions->GetQuest(QuestID, Definition).bSuccess
        && !Definition.IsAutoAccept && !Definition.OfferNPCID.IsNone()
        && CanAccept(Definition, State->ExportState());
}

bool UICQuestSubsystem::AreQuestObjectivesReady(FName QuestID) const
{
    if (!Definitions || !State) return false;
    FICQuestRow Definition;
    if (!Definitions->GetQuest(QuestID, Definition).bSuccess) return false;
    FICWorldState World = State->ExportState();
    return PrepareDeliveryObjectives(Definition, World);
}

bool UICQuestSubsystem::DeliverItem(FName QuestID, FName ObjectiveID)
{
    if (!Definitions || !State || !Time || IsProcessing)
    {
        return false;
    }
    FICQuestRow Definition;
    if (!Definitions->GetQuest(QuestID, Definition).bSuccess)
    {
        return false;
    }
    const FICQuestObjectiveDefinition* Objective = nullptr;
    for (const FICQuestObjectiveGroup& Group : Definition.ObjectiveGroups)
    {
        for (const FICQuestObjectiveDefinition& Entry : Group.Objectives)
        {
            if (Entry.ObjectiveID == ObjectiveID && Entry.Type == EICQuestObjectiveType::DeliverItem)
            {
                Objective = &Entry;
                break;
            }
        }
    }
    if (!Objective)
    {
        return false;
    }
    FICWorldState Candidate = State->ExportState();
    FICQuestState* Quest = Candidate.Quests.Find(QuestID);
    if (!Quest || !Quest->bAccepted || !Quest->bStarted || Quest->bCompleted)
    {
        return false;
    }
    const int32 Remaining = Objective->RequiredCount - Quest->Objectives.FindRef(ObjectiveID);
    if (Remaining <= 0)
    {
        return false;
    }
    UICInventoryComponent* Staging = NewObject<UICInventoryComponent>(this);
    Staging->BeginStaging(Definitions, Candidate.Job);
    if (!Staging->ApplySnapshot(Candidate.Inventory)
        || !Staging->BuildQuestItemConsumption(Objective->Target.ID, Remaining, Candidate.Inventory))
    {
        return false;
    }
    Quest->Objectives.Add(ObjectiveID, Objective->RequiredCount);
    if (!CommitQuestState(Candidate, FGuid::NewGuid()))
    {
        return false;
    }
    UE_LOG(LogICWorldState, Log, TEXT("[Quest.ItemDelivered] Quest=%s Objective=%s Item=%s Count=%d"),
        *QuestID.ToString(), *ObjectiveID.ToString(), *Objective->Target.ID.ToString(), Remaining);
    if (!IsProcessing)
    {
        EvaluateQuests();
    }
    return true;
}

bool UICQuestSubsystem::ReportObjectiveEvent(EICQuestObjectiveType Type, FName TargetID,
    int32 Count, FGuid EventID, EICLifeActivity Activity, FName OutputItemID, FName DialogueID, bool bActivityObjectivesOnly)
{
    if (!Definitions || !State || IsProcessing || !EventID.IsValid() || TargetID.IsNone() || Count <= 0
        || Type == EICQuestObjectiveType::DeliverItem || Type == EICQuestObjectiveType::DeliverCargo || Type == EICQuestObjectiveType::PossessItem
        || Type == EICQuestObjectiveType::Affinity || Type == EICQuestObjectiveType::Stat
        || Type == EICQuestObjectiveType::Companion)
    {
        return false;
    }
    EvaluateQuests();
    FICWorldState Candidate = State->ExportState();
    if (!Candidate.bPlayerCreated || Candidate.ProcessedEventIDs.Contains(EventID))
    {
        return false;
    }
    bool IsChanged = false;
    for (auto& Entry : Candidate.Quests)
    {
        FICQuestState& Quest = Entry.Value;
        if (!IsRunningQuest(Quest))
        {
            continue;
        }
        FICQuestRow Definition;
        if (!Definitions->GetQuest(Entry.Key, Definition).bSuccess)
        {
            continue;
        }
        for (const FICQuestObjectiveGroup& Group : Definition.ObjectiveGroups)
        {
            for (const FICQuestObjectiveDefinition& Objective : Group.Objectives)
            {
                const bool IsTargetMatch = Objective.Target.ID == TargetID
                    || (Type == EICQuestObjectiveType::Craft
                        && (Objective.Target.ID.IsNone()
                            || (Objective.Target.Type == EICDefinitionType::Item
                                && Objective.Target.ID == OutputItemID)));
                if (Objective.Type != Type || !IsTargetMatch
                    || (bActivityObjectivesOnly && !Objective.bFilterLifeActivity)
                    || (Objective.bFilterLifeActivity && Objective.LifeActivity != Activity)
                    || (!Objective.OutputItemID.IsNone() && Objective.OutputItemID != OutputItemID)
                    || (!Objective.DialogueID.IsNone() && Objective.DialogueID != DialogueID))
                {
                    continue;
                }
                const int32 Progress = Quest.Objectives.FindRef(Objective.ObjectiveID);
                const int32 Updated = static_cast<int32>(FMath::Min<int64>(
                    Objective.RequiredCount, static_cast<int64>(Progress) + Count));
                if (Updated > Progress)
                {
                    Quest.Objectives.Add(Objective.ObjectiveID, Updated);
                    IsChanged = true;
                }
            }
        }
    }
    if (!IsChanged)
    {
        return false;
    }
    Candidate.ProcessedEventIDs.Add(EventID);
    if (!CommitQuestState(Candidate, FGuid::NewGuid()))
    {
        return false;
    }
    EvaluateQuests();
    return true;
}

void UICQuestSubsystem::HandleInventoryChanged()
{
    if (!State || IsProcessing)
    {
        return;
    }
    const FICInventoryState CurrentInventory = State->GetInventorySnapshot();
    if (!IsBaselineReady)
    {
        InventoryBaseline = CurrentInventory;
        IsBaselineReady = true;
        EvaluateQuests();
        return;
    }
    const FICInventoryState PreviousInventory = InventoryBaseline;
    InventoryBaseline = CurrentInventory;

    TSet<FName> ItemIDs;
    const auto AddIDs = [&ItemIDs](const FICInventoryState& Inventory)
    {
        for (const FPlayerItemInstance& Item : Inventory.Bag.Slots) ItemIDs.Add(Item.ItemID);
        for (const FPlayerItemInstance& Item : Inventory.QuestItems) ItemIDs.Add(Item.ItemID);
        for (const FPlayerItemInstance& Item : Inventory.Equipment) ItemIDs.Add(Item.ItemID);
        for (const FPlayerItemInstance& Item : Inventory.WeaponSlots) ItemIDs.Add(Item.ItemID);
        for (const auto& Storage : Inventory.Storage)
        {
            for (const FPlayerItemInstance& Item : Storage.Value.Slots) ItemIDs.Add(Item.ItemID);
        }
    };
    AddIDs(CurrentInventory);
    AddIDs(PreviousInventory);
    ItemIDs.Remove(NAME_None);

    if (!Definitions || ItemIDs.IsEmpty())
    {
        EvaluateQuests();
        return;
    }
    FICWorldState Candidate = State->ExportState();
    bool IsChanged = false;
    for (auto& Entry : Candidate.Quests)
    {
        FICQuestState& Quest = Entry.Value;
        if (!IsRunningQuest(Quest))
        {
            continue;
        }
        FICQuestRow Definition;
        if (!Definitions->GetQuest(Entry.Key, Definition).bSuccess)
        {
            continue;
        }
        for (const FICQuestObjectiveGroup& Group : Definition.ObjectiveGroups)
        {
            for (const FICQuestObjectiveDefinition& Objective : Group.Objectives)
            {
                if (Objective.Type != EICQuestObjectiveType::Collect
                    || Objective.bFilterLifeActivity || !Objective.OutputItemID.IsNone()
                    || !ItemIDs.Contains(Objective.Target.ID))
                {
                    continue;
                }
                const int64 Added = static_cast<int64>(FICQuestObjectiveEvaluator::CountOwnedItem(CurrentInventory, Objective.Target.ID))
                    - FICQuestObjectiveEvaluator::CountOwnedItem(PreviousInventory, Objective.Target.ID);
                if (Added <= 0)
                {
                    continue;
                }
                const int32 Progress = Quest.Objectives.FindRef(Objective.ObjectiveID);
                const int32 Updated = static_cast<int32>(FMath::Min<int64>(
                    Objective.RequiredCount, static_cast<int64>(Progress) + Added));
                if (Updated > Progress)
                {
                    Quest.Objectives.Add(Objective.ObjectiveID, Updated);
                    IsChanged = true;
                }
            }
        }
    }
    if (IsChanged)
    {
        CommitQuestState(Candidate, FGuid::NewGuid());
    }
    EvaluateQuests();
    InventoryBaseline = State->GetInventorySnapshot();
}

void UICQuestSubsystem::HandleWorldRestored()
{
    if (!State || IsProcessing)
    {
        return;
    }
    InventoryBaseline = State->GetInventorySnapshot();
    IsBaselineReady = true;
    EvaluateQuests();
}

void UICQuestSubsystem::HandleCharacterChanged(FName CharacterID)
{
    if (!CharacterID.IsNone())
    {
        // A transaction broadcasts characters before inventory. Account for its
        // item delta before evaluation can commit a reward and reset the baseline.
        HandleInventoryChanged();
    }
}

void UICQuestSubsystem::RefreshAvailableQuests()
{
    EvaluateQuests();
}

void UICQuestSubsystem::EvaluateQuests()
{
    if (!Definitions || !State || !Time || IsProcessing || !State->ExportState().bPlayerCreated)
    {
        return;
    }
    TArray<FName> QuestIDs;
    const FICDefinitionResult Lookup = Definitions->GetDefinitionIDs(EICDefinitionType::Quest, QuestIDs);
    if (!Lookup.bSuccess)
    {
        UE_LOG(LogICWorldState, Warning, TEXT("[Quest.DefinitionListRejected] Row=%s Field=%s Reason=%s"),
            *Lookup.Row.ToString(), *Lookup.Field, *Lookup.Reason);
        return;
    }
    TGuardValue<bool> Guard(IsProcessing, true);
    for (int32 Pass = 0; Pass < QuestIDs.Num() * 2; ++Pass)
    {
        bool IsChanged = false;
        // World includes inventories, residents and construction. Copy once per
        // pass, then refresh only after a successful transaction (900 quests).
        FICWorldState World = State->ExportState();
        for (FName QuestID : QuestIDs)
        {
            FICQuestRow Definition;
            if (!Definitions->GetQuest(QuestID, Definition).bSuccess)
            {
                continue;
            }
            const FICQuestState* Quest = World.Quests.Find(QuestID);
            if ((!Quest || (!Quest->bAccepted&&!Quest->bAbandoned)) && Definition.IsAutoAccept && CanAccept(Definition, World))
            {
                if (AcceptQuestInternal(QuestID))
                {
                    IsChanged = true;
                    World = State->ExportState();
                    Quest = World.Quests.Find(QuestID);
                }
            }
            if (Quest && Quest->bAccepted && Quest->bStarted && !Quest->bCompleted
                && Definition.CompletionMode == EICQuestCompletionMode::SystemEvent
                && AreObjectivesComplete(Definition, *Quest, World)
                && CompleteQuest(QuestID, Definition))
            {
                IsChanged = true;
                World = State->ExportState();
            }
        }
        if (!IsChanged)
        {
            break;
        }
    }
    InventoryBaseline = State->GetInventorySnapshot();
    IsBaselineReady = true;
}

FName UICQuestSubsystem::GetTrackedQuestID(const FICWorldState& World)
{
    FName Selected = NAME_None;
    double SelectedTime = 0;
    for (const auto& Entry : World.Quests)
    {
        if (!IsRunningQuest(Entry.Value)) continue;
        if (Selected.IsNone() || Entry.Value.AcceptedAtGameMinute > SelectedTime
            || (Entry.Value.AcceptedAtGameMinute == SelectedTime && Entry.Key.LexicalLess(Selected)))
        {
            Selected = Entry.Key;
            SelectedTime = Entry.Value.AcceptedAtGameMinute;
        }
    }
    return Selected;
}

int32 UICQuestSubsystem::GetNPCQuestMarker(FName NPCID) const
{
    return GetNPCQuestMarkerForHUD(NPCID, true);
}

int32 UICQuestSubsystem::GetNPCQuestMarkerForHUD(FName NPCID, bool bInOfferRange) const
{
    IC_TRACE_FUNCTION();
    if (!Definitions || !State || NPCID.IsNone()) return 0;
    const FICWorldState& World = State->GetStateView();
    if (const auto* NPC = World.Characters.Find(NPCID); NPC && NPC->IsDowned()) return 0;

    // 진행 중인 목표·완료 표식은 거리와 상관없이 검색합니다. 등록된 진행 퀘스트 ID를 바로 찾습니다.
    const FName TrackedID = GetTrackedQuestID(World);
    FICDefinitionResult Result;
    const auto* Tracked = TrackedID.IsNone() ? nullptr : Definitions->Find<FICQuestRow>(TrackedID, Result);
    if (Tracked)
    {
        const FICQuestState& Progress = World.Quests.FindChecked(TrackedID);
        const auto* NPCDefinition = Definitions->Find<FICNPCRow>(NPCID, Result);
        const FName Anchor = NPCDefinition ? NPCDefinition->InitialAnchorID : NAME_None;
        const bool bTurnInNPC = Tracked->TurnInNPCID == NPCID;
        const auto MatchesObjective = [NPCID, Anchor](const FICQuestObjectiveDefinition& Entry)
        {
            return (Entry.Target.Type == EICDefinitionType::NPC && Entry.Target.ID == NPCID)
                || (!Anchor.IsNone() && (Entry.GuidanceAnchorID == Anchor
                    || (Entry.Target.Type == EICDefinitionType::Anchor && Entry.Target.ID == Anchor)));
        };
        bool bHasObjectiveHere = false;
        for (const auto& Group : Tracked->ObjectiveGroups)
        {
            if (!Group.Objectives.ContainsByPredicate(MatchesObjective) || IsObjectiveGroupComplete(Group, Progress, World)) continue;
            bHasObjectiveHere = Group.Objectives.ContainsByPredicate([&](const FICQuestObjectiveDefinition& Entry)
                { return MatchesObjective(Entry) && !IsObjectiveComplete(Entry, Progress, World); });
            if (bHasObjectiveHere) break;
        }
        if (bTurnInNPC || bHasObjectiveHere)
        {
            const bool bReady = AreQuestObjectivesReady(TrackedID);
            if (bReady ? bTurnInNPC : bHasObjectiveHere) return 2;
        }
    }

    // 새 퀘스트 표시는 가까이 있을 때만 빌드합니다. 수락 가능 여부는 항상 현재 상태에서 계산합니다.
    if (!bInOfferRange) return 0;
    TArray<FName> IDs;
    Definitions->GetDefinitionIDs(EICDefinitionType::Quest, IDs);
    for (FName ID : IDs)
    {
        const auto* Quest = Definitions->Find<FICQuestRow>(ID, Result);
        if (Quest && Quest->OfferNPCID == NPCID && !Quest->IsAutoAccept && CanAccept(*Quest, World))
        {
            return 1;
        }
    }
    return 0;
}

FName UICQuestSubsystem::GetNPCObjectiveDialogue(FName NPCID) const
{
    if (!Definitions || !State || NPCID.IsNone()) return NAME_None;
    const FICWorldState World = State->ExportState();
    TArray<FName> Candidates;
    for (const auto& Entry : World.Quests)
    {
        const FICQuestState& Quest = Entry.Value;
        if (Quest.bAccepted && Quest.bStarted && !Quest.bCompleted && !Quest.bAbandoned)
            Candidates.Add(Entry.Key);
    }
    // Normally only one quest is started. Keep selection stable for restored data.
    Candidates.Sort([&World](FName A, FName B)
    {
        const double TimeA = World.Quests.FindChecked(A).AcceptedAtGameMinute;
        const double TimeB = World.Quests.FindChecked(B).AcceptedAtGameMinute;
        return TimeA == TimeB ? A.LexicalLess(B) : TimeA > TimeB;
    });
    for (FName QuestID : Candidates)
    {
        FICQuestRow Definition;
        const FICQuestState& Quest = World.Quests.FindChecked(QuestID);
        if (!Definitions->GetQuest(QuestID, Definition).bSuccess
            || AreObjectivesComplete(Definition, Quest, World)) continue;
        for (const FICQuestObjectiveGroup& Group : Definition.ObjectiveGroups)
        {
            if (IsObjectiveGroupComplete(Group, Quest, World)) continue;
            for (const FICQuestObjectiveDefinition& Objective : Group.Objectives)
            {
                if (Objective.Type != EICQuestObjectiveType::Talk
                    || Objective.Target.Type != EICDefinitionType::NPC || Objective.Target.ID != NPCID
                    || Objective.DialogueID.IsNone() || IsObjectiveComplete(Objective, Quest, World)) continue;
                FICDialogueRow Dialogue;
                if (Definitions->GetDialogue(Objective.DialogueID, Dialogue).bSuccess
                    && Dialogue.NPCID == NPCID && !Dialogue.EntryNodeID.IsNone()
                    && Dialogue.Nodes.ContainsByPredicate([&](const FICDialogueNode& Node)
                        { return Node.NodeID == Dialogue.EntryNodeID; }))
                    return Objective.DialogueID;
                UE_LOG(LogICWorldState, Warning,
                    TEXT("[Quest.Dialogue.Invalid] Quest=%s NPC=%s Dialogue=%s"),
                    *QuestID.ToString(), *NPCID.ToString(), *Objective.DialogueID.ToString());
            }
        }
    }
    return NAME_None;
}
