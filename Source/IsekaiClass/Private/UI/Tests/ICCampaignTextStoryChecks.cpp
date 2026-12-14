// 캠페인 스토리에서 쓰는 문구가 데이터와 화면에 잘 연결되는지 확인합니다.
// 퀘스트와 대화에서 필요한 문구 키나 서식이 누락됐는지 검사합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "UI/Dialogue/ICNPCDialogueWidget.h"
#include "UI/Dialogue/ICStoryTextWidget.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/World/ICNPCStoryGate.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Quest/ICQuestSubsystem.h"
#include "Quest/ICFinalTrial.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Time/ICTimeSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Components/TextBlock.h"
#include "UI/Framework/ICText.h"
#include "Widgets/SOverlay.h"
#include "Slate/SGameLayerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCampaignTextStoryCheck,"IC.Campaign.FullscreenEndingAndReunion",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCampaignTextStoryCheck::RunTest(const FString&)
{
    for(const FName QuestID:{FName(TEXT("QST_SIDE_EPILOGUE_05"))})
    {
        auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
        auto& Context=*GEngine->GetWorldContextFromWorld(World);
        auto* Viewport=NewObject<UGameViewportClient>(GEngine);Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);
        const auto Layers = SNew(SGameLayerManager);
        Viewport->SetGameLayerManager(Layers);
        const auto Overlay=SNew(SOverlay);Viewport->SetViewportOverlayWidget(nullptr,Overlay);
        World->InitializeActorsForPlay(FURL(),false);
        auto* PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
        auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
        auto* Q=GI->GetSubsystem<UICQuestSubsystem>();Q->ConfigureServices(D,State,GI->GetSubsystem<UICTimeSubsystem>());
        FICQuestRow Quest;TestTrue(TEXT("Published story quest exists"),D->GetQuest(QuestID,Quest).bSuccess);
        FICDialogueRow Story;TestTrue(TEXT("Published dialogue exists"),D->GetDialogue(Quest.ActiveDialogueID,Story).bSuccess);
        TestTrue(TEXT("Story uses fullscreen text"),Story.bFullScreenText&&Story.Nodes.Num()>1);
        // Keep the published story/quest/rewards. Only omit visual NPC assets in this UI fixture.
        auto* Catalog=DuplicateObject<UICDefinitionCatalog>(GetDefault<UICDefinitionSettings>()->Catalog.LoadSynchronous(),GI);
        auto* NPCs=NewObject<UDataTable>(Catalog);NPCs->RowStruct=FICNPCRow::StaticStruct();
        for(auto& Binding:Catalog->Tables)if(Binding.Type==EICDefinitionType::NPC)
        {
            auto* Original=Binding.Table.LoadSynchronous();
            for(const auto& Pair:Original->GetRowMap())
            {
                auto Row=*reinterpret_cast<const FICNPCRow*>(Pair.Value);
                Row.Mesh.Reset();Row.AnimationClass.Reset();Row.AnimationProfile.Reset();Row.ScheduleStateTree.Reset();Row.ScheduleID=NAME_None;
                NPCs->AddRow(Row.ID,Row);
            }
            Binding.Table=NPCs;
        }
        D->ConfigureCatalog(Catalog);
        auto* Bag=NewObject<UICInventoryComponent>(GI);Bag->BeginStaging(D,0);
        FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("이야기 확인");Initial.Gold=50000;
        Initial.FirstSkill=TEXT("SKL_NPC_R01_008");Initial.Inventory=Bag->GetSnapshot();
        FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Initial.Characters.Add(Player.CharacterId,Player);
        for(const auto& Pair:NPCs->GetRowMap())
        {
            const auto& Row=*reinterpret_cast<const FICNPCRow*>(Pair.Value);
            FICCharacterState C;C.CharacterId=Row.ID;C.Kind=Row.bRecruitable?EICCharacterKind::Recruitable:EICCharacterKind::Resident;
            Initial.Characters.Add(C.CharacterId,C);
        }
        for(FName Before:Quest.PrerequisiteQuestIDs){auto& Prior=Initial.Quests.FindOrAdd(Before);Prior.bAccepted=true;Prior.bCompleted=true;}
        if(QuestID==TEXT("QST_SIDE_EPILOGUE_05")){Initial.bEndingCleared=true;Initial.EndingKind=TEXT("Ending.Normal");Initial.Quests.FindOrAdd(TEXT("QST_MAIN_400")).bCompleted=true;}
        if(!TestTrue(TEXT("Set up immediately before the story"),State->RestoreState(Initial)))
        {GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return false;}
        PC->SetMenu(TEXT(""));
        auto* Trial=GI->GetSubsystem<UICFinalTrialSubsystem>();Trial->Tick(0);
        TArray<UUserWidget*> FirstEnding;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,FirstEnding,UICStoryTextWidget::StaticClass(),false);
        TestEqual(TEXT("Main 400 completion opens first-ending text UI"),FirstEnding.Num(),1);
        if(!FirstEnding.IsEmpty())
        {
            auto* Screen=Cast<UICStoryTextWidget>(FirstEnding[0]);
            for(int32 I=0;I<3;++I)Screen->OnAdvance.Broadcast();
            TestTrue(TEXT("Finishing the first ending enables free play"),State->ExportState().Flags.FindRef(TEXT("Story.FirstEndingRead"))&&PC->Menu.IsEmpty());
        }
        Q->RefreshAvailableQuests();
        if(!State->GetQuestStates().FindRef(QuestID).bAccepted)TestTrue(TEXT("Accept the story quest"),Q->AcceptQuestFromNPC(QuestID,Quest.OfferNPCID));
        TestTrue(TEXT("Track the story quest"),Q->StartQuest(QuestID));
        auto* NPC=World->SpawnActor<AICNPCBase>();TestTrue(TEXT("Initialize the actual story speaker"),NPC->InitializeNPC(Story.NPCID));
        auto* Class=LoadClass<UICNPCDialogueWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCDialogue.WBP_IC_NPCDialogue_C"));
        auto* Widget=CreateWidget<UICNPCDialogueWidget>(PC,Class);const auto DialogueSlate=Widget->TakeWidget();Widget->OpenForNPC(NPC);
        Widget->SelectedQuestID=QuestID;
        TestTrue(TEXT("Open the first story page"),Widget->TryShowNode(Story.ID));
        TestNotNull(TEXT("Native fullscreen text widget is created"),Widget->StoryTextScreen.Get());
        Widget->AbortTextStory();
        TestFalse(TEXT("Aborting first page never completes the story"),State->GetQuestStates().FindRef(QuestID).bCompleted);
        TestNull(TEXT("Abort removes the fullscreen overlay"),Widget->StoryTextScreen.Get());
        Widget->OpenForNPC(NPC);Widget->SelectedQuestID=QuestID;Widget->TryShowNode(Story.ID);
        for(int32 Page=0;Page<Story.Nodes.Num()-1;++Page)
        {
            TestFalse(TEXT("Intermediate page has not completed the quest"),State->GetQuestStates().FindRef(QuestID).bCompleted);
            if(!TestNotNull(*FString::Printf(TEXT("Story remains visible at page %d"),Page+1),Widget->StoryTextScreen.Get()))break;
            auto* Body=Cast<UTextBlock>(Widget->StoryTextScreen->GetWidgetFromName(TEXT("StoryBody")));
            TestTrue(TEXT("Every visible page resolves its localized body"),Body&&!Body->GetText().IsEmpty());
            Widget->AdvanceTextStory();
        }
        Widget->AbortTextStory();
        TestFalse(TEXT("Aborting even the last page does not grant completion"),State->GetQuestStates().FindRef(QuestID).bCompleted);
        Widget->OpenForNPC(NPC);Widget->SelectedQuestID=QuestID;Widget->TryShowNode(Story.ID);
        for(int32 Page=0;Page<Story.Nodes.Num();++Page)Widget->AdvanceTextStory();
        const auto Completed=State->GetQuestStates().FindRef(QuestID);
        TestTrue(TEXT("Acknowledging the final page commits quest and reward"),Completed.bCompleted&&Completed.bRewardClaimed&&Completed.CompletionCount==1);
        Widget->AdvanceTextStory();
        TestEqual(TEXT("Repeated advance cannot duplicate completion"),State->GetQuestStates().FindRef(QuestID).CompletionCount,1);
        FICNPCRow Friend;D->GetNPC(TEXT("NPC_R05_222"),Friend);
        TestEqual(TEXT("Residential life unlocks only after the reunion story"),ICNPCStoryGate::CanRunRoutine(Friend,State->ExportState()),QuestID==TEXT("QST_SIDE_EPILOGUE_05"));
        Widget->StopTextStory();Widget->RemoveFromParent();NPC->ReleaseForLoad();
        TestFalse(TEXT("Ruins door rejects entry before the cleanup quest unlocks"),Trial->RequestEntry(PC));
        auto WithCleanup=State->ExportState();auto& CleanupQuest=WithCleanup.Quests.FindOrAdd(TEXT("QST_POSTGAME_RUINS"));
        CleanupQuest.bAccepted=true;CleanupQuest.bStarted=true;
        TestTrue(TEXT("Set up accepted cleanup quest"),State->ApplyWorldProgress(WithCleanup));
        TestTrue(TEXT("Opening the door displays the save warning"),Trial->RequestEntry(PC));
        TArray<UUserWidget*> Warnings;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Warnings,UICStoryTextWidget::StaticClass(),false);
        UICStoryTextWidget* Warning=nullptr;
        for(auto* Screen:Warnings)if(Screen->IsInViewport())Warning=Cast<UICStoryTextWidget>(Screen);
        TestNotNull(TEXT("Entry requires a visible warning UI"),Warning);
        auto* WarningBody=Warning?Cast<UTextBlock>(Warning->GetWidgetFromName(TEXT("StoryBody"))):nullptr;
        TestTrue(TEXT("The warning explicitly shows the save-before-entry notice"),WarningBody&&WarningBody->GetText().EqualTo(ICText::Get(TEXT("FinalTrialWarning"))));
        TestFalse(TEXT("Showing the warning has not entered the arena"),Trial->IsSaveForbidden());
        if(Warning)Warning->OnAbort.Broadcast();
        TestTrue(TEXT("Cancel removes the warning and restores gameplay"),Warning&&!Warning->IsInViewport()&&PC->Menu.IsEmpty());
        TestTrue(TEXT("Cancel keeps the player outside and able to enter later"),Trial->CanEnter());
        GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    }
    return !HasAnyErrors();
}
#endif
