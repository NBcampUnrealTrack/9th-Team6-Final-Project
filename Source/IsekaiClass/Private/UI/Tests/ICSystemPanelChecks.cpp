// 게임 메뉴와 시스템 패널의 열기·탐색·닫기를 검사합니다.
// 각 항목이 예상한 화면과 입력 상태로 이어지는지 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/TextBlock.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Life/ICLifeAchievementRow.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Life/Crafting/ICCraftingStation.h"
#include "Life/Production/ICProductionSubsystem.h"
#include "NPC/Character/ICNPCBase.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "UI/Dialogue/ICNPCDialogueWidget.h"
#include "UI/Life/ICCraftingStationWidget.h"
#include "UI/Quest/ICQuestTrackerWidget.h"
#include "Widgets/SOverlay.h"
#include "World/State/ICWorldStateSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICSystemPanelCheck,"IC.UI.SystemPanels",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FICSystemPanelCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);
    GI->InitializeStandalone();
    auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);
    auto* Viewport=NewObject<UGameViewportClient>(GEngine);
    Context.GameViewport=Viewport;
    Viewport->Init(Context,GI,false);
    World->InitializeActorsForPlay(FURL(),false);
    PRAGMA_DISABLE_DEPRECATION_WARNINGS
    Viewport->SetViewportOverlayWidget(nullptr,SNew(SOverlay));
    PRAGMA_ENABLE_DEPRECATION_WARNINGS

    auto* PC=World->SpawnActor<AICPlayerController>();
    FString Reason;
    PC->SetPlayer(GI->CreateLocalPlayer(0,Reason,false));
    auto* Pawn=World->SpawnActor<AICPlayerCharacter>();
    Pawn->EnableCombat(true,true);
    PC->Possess(Pawn);
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
    auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();
    auto* Inventory=NewObject<UICInventoryComponent>();
    Inventory->BeginStaging(Definitions,0);
    const FName Gift=TEXT("ITM_NEW_CROP_R01_03");
    const FName Ingredient=TEXT("ITM_FSH_NEW_R01_01");
    const FName SmokedFish=TEXT("PLAN_PROCESS_EXP_002");
    const FName AchievementID=TEXT("ACH_V3_GATHER_50");
    const FName NPCID=TEXT("NPC_R01_002");
    TestTrue(TEXT("Seed preferred gift"),Inventory->AddItem(Gift,1,false));
    TestTrue(TEXT("Seed a processing ingredient"),Inventory->AddItem(Ingredient,2,false));

    FICWorldState Initial;
    Initial.bPlayerCreated=true;
    Initial.PlayerName=TEXT("UI test");
    Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    Initial.Inventory=Inventory->GetSnapshot();
    Initial.UnlockedRecipeIDs.Add(SmokedFish);
    auto& OpeningQuest=Initial.Quests.Add(TEXT("QST_MAIN_001"));
    OpeningQuest.bAccepted=true;
    OpeningQuest.bStarted=true;
    Initial.AchievementProgressJSON.Add(AchievementID,TEXT("{\"completed\":true}"));
    FICCharacterState Player;
    Player.CharacterId=UICWorldStateSubsystem::PlayerId();
    Player.Kind=EICCharacterKind::Player;
    Initial.Characters.Add(Player.CharacterId,Player);
    TestTrue(TEXT("Restore test progress"),State->RestoreState(Initial));
    TestTrue(TEXT("Initialize player"),Pawn->InitializeState(Player.CharacterId));
    Pawn->Inventory->BindWorldState(State);
    PC->bCreated=true;PC->Menu.Reset();
    Time->SetRunning(true);Time->SetMenuPaused(false);

    auto* TrackerType=LoadClass<UICQuestTrackerWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_QuestTracker.WBP_IC_QuestTracker_C"));
    if(auto* Tracker=TrackerType?CreateWidget<UICQuestTrackerWidget>(PC,TrackerType):nullptr)
    {
        const auto TrackerSlate=Tracker->TakeWidget();
        const auto* Label=CastChecked<UTextBlock>(Tracker->GetWidgetFromName(TEXT("QuestText")));
        const auto* Title=CastChecked<UTextBlock>(Tracker->GetWidgetFromName(TEXT("QuestHeading")));
        const FString Display=Title->GetText().ToString()+Label->GetText().ToString();
        TestTrue(TEXT("HUD renders the opening quest title and its goal"),Display.Contains(TEXT("꺼져 있던 화면이 켜진 날"))&&Display.Contains(TEXT("헬몬")));
        TestFalse(TEXT("HUD does not show a raw quest ID"),Display.Contains(TEXT("QST_MAIN_001")));
    }
    else AddError(TEXT("Missing quest tracker WBP"));

    auto* JournalType=LoadClass<UICCodexMenuWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_CodexMenu.WBP_IC_CodexMenu_C"));
    if(auto* Journal=JournalType?CreateWidget<UICCodexMenuWidget>(PC,JournalType):nullptr)
    {
        const auto Slate=Journal->TakeWidget();
        Journal->SelectCategory(4);
        const int32 Unknown=Journal->Cells.IndexOfByKey(NPCID);
        TestTrue(TEXT("NPC is listed without opening undiscovered details"),Unknown>=0&&!Journal->OpenCell(Unknown));
        auto* NPC=World->SpawnActor<AICNPCBase>();
        NPC->AIControllerClass=nullptr;
        if(TestTrue(TEXT("NPC uses an existing definition"),NPC->InitializeNPC(NPCID)))
        {
            NPC->SetActorLocation(Pawn->GetActorLocation()+FVector(100,0,0));
            TestTrue(TEXT("Begin actual conversation"),NPC->TryInteract(PC));
            auto* DialogueType=LoadClass<UICNPCDialogueWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCDialogue.WBP_IC_NPCDialogue_C"));
            auto* Dialogue=CreateWidget<UICNPCDialogueWidget>(PC,DialogueType);
            const auto DialogueSlate=Dialogue->TakeWidget();
            Dialogue->OpenForNPC(NPC);
            TestTrue(TEXT("Conversation registers NPC"),State->GetCodexState().TalkedNPCs.Contains(NPCID));
            Journal->RefreshCodex();
            TestTrue(TEXT("Talked NPC can open details"),Journal->OpenCell(Unknown));
            auto* Detail=CastChecked<UICCodexPopupWidget>(Journal->GetWidgetFromName(TEXT("DetailPopup")));
            auto* Description=CastChecked<UTextBlock>(Detail->GetWidgetFromName(TEXT("TXT_Description")));
            TestTrue(TEXT("Both gifts hidden before gifting"),Description->GetText().ToString().Contains(TEXT("??, ??")));
            TestTrue(TEXT("NPC skill name shows"),Detail->GetWidgetFromName(TEXT("NPCSkillRow"))->IsVisible());
            TestTrue(TEXT("Give the actual liked item"),NPC->TryGiveGift(PC,Gift));
            const auto* Revealed=State->GetCodexState().PreferredGifts.Find(NPCID);
            TestTrue(TEXT("Only given favorite is discovered"),Revealed&&Revealed->Items.Num()==1&&Revealed->Items.Contains(Gift));
            TestEqual(TEXT("Gift consumed"),Pawn->Inventory->CountItem(Gift),0);
            TestFalse(TEXT("Two unknown gifts no longer shown"),Description->GetText().ToString().Contains(TEXT("??, ??")));
            NPC->EndInteraction();NPC->ReleaseForLoad();
        }
        Journal->Activate();Journal->SelectCategory(8);
        for(int32 Track=0;Track<12;++Track)
        {
            Journal->SelectSubTab(Track);
            TestEqual(TEXT("Each achievement track contains 50 entries"),Journal->Cells.Num(),50);
        }
        Journal->SelectSubTab(0);
        if(TestTrue(TEXT("Completed achievement can open"),Journal->OpenCell(Journal->Cells.IndexOfByKey(AchievementID))))
        {
            auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_LifeAchievement.DT_IC_LifeAchievement"));
            const auto* Entry=Table->FindRow<FICLifeAchievementRow>(AchievementID,TEXT("System panel test"));
            auto* Detail=CastChecked<UICCodexPopupWidget>(Journal->GetWidgetFromName(TEXT("DetailPopup")));
            const int32 BeforeGold=State->ExportState().Gold;
            Detail->OnPrimary.Broadcast();Detail->OnPrimary.Broadcast();
            TestEqual(TEXT("Gold reward is granted once"),State->ExportState().Gold,BeforeGold+Entry->Gold);
            TestTrue(TEXT("Growth book reward comes from the DT"),Entry->Rewards.Num()==1&&Pawn->Inventory->CountItem(Entry->Rewards[0].ItemID)==1);
        }
    }
    else AddError(TEXT("Missing actual codex WBP"));

    PC->bInDialogue=false;PC->Menu.Reset();
    auto* Station=World->SpawnActor<AICCraftingStation>();
    Station->RecipeType=EPlayerRecipeType::Cook;
    Station->StationTrack=TEXT("cook");
    Station->StationType=TEXT("SMOKE");
    Station->RecipeAnchorID=TEXT("ANC_ATLAS_SMOKE_01");
    Station->WorkAnchorID=TEXT("ATLAS_WORK_TEST_SMOKE");
    TestTrue(TEXT("Station interaction opens processing"),Station->TryInteract_Implementation(PC));
    TArray<UUserWidget*> Screens;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Screens,UICCraftingStationWidget::StaticClass(),false);
    if(auto* Screen=Screens.Num()==1?Cast<UICCraftingStationWidget>(Screens[0]):nullptr)
    {
        TestEqual(TEXT("Physical smoker opens its own blueprint"),Screen->GetClass()->GetFName(),FName(TEXT("WBP_IC_SmokeStation_C")));
        auto* Regions=CastChecked<UComboBoxString>(Screen->GetWidgetFromName(TEXT("RecipeRegion")));
        TestEqual(TEXT("Seventeen regions plus the unfiltered choice"),Regions->GetOptionCount(),18);
        Regions->SetSelectedIndex(1);
        TestNull(TEXT("Recipe stations no longer expose the experiment button"),Screen->GetWidgetFromName(TEXT("BTN_Experiment")));
        TestNotNull(TEXT("Station title sits on its own cloud"),Screen->GetWidgetFromName(TEXT("StationTitleCloud")));
        FGuid RejectedJob;
        auto* Production=GI->GetSubsystem<UICProductionSubsystem>();
        TestFalse(TEXT("Backend rejects two processing inputs"),Production->StartExperiment({Ingredient,Ingredient},
            Station->RecipeType,Station->WorkAnchorID,Pawn->Inventory,RejectedJob,Reason));
        Screen->SelectRecipe(SmokedFish);
        Screen->MakeRecipe();
        if(TestTrue(TEXT("The unlocked processing recipe starts directly"),Screen->ActiveJob.IsValid()))
        {
            const auto Running=State->ExportState();
            const auto& Job=Running.ProductionJobs.FindChecked(Screen->ActiveJob);
            TestEqual(TEXT("Started the intended recipe"),Job.RecipeID,SmokedFish);
            auto Clock=Time->GetClock();Clock.PlaySecond=Job.CompletesAtPlaySecond+.1;Time->RestoreClock(Clock);
            Screen->MakeRecipe();
            TestEqual(TEXT("One ingredient consumed"),Pawn->Inventory->CountItem(Ingredient),1);
            TestEqual(TEXT("One crafted item received"),Pawn->Inventory->CountItem(TEXT("ITM_PLAN_PROCESS_EXP_002")),1);
            const auto* Receipt=CastChecked<UTextBlock>(Screen->GetWidgetFromName(TEXT("TXT_Receipt")));
            TestTrue(TEXT("Pickup shows received quality"),Receipt->GetText().ToString().Contains(TEXT("품질")));
        }
        Screen->CloseStation();
    }
    else AddError(TEXT("Missing processing station screen"));
    Pawn->ReleaseForLoad();
    GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
