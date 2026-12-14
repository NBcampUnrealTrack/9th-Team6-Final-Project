// NPC 대사와 선택지를 화면에 표시합니다.
// 선택을 대화 시스템에 전달하고 다음 문장이나 다른 상호작용 화면으로 연결합니다.

#include "UI/Dialogue/ICNPCDialogueWidget.h"
#include "UI/Dialogue/ICStoryTextWidget.h"
#include "World/Warp/Settings/ICGameUserSettings.h"

#include "UI/Dialogue/ICDialogueEntryWidget.h"
#include "UI/Dialogue/ICNPCGiftWidget.h"
#include "UI/Dialogue/ICNPCVillagePaymentWidget.h"
#include "UI/Framework/ICText.h"
#include "UI/Life/ICLifeWidgets.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "NPC/Character/ICNPCBase.h"
#include "Life/Gacha/ICGachaMachine.h"
#include "Life/World/ICPlayerHouse.h"
#include "Character/Animation/ICFacialAnimationComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICTextLibrary.h"
#include "Quest/ICQuestSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieSceneSequencePlaybackSettings.h"
#include "World/Spawn/ICSpawnSubsystem.h"

static const FName DialogueQuestsEntry(TEXT("IC.Dialogue.Quests"));
static const FName DialogueRecruitEntry(TEXT("IC.Dialogue.Recruit"));
static const FName DialogueDismissEntry(TEXT("IC.Dialogue.Dismiss"));
static const FName DialogueTalkEntry(TEXT("IC.Dialogue.Talk"));
static const FName DialogueGiftEntry(TEXT("IC.Dialogue.Gift"));
static const FName DialogueTradeEntry(TEXT("IC.Dialogue.Trade"));
static const FName DialogueGachaEntry(TEXT("IC.Dialogue.Gacha"));
static const FName GachaHostID(TEXT("NPC_R01_007"));
static const FName DialogueGachaRule(TEXT("GAC_R01_BASIC_001"));
static const FName VillageHeadID(TEXT("NPC_R01_004"));
static const FName DialogueLoanEntry(TEXT("IC.Dialogue.VillageLoan"));
static const FName DialoguePlotEntry(TEXT("IC.Dialogue.VillagePlot"));
static const FName DialogueOptionsEntry(TEXT("IC.Dialogue.Options"));
static const FName DialogueAcceptEntry(TEXT("IC.Dialogue.Accept"));
static const FName DialogueTurnInEntry(TEXT("IC.Dialogue.TurnIn"));
static const FName DialogueNextEntry(TEXT("IC.Dialogue.Next"));
static const FName DialogueBackEntry(TEXT("IC.Dialogue.Back"));
static const FName DialogueCloseEntry(TEXT("IC.Dialogue.Close"));

void UICNPCDialogueWidget::NativeConstruct()
{
    Super::NativeConstruct();
    SetIsFocusable(true);
    BloomElapsed = 0.f;
    DialogueBloomMaterial = DialogueBloom ? DialogueBloom->GetDynamicMaterial() : nullptr;
    if (DialogueBloom)
    {
        DialogueBloom->SetRenderOpacity(DialogueBloomMaterial ? .04f : 0.f);
        if (DialogueBloomMaterial)
            DialogueBloomMaterial->SetScalarParameterValue(TEXT("Spread"), .70f);
    }
    BoundState = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    if (BoundState)
    {
        BoundState->OnCharacterChanged.AddUniqueDynamic(this, &ThisClass::CharacterChanged);
        BoundState->OnWorldRestored.AddUniqueDynamic(this, &ThisClass::RefreshAffinity);
    }
    RefreshAffinity();
}

void UICNPCDialogueWidget::OpenForNPC(AICNPCBase* InNPC)
{
    StopSpeaking();
    NPC = InNPC;
    if (!NPC || !GetGameInstance()) return;

    const FICNPCRow& Definition = NPC->GetNPCDefinition();
    if (auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>())
        State->RecordNPCConversation(Definition.ID);
    const FICTextLookupResult Name = UICTextLibrary::ResolveText(NPCStringTable, Definition.NameKey);
    SpeakerText->SetText(Name.bSuccess ? Name.Text : FText::FromName(Definition.ID));
    RefreshAffinity();

    SelectedQuestID=NAME_None;
    ShowInitialDialogue();
}

void UICNPCDialogueWidget::ShowInteractionOptions()
{
    if (bUpdatingOptions) return;
    TGuardValue<bool> Guard(bUpdatingOptions, true);
    bShowingInteractionOptions = true;
    bRecruitEntryShown = false;
    bDismissEntryShown = false;
    SelectedQuestID = NAME_None;
    ResetDialogue();
    ClearEntries();
    PositionEntries(false);
    if (!NPC) return;

    const auto Options = NPC->GetInteractionOptions();
    for (const auto& Option : Options)
        if (Option.Option == EICNPCInteractionOption::Recruit || Option.Option == EICNPCInteractionOption::Dismiss)
        {
            const bool Dismiss = Option.Option == EICNPCInteractionOption::Dismiss;
            AddEntry(Dismiss ? DialogueDismissEntry : DialogueRecruitEntry, Option.Label, Option.bEnabled);
            bDismissEntryShown = Dismiss;
            bRecruitEntryShown = !Dismiss;
        }
    if (!GetQuestEntries().IsEmpty()) AddEntry(DialogueQuestsEntry, ICText::Get(TEXT("Quest")));
    if (NPC->GetNPCDefinition().ID == VillageHeadID && BoundState)
    {
        const int32 Balance = UICQuestSubsystem::GetVillageLoanBalance(BoundState->ExportState());
        if (Balance > 0)
            AddEntry(DialogueLoanEntry, ICText::Get(TEXT("VillagePaymentLoan")));
        else if (const int32 Tier = BoundState->GetPlayerHouse().PlotTier; Tier < FICHouseBuildState::MaxPlotTier)
            AddEntry(DialoguePlotEntry, ICText::Get(Tier == 1 ? TEXT("VillagePlotFirstEntry") : TEXT("VillagePlotSecondEntry")));
    }
    if (NPC->GetNPCDefinition().ID == GachaHostID)
    {
        FICDefinitionResult Result;
        const auto* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
        if (Definitions && Definitions->Find<FICGachaMachineRow>(DialogueGachaRule, Result))
            AddEntry(DialogueGachaEntry, ICText::Get(TEXT("VillageGachaEntry")));
    }
    if(GetGameInstance())
    {auto* Definitions=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;for(FName ServiceID:NPC->GetNPCDefinition().ServiceIDs)if(const auto* Service=Definitions->Find<FICServiceRow>(ServiceID,R);Service&&Service->Type==EICServiceType::Shop){AddEntry(DialogueTradeEntry,ICText::Get(TEXT("NPC_ShopUse")));break;}}
    for (const FICNPCInteractionOption& Option : Options)
    {
        FName EntryID;
        switch (Option.Option)
        {
        case EICNPCInteractionOption::Gift: EntryID = DialogueGiftEntry; break;
        case EICNPCInteractionOption::End: EntryID = DialogueCloseEntry; break;
        default: continue;
        }
        AddEntry(EntryID, Option.Label, Option.bEnabled);
    }
}

void UICNPCDialogueWidget::ResetDialogue()
{
    StopTextStory();
    StopSpeaking();
    SelectedDialogueID = NAME_None;
    SelectedNodeID = NAME_None;
    DialogueEventID.Invalidate();
}

void UICNPCDialogueWidget::ShowInitialDialogue()
{
    if (!NPC || !GetGameInstance()) return;

    SelectedQuestID = NAME_None;
    ResetDialogue();
    const FICNPCRow& Definition = NPC->GetNPCDefinition();
    UICQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<UICQuestSubsystem>();
    const FName ObjectiveDialogueID = Quests ? Quests->GetNPCObjectiveDialogue(Definition.ID) : NAME_None;
    if (!ObjectiveDialogueID.IsNone() && TryShowNode(ObjectiveDialogueID)) return;
    UICDefinitionSubsystem* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    if (Quests && Definitions && BoundState)
    {
        const FName TrackedQuest = UICQuestSubsystem::GetTrackedQuestID(BoundState->ExportState());
        FICQuestRow Quest;
        if (!TrackedQuest.IsNone() && Definitions->GetQuest(TrackedQuest, Quest).bSuccess)
        {
            FName StoryID;
            if (Quest.TurnInNPCID == Definition.ID && Quests->AreQuestObjectivesReady(TrackedQuest))
                StoryID = Quest.ReadyDialogueID;
            else if (Quest.OfferNPCID == Definition.ID && (Quest.CompletionMode == EICQuestCompletionMode::SystemEvent
                || Quest.ActiveDialogueID != Quest.ReadyDialogueID))
                StoryID = Quest.ActiveDialogueID;
            if (!StoryID.IsNone())
            {
                SelectedQuestID = TrackedQuest;
                if (TryShowNode(StoryID)) return;
                SelectedQuestID = NAME_None;
                ResetDialogue();
            }
        }
    }
    ShowInteractionOptions();
    DialogueEventID = FGuid::NewGuid();
    SetSpokenLine(ICText::Get(TEXT("NPC_ShortGreeting")), Definition.ID, EICDialogueExpression::Smile, .28f);
    CompleteDialogue();
}

void UICNPCDialogueWidget::StopSpeaking()
{
    FTSTicker::RemoveTicker(DialogueFaceTicker);
    DialogueFaceTicker.Reset();
    for (const auto& FaceRef : DialogueFaces)
    {
        if (auto* Face = FaceRef.Get())
        {
            Face->StopDialogue();
            Face->ClearDialogueExpression();
        }
    }
    DialogueFaces.Reset();
    if (auto* Controller = Cast<AICPlayerController>(GetOwningPlayer()))
        Controller->FocusDialogueCameraOnPlayer(false);
}

void UICNPCDialogueWidget::SetSpokenLine(const FText& Line, FName SpeakerID, EICDialogueExpression Expression, float Strength)
{
    DialogueText->SetText(Line);
    const bool bPlayerLine = SpeakerID == UICWorldStateSubsystem::PlayerId();
    AICCharacterBase* Speaker = nullptr;
    if (bPlayerLine)
    {
        Speaker = Cast<AICCharacterBase>(GetOwningPlayerPawn());
    }
    else if (IsValid(NPC) && SpeakerID == NPC->GetNPCDefinition().ID)
    {
        Speaker = NPC;
    }
    else if (!SpeakerID.IsNone() && GetWorld())
    {
        if (auto* Spawns = GetWorld()->GetSubsystem<UICSpawnSubsystem>())
            Speaker = Spawns->FindCharacter(SpeakerID);
    }

    auto* SpeakerFace = IsValid(Speaker) ? Speaker->FacialAnimation.Get() : nullptr;
    for (const auto& FaceRef : DialogueFaces)
    {
        if (auto* Face = FaceRef.Get(); Face && Face != SpeakerFace)
        {
            Face->StopDialogue();
            Face->SetDialogueExpression(EICDialogueExpression::Neutral, 0.f);
        }
    }
    if (SpeakerFace)
    {
        DialogueFaces.AddUnique(TWeakObjectPtr<UICFacialAnimationComponent>(SpeakerFace));
        SpeakerFace->PlayDialogueLine(Line, SpeakerID);
        SpeakerFace->SetDialogueExpression(Expression, Strength);
        if (!DialogueFaceTicker.IsValid())
        {
            // Streamed characters can miss component ticks during dialogue.
            DialogueFaceTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float DeltaSeconds)
            {
                if (const auto* World = GetWorld(); World && !World->IsPaused())
                {
                    for (const auto& FaceRef : DialogueFaces)
                        if (auto* Face = FaceRef.Get()) Face->AdvanceDialogueFace(DeltaSeconds, true);
                }
                return true;
            }));
        }
    }
    if (auto* Controller = Cast<AICPlayerController>(GetOwningPlayer()))
        Controller->FocusDialogueCameraOnPlayer(bPlayerLine);
}

void UICNPCDialogueWidget::NativeDestruct()
{
    StopTextStory();
    StopCinematic();
    StopSpeaking();
    if(GiftPicker)
    {
        auto* Closing=GiftPicker.Get();GiftPicker=nullptr;
        Closing->OnClosed.RemoveDynamic(this,&ThisClass::GiftPickerClosed);Closing->ClosePicker();
    }
    if (VillagePaymentPopup)
    {
        auto* Closing = VillagePaymentPopup.Get();
        VillagePaymentPopup = nullptr;
        Closing->OnClosed.RemoveDynamic(this, &ThisClass::VillagePaymentClosed);
        if (auto* Local = GetOwningLocalPlayer()) Local->GetSubsystem<UICUIManagerSubsystem>()->CloseScreen(Closing);
        else Closing->RemoveFromParent();
    }
    if (BoundState)
    {
        BoundState->OnCharacterChanged.RemoveDynamic(this, &ThisClass::CharacterChanged);
        BoundState->OnWorldRestored.RemoveDynamic(this, &ThisClass::RefreshAffinity);
        BoundState = nullptr;
    }
    if (NPC) NPC->EndInteraction();
    NPC = nullptr;
    if (AICPlayerController* Controller = Cast<AICPlayerController>(GetOwningPlayer()))
    {
        Controller->bInDialogue = false;
    }
    Super::NativeDestruct();
}

void UICNPCDialogueWidget::CharacterChanged(FName CharacterID)
{
    if (IsValid(NPC) && NPC->GetNPCDefinition().ID == CharacterID) RefreshAffinity();
}

void UICNPCDialogueWidget::RefreshAffinity()
{
    auto* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    const auto* Character = State && IsValid(NPC) ? State->GetStoredCharacter(NPC->GetNPCDefinition().ID) : nullptr;
    if (AffinityBar)
        AffinityBar->SetPercent(FMath::Clamp((Character ? Character->Affinity : 0) / 500.f, 0.f, 1.f));
    if (bShowingInteractionOptions && !bUpdatingOptions && IsValid(NPC)
        && (bRecruitEntryShown != NPC->CanRecruit() || bDismissEntryShown != NPC->CanDismiss()))
        ShowInteractionOptions();
}

void UICNPCDialogueWidget::AddEntry(FName EntryID, const FText& Label, bool IsEnabled)
{
    TSubclassOf<UICDialogueEntryWidget> WidgetClass = EntryWidgetClass;
    if (bShowingInteractionOptions && UICDialogueEntryWidget::IsServiceEntry(EntryID))
    {
        static const TSoftClassPtr<UICDialogueEntryWidget> DefaultService(FSoftObjectPath(
            TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_DialogueEntryService.WBP_IC_DialogueEntryService_C")));
        WidgetClass = (ServiceEntryWidgetClass.IsNull() ? DefaultService : ServiceEntryWidgetClass).LoadSynchronous();
    }
    if (!ensure(WidgetClass)) return;
    UICDialogueEntryWidget* Entry = CreateWidget<UICDialogueEntryWidget>(GetOwningPlayer(), WidgetClass);
    if (!Entry) return;
    Entry->SetEntry(EntryID, Label, IsEnabled, bShowingInteractionOptions);
    Entry->OnEntryPressed.AddUniqueDynamic(this, &ThisClass::HandleEntry);
    Entry->OnEntryFocused.AddUniqueDynamic(this, &ThisClass::HandleEntryFocused);
    auto* EntrySlot = Entries->AddChildToVerticalBox(Entry);
    if (bShowingInteractionOptions && EntryID == DialogueGiftEntry)
        EntrySlot->SetPadding(FMargin(0, 0, 0, 4));
    const bool bLeaveUnselected=bShowingInteractionOptions && (EntryID==DialogueGiftEntry || EntryID==DialogueCloseEntry);
    if(!bLeaveUnselected&&!SelectedEntry.IsValid()&&Entry->CanSelectEntry())SelectEntry(Entry);
}

void UICNPCDialogueWidget::PositionEntries(bool bBottomAction)
{
    auto* Actions = Cast<USizeBox>(GetWidgetFromName(TEXT("DialogueActions")));
    auto* Placement = Actions ? Cast<UCanvasPanelSlot>(Actions->Slot) : nullptr;
    if (!Placement) return;
    if (bShowingInteractionOptions)
    {
        Actions->SetWidthOverride(404);
        Placement->SetAnchors(FAnchors(.963f, .184f));
        Placement->SetAlignment(FVector2D(1, 0));
        return;
    }
    Actions->SetWidthOverride(bBottomAction ? 148 : 250);
    Placement->SetAnchors(FAnchors(.972f, bBottomAction ? .967f : .36f));
    Placement->SetAlignment(FVector2D(1, bBottomAction ? 1 : 0));
}

void UICNPCDialogueWidget::ShowGiftPicker()
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if(GiftPicker||VillagePaymentPopup||!IsValid(NPC)||!PC||!GetOwningLocalPlayer())return;
    auto* Class=LoadClass<UICNPCGiftWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCGiftPicker.WBP_IC_NPCGiftPicker_C"));
    GiftPicker=Class?CreateWidget<UICNPCGiftWidget>(PC,Class):nullptr;
    if(!GiftPicker)return;
    StopSpeaking();
    GiftPicker->OnClosed.AddUniqueDynamic(this,&ThisClass::GiftPickerClosed);
    if(!GetOwningLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>()->OpenScreen(GiftPicker,true,200))
    {GiftPicker->OnClosed.RemoveDynamic(this,&ThisClass::GiftPickerClosed);GiftPicker=nullptr;}
    else
    {
        GiftPicker->OpenForNPC(NPC);
        SetInteractionPopupBackdrop(true);
    }
}

void UICNPCDialogueWidget::ShowVillagePayment(bool bRepayLoan)
{
    auto* Player = GetOwningPlayer();
    auto* Local = GetOwningLocalPlayer();
    if (VillagePaymentPopup || GiftPicker || !Player || !Local || !BoundState) return;
    auto* Class = LoadClass<UICNPCVillagePaymentWidget>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCVillagePayment.WBP_IC_NPCVillagePayment_C"));
    if (!Class) return;
    VillagePaymentPopup = CreateWidget<UICNPCVillagePaymentWidget>(Player, Class);
    if (!VillagePaymentPopup) return;
    VillagePaymentPopup->Configure(bRepayLoan, BoundState->GetPlayerHouse().PlotTier);
    VillagePaymentPopup->OnClosed.AddUniqueDynamic(this, &ThisClass::VillagePaymentClosed);
    if (!Local->GetSubsystem<UICUIManagerSubsystem>()->OpenScreen(VillagePaymentPopup, true, 200))
    {
        VillagePaymentPopup->OnClosed.RemoveDynamic(this, &ThisClass::VillagePaymentClosed);
        VillagePaymentPopup = nullptr;
        return;
    }
    StopSpeaking();
    SetInteractionPopupBackdrop(true);
    VillagePaymentPopup->FocusCancel();
}

void UICNPCDialogueWidget::VillagePaymentClosed(const FText& Message)
{
    if (!VillagePaymentPopup) return;
    auto* Closed = VillagePaymentPopup.Get();
    VillagePaymentPopup = nullptr;
    Closed->OnClosed.RemoveDynamic(this, &ThisClass::VillagePaymentClosed);
    if (auto* Local = GetOwningLocalPlayer()) Local->GetSubsystem<UICUIManagerSubsystem>()->CloseScreen(Closed);
    else Closed->RemoveFromParent();
    SetInteractionPopupBackdrop(false);
    if (IsValid(NPC))
    {
        ShowInteractionOptions();
        if (!Message.IsEmpty()) DialogueText->SetText(Message);
    }
}

void UICNPCDialogueWidget::SetInteractionPopupBackdrop(bool bActive)
{
    Entries->SetVisibility(bActive ? ESlateVisibility::Hidden : ESlateVisibility::SelfHitTestInvisible);
    SpeakerText->SetVisibility(bActive ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
    if (auto* Affinity = GetWidgetFromName(TEXT("DialogueAffinity")))
        Affinity->SetVisibility(bActive ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
}

void UICNPCDialogueWidget::GiftPickerClosed(const FText& Message)
{
    if(GiftPicker)GiftPicker->OnClosed.RemoveDynamic(this,&ThisClass::GiftPickerClosed);
    GiftPicker=nullptr;
    SetInteractionPopupBackdrop(false);
    if(!IsValid(NPC))return;
    ShowInteractionOptions();
    if(!Message.IsEmpty())DialogueText->SetText(Message);
}

void UICNPCDialogueWidget::ClearEntries()
{
    SelectedEntry.Reset();bEntryFocusPending=false;
    if(Entries)
    {
        // Slate can deliver delayed focus events after a row has been removed.
        for(auto* Child:Entries->GetAllChildren())
            if(auto* Entry=Cast<UICDialogueEntryWidget>(Child))
            {
                Entry->OnEntryFocused.RemoveDynamic(this,&ThisClass::HandleEntryFocused);
                Entry->OnEntryPressed.RemoveDynamic(this,&ThisClass::HandleEntry);
            }
        Entries->ClearChildren();
    }
}

void UICNPCDialogueWidget::SelectEntry(UICDialogueEntryWidget* Entry, bool RequestFocus, bool bUserNavigated)
{
    if(!Entry||Entry->GetParent()!=Entries||!Entry->CanSelectEntry())return;
    SelectedEntry=Entry;
    for(auto* Child:Entries->GetAllChildren())
        if(auto* Option=Cast<UICDialogueEntryWidget>(Child))Option->SetSelected(Option==Entry, bUserNavigated);
    bEntryFocusPending=RequestFocus;
}

void UICNPCDialogueWidget::HandleEntryFocused(FName EntryID)
{
    for(auto* Child:Entries->GetAllChildren())
        if(auto* Entry=Cast<UICDialogueEntryWidget>(Child);Entry&&Entry->GetEntryID()==EntryID)
        {SelectEntry(Entry,false);return;}
}

void UICNPCDialogueWidget::MoveSelection(int32 Direction)
{
    TArray<UICDialogueEntryWidget*> Options;
    for(auto* Child:Entries->GetAllChildren())
        if(auto* Entry=Cast<UICDialogueEntryWidget>(Child);Entry&&Entry->CanSelectEntry())Options.Add(Entry);
    if(Options.IsEmpty())return;
    const int32 Current=Options.IndexOfByKey(SelectedEntry.Get());
    const int32 Next=Current==INDEX_NONE?0:(Current+Direction+Options.Num())%Options.Num();
    SelectEntry(Options[Next], /*RequestFocus=*/true, /*bUserNavigated=*/true);
}

void UICNPCDialogueWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    if (DialogueBloomMaterial && !bCinematicPending)
    {
        constexpr float SpreadInSeconds = 1.2f;
        constexpr float DriftPeriodSeconds = 6.5f;
        BloomElapsed += DeltaSeconds;
        const float Progress = FMath::Clamp(BloomElapsed / SpreadInSeconds, 0.f, 1.f);
        const float Spread = FMath::InterpEaseOut(.70f, 1.f, Progress, 2.f);
        const float DriftTime = FMath::Max(0.f, BloomElapsed - SpreadInSeconds);
        const float Drift = .045f * FMath::Sin(DriftTime * UE_TWO_PI / DriftPeriodSeconds);
        DialogueBloomMaterial->SetScalarParameterValue(TEXT("Spread"), Spread + Drift);
        DialogueBloom->SetRenderOpacity(FMath::Lerp(.04f, .20f, Progress));
    }
    if(GiftPicker||VillagePaymentPopup||StoryTextScreen)return;
    // New choices join Slate after they are built. Focus them once their path exists.
    if(bEntryFocusPending&&SelectedEntry.IsValid())
    {
        auto* Entry=SelectedEntry.Get();Entry->FocusEntry();
        bEntryFocusPending=!Entry->HasEntryFocus();
    }
}

void UICNPCDialogueWidget::ShowQuestList()
{
    bShowingInteractionOptions = false;
    SelectedQuestID = NAME_None;
    ResetDialogue();
    ClearEntries();
    PositionEntries(false);
    DialogueText->SetText(QuestPromptText);
    if (!NPC || !GetGameInstance()) return;

    for (const auto& Entry : GetQuestEntries()) AddEntry(Entry.Key, Entry.Value);
    AddEntry(DialogueOptionsEntry, BackText);
    AddEntry(DialogueCloseEntry, CloseText);
}

TArray<TPair<FName, FText>> UICNPCDialogueWidget::GetQuestEntries() const
{
    TArray<TPair<FName, FText>> EntriesForNPC;
    if (!NPC || !GetGameInstance()) return EntriesForNPC;

    UICDefinitionSubsystem* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    UICQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<UICQuestSubsystem>();
    UICWorldStateSubsystem* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    TArray<FName> QuestIDs;
    if (Definitions && Quests && State
        && Definitions->GetDefinitionIDs(EICDefinitionType::Quest, QuestIDs).bSuccess)
    {
        const FICWorldState World = State->ExportState();
        for (const FName QuestID : QuestIDs)
        {
            FICQuestRow Quest;
            if (!Definitions->GetQuest(QuestID, Quest).bSuccess
                || (Quest.OfferNPCID != NPC->GetNPCDefinition().ID
                    && Quest.TurnInNPCID != NPC->GetNPCDefinition().ID)) continue;

            const FICQuestState* Progress = World.Quests.Find(QuestID);
            const bool IsActive = Progress && Progress->bAccepted && !Progress->bCompleted && !Progress->bAbandoned;
            const bool IsOfferable = Quest.OfferNPCID == NPC->GetNPCDefinition().ID
                && Quests->CanOfferQuest(QuestID);
            if (!IsActive && !IsOfferable) continue;

            const bool IsReady = IsActive && Quest.TurnInNPCID == NPC->GetNPCDefinition().ID
                && Quests->AreQuestObjectivesReady(QuestID);
            const bool HasActiveStory = IsActive && Progress->bStarted && Quest.QuestType == EICQuestType::Main
                && Quest.OfferNPCID == NPC->GetNPCDefinition().ID && !Quest.ActiveDialogueID.IsNone()
                && (Quest.CompletionMode == EICQuestCompletionMode::SystemEvent || Quest.ActiveDialogueID != Quest.ReadyDialogueID);
            if (!IsOfferable && !IsReady && !HasActiveStory) continue;
            const FText& Status = IsReady ? ReadyStatusText : IsActive ? ActiveStatusText
                : OfferStatusText;
            const FICTextLookupResult Name = UICTextLibrary::ResolveQuestText(Quest.NameKey,QuestStringTable);
            EntriesForNPC.Emplace(QuestID, FText::Format(QuestEntryFormatText, Status,
                Name.bSuccess ? Name.Text : FText::FromName(QuestID)));
        }
    }
    return EntriesForNPC;
}

void UICNPCDialogueWidget::ShowQuest(FName QuestID)
{
    bShowingInteractionOptions = false;
    if (!NPC || !GetGameInstance()) return;
    UICDefinitionSubsystem* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    UICQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<UICQuestSubsystem>();
    UICWorldStateSubsystem* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    FICQuestRow Quest;
    if (!Definitions || !Quests || !State || !Definitions->GetQuest(QuestID, Quest).bSuccess)
    {
        ShowQuestList();
        return;
    }

    SelectedQuestID = QuestID;
    const FICWorldState World = State->ExportState();
    const FICQuestState* Progress = World.Quests.Find(QuestID);
    const bool IsActive = Progress && Progress->bAccepted && !Progress->bCompleted;
    FName DialogueID;
    if (IsActive)
    {
        DialogueID = Quest.TurnInNPCID == NPC->GetNPCDefinition().ID
            && Quests->AreQuestObjectivesReady(QuestID)
            ? Quest.ReadyDialogueID : Quest.ActiveDialogueID;
    }
    else if (Quests->CanOfferQuest(QuestID)) DialogueID = Quest.OfferDialogueID;
    else
    {
        ShowQuestList();
        return;
    }

    if (DialogueID.IsNone())
    {
        ResetDialogue();
        ClearEntries();
        const FICTextLookupResult Description = UICTextLibrary::ResolveQuestText(Quest.DescriptionKey,QuestStringTable);
        DialogueText->SetText(Description.bSuccess ? Description.Text : FText::FromName(QuestID));
        if (IsActive)
        {
            if (Quest.TurnInNPCID == NPC->GetNPCDefinition().ID && Quests->AreQuestObjectivesReady(QuestID))
            {
                AddEntry(DialogueTurnInEntry, TurnInText);
            }
        }
        else
        {
            AddEntry(DialogueAcceptEntry, AcceptText);
        }
        AddEntry(DialogueBackEntry, BackText);
        AddEntry(DialogueCloseEntry, CloseText);
        return;
    }
    ShowNode(DialogueID);
}

void UICNPCDialogueWidget::ShowNode(FName DialogueID, FName NodeID)
{
    if (TryShowNode(DialogueID, NodeID)) return;
    ResetDialogue();
    if (SelectedQuestID.IsNone()) ShowInteractionOptions();
    else ShowQuestList();
}

bool UICNPCDialogueWidget::TryShowNode(FName DialogueID, FName NodeID)
{
    if (!NPC || !GetGameInstance() || DialogueID.IsNone()) return false;
    UICDefinitionSubsystem* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    FICDialogueRow Dialogue;
    if (!Definitions || !Definitions->GetDialogue(DialogueID, Dialogue).bSuccess
        || Dialogue.NPCID != NPC->GetNPCDefinition().ID)
    {
        return false;
    }

    const FName CurrentNodeID = NodeID.IsNone() ? Dialogue.EntryNodeID : NodeID;
    if (!Dialogue.bFullScreenText && NodeID.IsNone() && !Dialogue.OpeningCinematic.IsNull() && FinishedCinematicDialogueID != DialogueID)
    {
        if (bCinematicPending) return true;
        ULevelSequence* Sequence = Dialogue.OpeningCinematic.LoadSynchronous();
        if (!Sequence) return false;
        auto* Spawns = GetWorld()->GetSubsystem<UICSpawnSubsystem>();
        TMap<FName, AActor*> Bindings;
        for (const auto& Binding : Dialogue.CinematicNPCBindings)
        {
            AActor* Actor = Binding.Value == UICWorldStateSubsystem::PlayerId() ? GetOwningPlayerPawn()
                : (Spawns ? Spawns->FindCharacter(Binding.Value) : nullptr);
            if (!IsValid(Actor)) return false; // Do not silently skip missing cast.
            Bindings.Add(Binding.Key, Actor);
        }
        FMovieSceneSequencePlaybackSettings Settings;
        Settings.bDisableMovementInput = true;
        Settings.bDisableLookAtInput = true;
        Settings.FinishCompletionStateOverride = EMovieSceneCompletionModeOverride::ForceRestoreState;
        ALevelSequenceActor* SequenceActor = nullptr;
        CinematicPlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(), Sequence, Settings, SequenceActor);
        CinematicActor = SequenceActor;
        if (!CinematicPlayer || !CinematicActor) { StopCinematic(); return false; }
        for (const auto& Binding : Bindings) CinematicActor->SetBindingByTag(Binding.Key, {Binding.Value}, false);
        PendingCinematicDialogueID = DialogueID;
        DialogueEventID.Invalidate();
        bCinematicPending = true;
        SetRenderOpacity(0.f);
        ClearEntries();
        if (auto* Controller = Cast<AICPlayerController>(GetOwningPlayer())) Controller->SetDialogueCinematicActive(true);
        CinematicPlayer->OnFinished.AddUniqueDynamic(this, &ThisClass::CinematicFinished);
        CinematicPlayer->Play();
        return true;
    }
    const FICDialogueNode* Node = Dialogue.Nodes.FindByPredicate(
        [CurrentNodeID](const FICDialogueNode& Candidate) { return Candidate.NodeID == CurrentNodeID; });
    if (!Node)
    {
        return false;
    }
    const FICTextLookupResult Line = UICTextLibrary::ResolveText(DialogueStringTable, Node->TextKey);
    if (!Line.bSuccess)
    {
        return false;
    }

    bShowingInteractionOptions = false;
    SelectedDialogueID = DialogueID;
    if (NodeID.IsNone())
    {
        DialogueEventID = FGuid::NewGuid();
    }
    SelectedNodeID = CurrentNodeID;
    SetSpokenLine(Line.Text, Node->SpeakerNPCID, Node->Expression, Node->ExpressionStrength);
    ClearEntries();
    PositionEntries(Node->Choices.IsEmpty());
    const FText AdvanceText = ICText::Get(TEXT("NPC_AdvanceDialogue"));
    for (const FICDialogueChoice& Choice : Node->Choices)
    {
        const FICTextLookupResult Label = UICTextLibrary::ResolveText(DialogueStringTable, Choice.TextKey);
        if (Label.bSuccess) AddEntry(Choice.ChoiceID, Label.Text);
    }
    if (!Node->NextNodeID.IsNone()) AddEntry(DialogueNextEntry, AdvanceText);

    if (Node->NextNodeID.IsNone() && Node->Choices.IsEmpty())
    {
        FName FinishEntry = DialogueOptionsEntry;
        FText FinishText = AdvanceText;
        UICQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<UICQuestSubsystem>();
        FICQuestRow Quest;
        if (!SelectedQuestID.IsNone() && Quests && Definitions->GetQuest(SelectedQuestID, Quest).bSuccess)
        {
            if (Quests->CanOfferQuest(SelectedQuestID))
            {
                FinishEntry = DialogueAcceptEntry;
                FinishText = AcceptText;
            }
            else if (Quest.TurnInNPCID == NPC->GetNPCDefinition().ID
                && Quests->AreQuestObjectivesReady(SelectedQuestID))
            {
                FinishEntry = DialogueTurnInEntry;
            }
        }
        AddEntry(FinishEntry, FinishText);
    }
    if (Dialogue.bFullScreenText)
    {
        if (!StoryTextScreen)
        {
            auto* StoryClass=LoadClass<UICStoryTextWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_StoryText.WBP_IC_StoryText_C"));
            StoryTextScreen=StoryClass?CreateWidget<UICStoryTextWidget>(GetOwningPlayer(),StoryClass):nullptr;
            if (!StoryTextScreen) return false;
            if (!StoryTextScreen->AddToPlayerScreen(9000))
            {
                StoryTextScreen = nullptr;
                return false;
            }
            StoryTextScreen->OnAdvance.AddUniqueDynamic(this,&ThisClass::AdvanceTextStory);
            StoryTextScreen->OnAbort.AddUniqueDynamic(this,&ThisClass::AbortTextStory);
        }
        const auto Title=UICTextLibrary::ResolveText(NPCStringTable,Dialogue.NameKey);
        FText Speaker=SpeakerText->GetText();
        if(Node->SpeakerNPCID==UICWorldStateSubsystem::PlayerId())
        {
            if(auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>())Speaker=FText::FromString(State->ExportState().PlayerName);
        }
        else if(!Node->SpeakerNPCID.IsNone())
        {
            FICNPCRow SpeakingNPC;
            if(Definitions->GetNPC(Node->SpeakerNPCID,SpeakingNPC).bSuccess)
            {const auto Name=UICTextLibrary::ResolveText(NPCStringTable,SpeakingNPC.NameKey);if(Name.bSuccess)Speaker=Name.Text;}
        }
        StoryAdvanceEntry=SelectedEntry.IsValid()?SelectedEntry->GetEntryID():DialogueOptionsEntry;
        const FText Label=SelectedEntry.IsValid()?SelectedEntry->GetEntryText():NextText;
        const int32 Page=Dialogue.Nodes.IndexOfByPredicate([Node](const FICDialogueNode& Candidate){return Candidate.NodeID==Node->NodeID;})+1;
        SetRenderOpacity(0.f);bEntryFocusPending=false;
        StoryTextScreen->Present(Title.bSuccess?Title.Text:FText::GetEmpty(),Speaker,Line.Text,Label,Page,Dialogue.Nodes.Num());
    }
    else StopTextStory();
    return true;
}

void UICNPCDialogueWidget::HandleEntry(FName EntryID)
{
    if (bCinematicPending || GiftPicker || VillagePaymentPopup) return;
    if ((EntryID == DialogueLoanEntry || EntryID == DialoguePlotEntry) && NPC && NPC->GetNPCDefinition().ID == VillageHeadID)
    {
        ShowVillagePayment(EntryID == DialogueLoanEntry);
        return;
    }
    if (EntryID == DialogueGachaEntry && NPC && NPC->GetNPCDefinition().ID == GachaHostID)
    {
        if (auto* Player = Cast<AICPlayerController>(GetOwningPlayer()))
        {
            AICGachaMachine::DrawForPlayer(*Player, DialogueGachaRule, NPC->GetActorLocation());
            ShowInteractionOptions();
            DialogueText->SetText(Player->NoticeDisplayText);
        }
        return;
    }
    if(EntryID==DialogueTradeEntry&&NPC)
    {auto* Definitions=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;for(FName ServiceID:NPC->GetNPCDefinition().ServiceIDs)if(const auto* Service=Definitions->Find<FICServiceRow>(ServiceID,R);Service&&Service->Type==EICServiceType::Shop){UICShopWidget::Open(Cast<AICPlayerController>(GetOwningPlayer()),ServiceID);return;}}
    if (EntryID == DialogueDismissEntry)
    {
        auto* Controller = Cast<AICPlayerController>(GetOwningPlayer());
        if (IsValid(NPC) && NPC->TryDismiss(Controller)) CloseDialogue();
        else ShowInteractionOptions();
        return;
    }
    if (EntryID == DialogueRecruitEntry)
    {
        auto* Controller = Cast<AICPlayerController>(GetOwningPlayer());
        if (IsValid(NPC) && NPC->TryRecruit(Controller)) CloseDialogue();
        else
        {
            ShowInteractionOptions();
            if (Controller) DialogueText->SetText(Controller->NoticeDisplayText);
        }
        return;
    }
    if(EntryID==DialogueGiftEntry)
    {
        ShowGiftPicker();return;
    }
    if (EntryID == DialogueCloseEntry || EntryID == DialogueOptionsEntry
        || EntryID == DialogueQuestsEntry || EntryID == DialogueBackEntry)
    {
        CompleteDialogue();
    }
    if (EntryID == DialogueCloseEntry) { CloseDialogue(); return; }
    if (EntryID == DialogueTalkEntry) { ShowInitialDialogue(); return; }
    if (EntryID == DialogueOptionsEntry)
    {
        if (SelectedDialogueID.IsNone()) DialogueText->SetText(ICText::Get(TEXT("NPC_ShortGreeting")));
        ShowInteractionOptions();
        return;
    }
    if (EntryID == DialogueQuestsEntry || EntryID == DialogueBackEntry) { ShowQuestList(); return; }
    if (!NPC || !GetGameInstance()) return;

    UICDefinitionSubsystem* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    UICQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<UICQuestSubsystem>();
    if (EntryID == DialogueAcceptEntry || EntryID == DialogueTurnInEntry)
    {
        const FName NPCID = NPC->GetNPCDefinition().ID;
        const bool bTaking = EntryID == DialogueAcceptEntry;
        if (Quests && (bTaking ? Quests->AcceptQuestFromNPC(SelectedQuestID, NPCID)
            : Quests->TurnInQuest(SelectedQuestID, NPCID)))
        {
            FICQuestRow Definition;
            if (Definitions && Definitions->GetQuest(SelectedQuestID, Definition).bSuccess && !Definition.TradeCargo.IsNull())
                if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()))
                    PC->ShowLocalized(ICText::Get(bTaking ? TEXT("Trade_PickedUp") : TEXT("Trade_Delivered")));
            ShowInteractionOptions();
        }
        return;
    }

    FICQuestRow Quest;
    if (Definitions && Definitions->GetQuest(EntryID, Quest).bSuccess
        && (Quest.OfferNPCID == NPC->GetNPCDefinition().ID
            || Quest.TurnInNPCID == NPC->GetNPCDefinition().ID))
    {
        ShowQuest(EntryID);
        return;
    }

    FICDialogueRow Dialogue;
    if (!Definitions || !Definitions->GetDialogue(SelectedDialogueID, Dialogue).bSuccess) return;
    const FICDialogueNode* Node = Dialogue.Nodes.FindByPredicate(
        [this](const FICDialogueNode& Candidate) { return Candidate.NodeID == SelectedNodeID; });
    if (!Node) return;
    if (EntryID == DialogueNextEntry) { ShowNode(SelectedDialogueID, Node->NextNodeID); return; }
    const FICDialogueChoice* Choice = Node->Choices.FindByPredicate(
        [EntryID](const FICDialogueChoice& Candidate) { return Candidate.ChoiceID == EntryID; });
    if (Choice)
    {
        if (Choice->NextNodeID.IsNone())
        {
            CompleteDialogue(true);
            ShowInteractionOptions();
        }
        else ShowNode(SelectedDialogueID, Choice->NextNodeID);
    }
}

void UICNPCDialogueWidget::CompleteDialogue(bool IsTerminalChoice)
{
    if (bCinematicPending) return;
    if (!NPC || !GetGameInstance() || !DialogueEventID.IsValid()) return;
    UICQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<UICQuestSubsystem>();
    if (!Quests) return;
    if (!SelectedDialogueID.IsNone())
    {
        UICDefinitionSubsystem* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
        FICDialogueRow Dialogue;
        if (!Definitions || !Definitions->GetDialogue(SelectedDialogueID, Dialogue).bSuccess) return;
        const FICDialogueNode* Node = Dialogue.Nodes.FindByPredicate(
            [this](const FICDialogueNode& Candidate) { return Candidate.NodeID == SelectedNodeID; });
        if (!Node || (!IsTerminalChoice && (!Node->NextNodeID.IsNone() || !Node->Choices.IsEmpty()))) return;
    }
    // Invalidate before notifying gameplay: quest completion may trigger UI callbacks.
    const FGuid EventID = DialogueEventID;
    DialogueEventID.Invalidate();
    Quests->ReportObjectiveEvent(EICQuestObjectiveType::Talk, NPC->GetNPCDefinition().ID,
        1, EventID, EICLifeActivity::Gathering, NAME_None, SelectedDialogueID);
}

void UICNPCDialogueWidget::CloseDialogue()
{
    StopTextStory();
    StopCinematic();
    StopSpeaking();
    if (AICPlayerController* Controller = Cast<AICPlayerController>(GetOwningPlayer()))
    {
        Controller->SetMenu(TEXT(""));
    }
    else RemoveFromParent();
}

FReply UICNPCDialogueWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
    if (VillagePaymentPopup) return FReply::Handled();
    const FKey Key=KeyEvent.GetKey();
    if (bCinematicPending)
    {
        // Escape aborts instead of completing the reunion. It can be retried.
        if (Key == EKeys::Escape || UICGameUserSettings::IsGamepadBackKey(Key)) CloseDialogue();
        return FReply::Handled();
    }
    if(Key==EKeys::W||Key==EKeys::Up||Key==EKeys::Gamepad_DPad_Up)
    {MoveSelection(-1);return FReply::Handled();}
    if(Key==EKeys::S||Key==EKeys::Down||Key==EKeys::Gamepad_DPad_Down)
    {MoveSelection(1);return FReply::Handled();}
    if((Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)||Key==EKeys::Virtual_Gamepad_Accept.GetVirtualKey()||UICGameUserSettings::IsGamepadAcceptKey(Key))
    {
        if(!KeyEvent.IsRepeat())
        {
            if(!SelectedEntry.IsValid()||!SelectedEntry->CanSelectEntry())MoveSelection(1);
            if(SelectedEntry.IsValid())SelectedEntry->ActivateEntry();
        }
        return FReply::Handled();
    }
    if (Key == EKeys::Escape || UICGameUserSettings::IsGamepadBackKey(Key))
    {
        CloseDialogue();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry, KeyEvent);
}
FReply UICNPCDialogueWidget::NativeOnKeyUp(const FGeometry& Geometry,const FKeyEvent& KeyEvent)
{
    return Super::NativeOnKeyUp(Geometry,KeyEvent);
}

void UICNPCDialogueWidget::StopCinematic()
{
    const bool bHadCinematic=CinematicPlayer||CinematicActor||bCinematicPending;
    if (CinematicPlayer)
    {
        CinematicPlayer->OnFinished.RemoveDynamic(this, &ThisClass::CinematicFinished);
        CinematicPlayer->Stop();
    }
    if (CinematicActor) CinematicActor->Destroy();
    CinematicPlayer = nullptr;
    CinematicActor = nullptr;
    bCinematicPending = false;
    PendingCinematicDialogueID = NAME_None;
    SetRenderOpacity(1.f);
    if (bHadCinematic)
        if (auto* Controller = Cast<AICPlayerController>(GetOwningPlayer())) Controller->SetDialogueCinematicActive(false);
}

void UICNPCDialogueWidget::StopTextStory()
{
    if(StoryTextScreen)
    {
        StoryTextScreen->OnAdvance.RemoveDynamic(this,&ThisClass::AdvanceTextStory);
        StoryTextScreen->OnAbort.RemoveDynamic(this,&ThisClass::AbortTextStory);
        StoryTextScreen->RemoveFromParent();StoryTextScreen=nullptr;
    }
    StoryAdvanceEntry=NAME_None;SetRenderOpacity(1.f);
}
void UICNPCDialogueWidget::AdvanceTextStory()
{
    if(StoryTextScreen&&!StoryAdvanceEntry.IsNone())HandleEntry(StoryAdvanceEntry);
}
void UICNPCDialogueWidget::AbortTextStory(){CloseDialogue();}

void UICNPCDialogueWidget::CinematicFinished()
{
    const FName DialogueID = PendingCinematicDialogueID;
    FinishedCinematicDialogueID = DialogueID;
    StopCinematic();
    ShowNode(DialogueID);
}
