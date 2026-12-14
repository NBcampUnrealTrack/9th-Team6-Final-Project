// 타이틀과 새 게임·이어하기 같은 시작 화면 흐름을 자동으로 검사합니다.
// 사용자 입력이 맞는 메뉴와 다음 상태를 여는지 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "Save/ICSaveGame.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/GameInstance.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCreationAnswerCheck, "IC.Frontend.AnswersAndSave",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICCreationAnswerCheck::RunTest(const FString& Parameters)
{
    FICCreationAnswers Answers;
    TestFalse(TEXT("Unanswered questionnaire rejected"), Answers.IsComplete());
    Answers.Name = TEXT("새로운 여행자");
    Answers.Gender = 1;
    Answers.Story = 2;
    Answers.Music = 3;
    Answers.Happiness = 1;
    TestTrue(TEXT("All five answers accepted"), Answers.IsComplete());
    for (const FString Invalid : {FString(TEXT("   ")), FString(TEXT("줄\n바꿈")), FString(TEXT("1234567890123"))})
        TestFalse(TEXT("Invalid player name rejected"), FICCreationAnswers::IsNameValid(Invalid));
    Answers.Happiness = 4;
    TestFalse(TEXT("Out of range answer rejected"), Answers.IsComplete());
    Answers.Happiness = 1;
    auto* Save = NewObject<UICSaveGame>();
    Save->WorldState.CreationAnswers = Answers;
    TArray<uint8> Bytes;
    TestTrue(TEXT("Actual save encoding"), UICSaveGame::EncodeForFile(Save, Bytes));
    auto* Restored = UICSaveGame::DecodeFile(Bytes);
    if (!TestNotNull(TEXT("Actual save decoding"), Restored))
        return false;
    const auto& Value = Restored->WorldState.CreationAnswers;
    TestEqual(TEXT("Name retained"), Value.Name, Answers.Name);
    TestEqual(TEXT("Gender retained"), Value.Gender, 1);
    TestEqual(TEXT("Story retained"), Value.Story, 2);
    TestEqual(TEXT("Music retained"), Value.Music, 3);
    TestEqual(TEXT("Happiness retained"), Value.Happiness, 1);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCreationRewardCheck, "IC.Frontend.RewardData",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICCreationRewardCheck::RunTest(const FString& Parameters)
{
    auto* GI = NewObject<UGameInstance>();
    auto* Flow = NewObject<UICGameFlowSubsystem>(GI);
    auto* Definitions = NewObject<UICDefinitionSubsystem>(GI);
    Definitions->ConfigureCatalog(GetDefault<UICDefinitionSettings>()->Catalog.LoadSynchronous());
    const EICWeaponFamily Families[] = {EICWeaponFamily::Sword, EICWeaponFamily::Bow, EICWeaponFamily::Wand, EICWeaponFamily::Staff};
    const FName NPCs[]={TEXT("NPC_R01_008"),TEXT("NPC_R01_007"),TEXT("NPC_R01_003"),TEXT("NPC_R01_001")};
    const int32 Jobs[]={0,1,3,2};
    for(int32 A=0;A<4;++A)for(int32 B=0;B<4;++B)for(int32 C=0;C<4;++C)
    {
        FICCreationAnswers Answers;Answers.Name=TEXT("퀴즈검증");Answers.Gender=0;
        Answers.Story=A;Answers.Music=B;Answers.Happiness=C;Flow->SetAnswers(Answers);
        const int32 Score=int32(A==1)+int32(B==3)+int32(C==0);
        TestEqual(TEXT("All 64 answer combinations count the actual math answers"),Flow->GetCorrectAnswerCount(),Score);
        TestEqual(TEXT("Score determines the class independently of the second answer"),Flow->GetStartingJob(),Jobs[Score]);
        const auto* Row=Flow->FindStartingResult();
        if(!TestNotNull(TEXT("A score result exists"),Row))continue;
        TestEqual(TEXT("The approved class mentor receives affinity"),Row->NPCID,NPCs[Score]);
        TestEqual(TEXT("Initial affinity bonus remains 300"),Row->AffinityBonus,300);
        FICDefinitionResult Lookup;
        const auto* Skill=Definitions->Find<FICSkillRow>(Row->SkillID,Lookup);
        const auto* Item=Definitions->Find<FICItemRow>(Row->WeaponItemID,Lookup);
        const auto* Gear=Item?Definitions->Find<FICEquipmentRow>(Item->EquipmentID,Lookup):nullptr;
        if(TestNotNull(TEXT("Starting weapon resolves"),Gear))TestEqual(TEXT("Weapon agrees with scored class"),Gear->WeaponFamily,Families[Score]);
        if(TestNotNull(TEXT("Starting skill resolves"),Skill))
        {TestEqual(TEXT("Skill agrees with scored class"),Skill->RequiredWeaponFamily,Families[Score]);TestEqual(TEXT("Skill belongs to the affinity mentor"),Skill->NPCID,Row->NPCID);}
    }
    Flow->SetAnswers(FICCreationAnswers());
    TestEqual(TEXT("Incomplete answers cannot resolve a class"),Flow->GetStartingJob(),INDEX_NONE);
    TestNull(TEXT("Incomplete answers do not grant a reward"),Flow->FindStartingResult());
    return !HasAnyErrors();
}

#if WITH_EDITOR
#include "Editor.h"
#include "FileHelpers.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Tests/AutomationEditorCommon.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "UI/MainMenu/ICMainMenuWidget.h"
#include "UI/CharacterCreate/ICCharacterCreateWidget.h"
#include "UI/Framework/ICPrologueWidget.h"
#include "UI/Framework/ICLoadingWidget.h"
#include "Core/Flow/ICLoadingScreenSubsystem.h"
#include "Audio/ICBGMSubsystem.h"
#include "MoviePlayer.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Player/Character/ICPlayerAppearance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "Core/Controller/ICPlayerController.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/CheckBox.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/WidgetSwitcher.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Settings/ICSettingsWidget.h"
#include "UI/Save/ICSaveLoadWidget.h"
#include "UI/Save/ICSaveSlotWidget.h"
#include "UI/Save/ICSavePreviewHelpers.h"
#include "Components/PanelWidget.h"
#include "UI/Map/ICMapWidget.h"
#include "UI/Tests/ICPlayWindowSettingsRestore.h"
#include "Engine/GameViewportClient.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Interfaces/Interface_PostProcessVolume.h"
#include "Engine/LocalPlayer.h"
#include "Slate/SceneViewport.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "PlayInEditorDataTypes.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Time/ICTimeSubsystem.h"
#include "Save/ICSaveSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Tests/AutomationCommon.h"

struct FICPrologueTestAccess
{
    static void Tick(UICPrologueWidget* Widget,float Delta){Widget->NativeTick(Widget->GetCachedGeometry(),Delta);}
    static bool Reading(UICPrologueWidget* W){return W->State==UICPrologueWidget::EState::Reading;}
    static bool Finishing(UICPrologueWidget* W){return W->State==UICPrologueWidget::EState::FadeOut;}
    static bool Revealing(UICPrologueWidget* W){return W->State==UICPrologueWidget::EState::Revealing;}
    static float Held(UICPrologueWidget* W){return W->SkipElapsed;}
};
struct FICKeyboardTestAccess
{
    static void Sync(UICCharacterCreateWidget* Widget){Widget->NativeTick(Widget->GetCachedGeometry(),0.f);}
};
namespace
{
class FICPlaythroughCommand : public IAutomationLatentCommand
{
public:
    explicit FICPlaythroughCommand(FAutomationTestBase* InTest, bool Skip = false, bool SavePresentationOnly = false)
        : Test(InTest), bSkipRun(Skip), bSavePresentationOnly(SavePresentationOnly), Started(FPlatformTime::Seconds())
    {
    }
    virtual bool Update() override
    {
        if (FPlatformTime::Seconds() - Started > 180)
        {
            Test->AddError(FString::Printf(TEXT("Title-to-play timed out at stage %d"),Stage));
            Cleanup();
            return true;
        }
        UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
        if (!World)
            return false;
        auto* PC = Cast<AICPlayerController>(UGameplayStatics::GetPlayerController(World, 0));
        if (!PC)
            return false;
        auto* Flow = PC->GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>();
        auto* Client = PC->GetLocalPlayer() ? PC->GetLocalPlayer()->ViewportClient.Get() : nullptr;
        if (!Client || !Client->GetWindow()) return false;
        if(Flow->Phase==EICGameFlowPhase::Initializing&&PC->bCreated&&PC->Menu==TEXT("Loading"))
        {
            if(!bSawCharacterPreparation)
                {bSawCharacterPreparation=true;Capture(Client,bSkipRun?TEXT("Loading_Preparing_Pose_H"):TEXT("Loading_Preparing_Pose_G"));}
        }
        if(Flow->bPendingNewGame&&Flow->Phase==EICGameFlowPhase::Loading&&PC->IsMainMenuLevel()&&PC->Menu==TEXT("Loading"))
        {
            auto* Music = World->GetSubsystem<UICBGMSubsystem>();
            Music->Tick(1.f);
            Test->TestEqual(TEXT("Loading after the story is silent"), Music->GetCurrentMusicRow(), NAME_None);
            TArray<UUserWidget*> Loaders;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Loaders,UICLoadingWidget::StaticClass(),false);
            for(auto* Loader:Loaders)if(Loader->IsVisible()&&Loader->GetCachedGeometry().GetLocalSize().X>1)
            {
                auto* Card=Loader->GetWidgetFromName(TEXT("Card"));auto* Status=Cast<UTextBlock>(Loader->GetWidgetFromName(TEXT("TXT_Status")));
                Test->TestTrue(TEXT("Post-story loading card is visible"),Card&&Card->IsVisible());
                Test->TestTrue(TEXT("Post-story loading has a visible status"),Status&&Status->IsVisible()&&!Status->GetText().IsEmpty());
                if(!bSawStoryLoading)
                {
                    bSawStoryLoading=true;StoryLoadingFirst=FPlatformTime::Seconds();
                    Capture(Client,bSkipRun?TEXT("Loading_After_H"):TEXT("Loading_After_G"));
                }
                StoryLoadingLast=FPlatformTime::Seconds();
                break;
            }
            return false;
        }
        if(Flow->Phase==EICGameFlowPhase::Prologue)
        {
            TArray<UUserWidget*> Prologues;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Prologues,UICPrologueWidget::StaticClass(),false);
            for(auto* Entry:Prologues)if(auto* Prologue=Cast<UICPrologueWidget>(Entry);Prologue&&Prologue->IsActivated())
            {
                if(FICPrologueTestAccess::Revealing(Prologue))
                {
                    auto* Music = World->GetSubsystem<UICBGMSubsystem>();
                    Music->Tick(1.f);
                    Test->TestEqual(TEXT("Revealing the open world does not restart story music"), Music->GetCurrentMusicRow(), NAME_None);
                    auto* Player=Cast<AICPlayerCharacter>(PC->GetPawn());
                    Test->TestTrue(TEXT("World reveal starts with an evaluated arm pose rather than a reference T-pose"),Player&&ICPlayerAppearance::IsFirstPoseReady(Player->GetMesh()));
                    bSawPreparedReveal=true;return false;
                }
                Test->TestTrue(TEXT("Prologue UI keeps the cursor visible"),PC->bShowMouseCursor);
                auto* Music=World->GetSubsystem<UICBGMSubsystem>();Music->Tick(1.f);
                if(FICPrologueTestAccess::Reading(Prologue))Test->TestEqual(TEXT("Prologue reading uses its editable music row"),Music->GetCurrentMusicRow(),FName(TEXT("BGM_Prologue")));
                if (FICPrologueTestAccess::Finishing(Prologue))
                    Test->TestEqual(TEXT("The story fade begins in silence"), Music->GetCurrentMusicRow(), NAME_None);
                const int32 Before=Prologue->GetLineIndex();
                Test->TestEqual(TEXT("The WBP loads all fifty-five DT entries"),Prologue->GetLineCount(),55);
                if(bSkipRun&&Before>=17)
                {
                    if(!FICPrologueTestAccess::Reading(Prologue))return false;
                    if(!bPartialSkip)
                    {
                        FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::H,FModifierKeysState(),0,false,0,0));
                        FICPrologueTestAccess::Tick(Prologue,.6f);
                        Test->TestTrue(TEXT("Holding H fills the skip gauge during typing"),FICPrologueTestAccess::Held(Prologue)>.5f);
                        bPartialSkip=true;return false;
                    }
                    Capture(Client,TEXT("Prologue_HoldSkip"));
                    FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(EKeys::H,FModifierKeysState(),0,false,0,0));
                    Test->TestEqual(TEXT("Releasing H resets its gauge"),FICPrologueTestAccess::Held(Prologue),0.f);
                    Test->TestEqual(TEXT("A short hold does not skip"),Prologue->GetLineIndex(),Before);
                    FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::H,FModifierKeysState(),0,false,0,0));
                    FICPrologueTestAccess::Tick(Prologue,1.6f);
                    Test->TestTrue(TEXT("A complete H hold fades into the normal new-game path"),FICPrologueTestAccess::Finishing(Prologue));
                    Test->TestEqual(TEXT("Skipping stops story music immediately"), Music->GetCurrentMusicRow(), NAME_None);
                    FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(EKeys::H,FModifierKeysState(),0,false,0,0));
                    return false;
                }
                if(Before<2)
                {
                    // Exercise real Slate time and deliberately leave focus on the viewport.
                    // The old test forced focus and manually ticked before every G, hiding the bug.
                    if(!Prologue->IsLineComplete())
                    {
                        PressKey(EKeys::G);
                        Test->TestEqual(TEXT("G during typing cannot skip a line"),Prologue->GetLineIndex(),Before);
                        return false;
                    }
                    FSlateApplication::Get().SetUserFocus(0,Client->GetGameViewportWidget(),EFocusCause::SetDirectly);
                }
                else FICPrologueTestAccess::Tick(Prologue,4.f);
                if(Prologue->IsLineComplete())
                {
                    if(Before==0||Before==17||Before==50||Before==54)Capture(Client,FString::Printf(TEXT("Prologue_%02d"),Before+1));
                    FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::G,FModifierKeysState(),0,true,0,0));
                    Test->TestEqual(TEXT("Held G cannot advance a complete line"),Prologue->GetLineIndex(),Before);
                    PressKey(EKeys::G);
                    if(Before<54)Test->TestEqual(TEXT("G advances even when viewport has the keyboard focus"),Prologue->GetLineIndex(),Before+1);
                    else Test->TestEqual(TEXT("Completing the last line stops story music immediately"), Music->GetCurrentMusicRow(), NAME_None);
                }
                return false;
            }
        }
        if (Stage == 0)
        {
            if (!PC->IsMainMenuLevel())
                return false;
            auto* TitleMusic=World->GetSubsystem<UICBGMSubsystem>();TitleMusic->Tick(1.f);
            Test->TestEqual(TEXT("Title uses its editable music row"),TitleMusic->GetCurrentMusicRow(),FName(TEXT("BGM_MainMenu")));
            Test->TestNull(TEXT("Title does not spawn a pawn"), PC->GetPawn());
            auto* Saves = PC->GetSaves();
            const FString Prefix = TEXT("IC_Frontend_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
            TArray<UUserWidget*> Widgets;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICMainMenuWidget::StaticClass(), false);
            UICMainMenuWidget* Menu = nullptr;
            for (auto* Widget : Widgets)
                if (auto* Candidate = Cast<UICMainMenuWidget>(Widget))
                    if (Candidate->IsActivated())
                        Menu = Candidate;
            if (!Menu)
                return false;
            const auto MenuGeometry = Menu->GetCachedGeometry();
            if (MenuGeometry.GetLocalSize().X < 1)
                return false;
            auto* Selection = Menu->GetWidgetFromName(TEXT("TitleSelection"));
            if (!bSeededSaves)
            {
                if (!bConfiguredEmptyTitle)
                {
                    if (!Test->TestTrue(TEXT("Save files isolated from player saves"),
                                        Saves->ConfigureServices(PC->GetWorldState(), PC->GetTime(), Prefix)))
                        return true;
                    GI = PC->GetGameInstance();
                    PC->RefreshSaveSlots();
                    MovePointer(MenuGeometry.LocalToAbsolute(MenuGeometry.GetLocalSize() * .5));
                    bConfiguredEmptyTitle = true;
                    return false;
                }
                auto* Continue = CastChecked<UButton>(Menu->GetWidgetFromName(TEXT("BTN_Continue")));
                auto* Load = CastChecked<UButton>(Menu->GetWidgetFromName(TEXT("BTN_SaveList")));
                Test->TestFalse(TEXT("Continue is disabled with no valid save"), Continue->GetIsEnabled());
                Test->TestFalse(TEXT("Load is disabled with no valid save"), Load->GetIsEnabled());
                const TCHAR* Artwork[] = {TEXT("IMG_TitleScenery"), TEXT("IMG_TitleLogo"), TEXT("IMG_TitleSelection"),
                    TEXT("IMG_TitleSelectionArrow"),
                    TEXT("BTN_Continue_Label"), TEXT("BTN_Start_Label"), TEXT("BTN_SaveList_Label"),
                    TEXT("BTN_Settings_Icon"), TEXT("BTN_Quit_Icon")};
                for (const TCHAR* Name : Artwork)
                {
                    const auto* Image = Cast<UImage>(Menu->GetWidgetFromName(Name));
                    Test->TestNotNull(Name, Image ? Image->GetBrush().GetResourceObject() : nullptr);
                }
                Test->TestNull(TEXT("Settings is icon-only"), Menu->GetWidgetFromName(TEXT("BTN_Settings_Label")));
                Test->TestNull(TEXT("Exit is icon-only"), Menu->GetWidgetFromName(TEXT("BTN_Quit_Label")));
                Test->TestNull(TEXT("There is no fixed icon on Continue"), Menu->GetWidgetFromName(TEXT("BTN_Continue_Badge")));
                Test->TestNull(TEXT("No divider between New Game and Load"), Menu->GetWidgetFromName(TEXT("BTN_Start_Rule")));
                Test->TestEqual(TEXT("Title opens without an active brush when there is no save"),
                                Selection->GetVisibility(), ESlateVisibility::Collapsed);
                Capture(Client, TEXT("00_Title_NoSave"));
                if (!Click(Client, Continue)) return false;
                Test->TestEqual(TEXT("Click on disabled Continue keeps the title open"), PC->Menu, FString(TEXT("MainMenu")));
                if (!Click(Client, Load)) return false;
                Test->TestEqual(TEXT("Click on disabled Load keeps the title open"), PC->Menu, FString(TEXT("MainMenu")));
                Menu->FocusStartButton();
                PressKey(EKeys::W);
                Test->TestTrue(TEXT("Keyboard skips disabled Continue"), Menu->GetWidgetFromName(TEXT("BTN_Quit"))->HasUserFocus(PC));
                Menu->FocusStartButton();
                PressKey(EKeys::Gamepad_DPad_Up);
                Test->TestTrue(TEXT("Gamepad skips disabled Continue"), Menu->GetWidgetFromName(TEXT("BTN_Quit"))->HasUserFocus(PC));
                Menu->FocusStartButton();
                PressKey(EKeys::S);
                Test->TestTrue(TEXT("Keyboard skips disabled Load"), Menu->GetWidgetFromName(TEXT("BTN_Settings"))->HasUserFocus(PC));
                const auto* WorldMap = UICMapWidget::GetTerrainLevel(TEXT("L_NewOpenWorld_WP"));
                if (!Test->TestNotNull(TEXT("Open-world minimap data for save previews"), WorldMap)) return true;
                const TMap<int32, FName> FixtureRegions{{0, TEXT("R01")}, {1, TEXT("R09")}, {2, TEXT("R03")}, {4, TEXT("R02")}};
                for (const auto& Fixture : FixtureRegions)
                {
                    const int32 Slot = Fixture.Key;
                    auto* Save = NewObject<UICSaveGame>();
                    Save->Slot = Slot; Save->SavedAt = FDateTime::UtcNow() - FTimespan::FromDays(1);
                    Save->WorldState.bPlayerCreated = true; Save->WorldState.PlayerName = TEXT("이전 여행자");
                    const FName Region = Fixture.Value;
                    const auto* Layer = WorldMap->Layers.FindByPredicate([Region](const FICMapLayerDefinition& Value) { return Value.RegionID == Region; });
                    if (!Test->TestNotNull(TEXT("Regional terrain capture"), Layer)) return true;
                    Save->WorldState.PlayerPosition = FVector(Layer->WorldOriginCm, 120.);
                    Save->Clock.PlaySecond = Slot == 1 ? 7898. : 15615.;
                    if (bSavePresentationOnly && Slot == 0)
                    {
                        Save->WorldState.PlayerName = TEXT("민서");
                        Save->SavedAt = FDateTime(2026, 12, 7, 17, 33);
                        Save->Clock.PlaySecond = 26650.;
                    }
                    Save->WorldState.FirstSkill = TEXT("SKL_TEST");
                    FICCharacterState Player; Player.CharacterId = UICWorldStateSubsystem::PlayerId();
                    Player.Kind = EICCharacterKind::Player; Save->WorldState.Characters.Add(Player.CharacterId, Player);
                    TArray<uint8> Bytes;
                    Test->TestTrue(TEXT("Encode existing save fixture"), UICSaveGame::EncodeForFile(Save, Bytes));
                    Test->TestTrue(TEXT("Write isolated save fixture"), FFileHelper::SaveArrayToFile(Bytes, *Saves->GetSlotPath(Slot)));
                    if (Slot == 1) ManualBytes = Bytes;
                }
                bSeededSaves = true;
                PC->RefreshSaveSlots();
                const auto SavesBeforeNewGame = Saves->GetSlotList();
                Test->TestTrue(TEXT("Existing auto save is valid before new game"), SavesBeforeNewGame[0].bValid);
                Test->TestEqual(TEXT("An old manual save uses its actual coastal region"), SavesBeforeNewGame[1].RegionID, FName(TEXT("R09")));
                Test->TestEqual(TEXT("A slot with no reliable stored region uses its actual ruins region"), SavesBeforeNewGame[4].RegionID, FName(TEXT("R02")));
                Test->TestEqual(TEXT("The farmland outskirts resolve to their own region"), SavesBeforeNewGame[2].RegionID, FName(TEXT("R03")));
                if (bSavePresentationOnly)
                {
                    NextStage(30);
                    return false;
                }
                Menu->FocusDefaultAction();
                MovePointer(MenuGeometry.LocalToAbsolute(MenuGeometry.GetLocalSize() * .5));
                return false;
            }
            const TCHAR* Actions[] = {TEXT("BTN_Continue"), TEXT("BTN_Start"), TEXT("BTN_SaveList"),
                                      TEXT("BTN_Settings"), TEXT("BTN_Quit")};
            const TCHAR* Labels[] = {TEXT("이어하기"), TEXT("게임시작"), TEXT("불러오기"),
                                     TEXT("설정"), TEXT("그만하기")};
            float PreviousY = -1.f;
            for (int32 I = 0; I < UE_ARRAY_COUNT(Actions); ++I)
            {
                auto* Button = CastChecked<UButton>(Menu->GetWidgetFromName(Actions[I]));
                Test->TestTrue(TEXT("Every title action is clickable"), Button->GetIsEnabled());
                Test->TestEqual(TEXT("Localized action text is retained for accessibility"),
                                CastChecked<UTextBlock>(Button->GetContent())->GetText().ToString(), FString(Labels[I]));
                Test->TestEqual(TEXT("Visible action art is supplied by its texture"), Button->GetContent()->GetRenderOpacity(), 0.f);
                if (I < 3)
                {
                    const float Y = Button->GetCachedGeometry().GetAbsolutePosition().Y;
                    Test->TestTrue(TEXT("Primary title actions follow requested order"), Y > PreviousY);
                    PreviousY = Y;
                }
            }
            const auto* SettingsButton = CastChecked<UButton>(Menu->GetWidgetFromName(TEXT("BTN_Settings")));
            const auto* SettingsIcon = CastChecked<UImage>(Menu->GetWidgetFromName(TEXT("BTN_Settings_Icon")));
            auto* Brush = CastChecked<UImage>(Menu->GetWidgetFromName(TEXT("IMG_TitleSelection")))->GetDynamicMaterial();
            if (!Test->TestNotNull(TEXT("Title brush has an animated UI material"), Brush))
            {
                Cleanup();
                return true;
            }
            const auto SettingsGeometry = SettingsButton->GetCachedGeometry();
            const auto SettingsSize = SettingsGeometry.GetLocalSize();
            const auto SettingsPosition = SettingsGeometry.GetAbsolutePosition();
            auto* Quit = CastChecked<UButton>(Menu->GetWidgetFromName(TEXT("BTN_Quit")));
            const auto QuitGeometry = Quit->GetCachedGeometry();
            const auto QuitPosition = QuitGeometry.GetAbsolutePosition();
            auto* ExitCorner = CastChecked<UImage>(Menu->GetWidgetFromName(TEXT("IMG_TitleExitCorner")));
            const auto* ExitIcon = CastChecked<UImage>(Menu->GetWidgetFromName(TEXT("BTN_Quit_Icon")));
            Test->TestTrue(TEXT("Settings fits a larger circular badge"),
                           SettingsSize.X >= 96.f && FMath::IsNearlyEqual(SettingsSize.X, SettingsSize.Y));
            Test->TestNotNull(TEXT("Exit has a watercolor corner ornament"), ExitCorner->GetBrush().GetResourceObject());
            const auto& QuitStyle = Quit->GetStyle();
            Test->TestTrue(TEXT("Exit has no button backdrop"), QuitStyle.Normal.DrawAs == ESlateBrushDrawType::NoDrawType &&
                           QuitStyle.Hovered.DrawAs == ESlateBrushDrawType::NoDrawType);
            Test->TestTrue(TEXT("Settings is above quit on the right"), SettingsPosition.Y < QuitPosition.Y);
            Test->TestTrue(TEXT("Settings is right of the primary title actions"), SettingsPosition.X >
                           Menu->GetWidgetFromName(TEXT("BTN_Start"))->GetCachedGeometry().GetAbsolutePosition().X);
            if (TitleHoverStep == 0)
            {
                Test->TestEqual(TEXT("Default focus on Continue leaves the brush hidden"),
                                Selection->GetVisibility(), ESlateVisibility::Collapsed);
                const auto* ContinueSlot = CastChecked<UCanvasPanelSlot>(Menu->GetWidgetFromName(Actions[0])->Slot);
                Test->TestEqual(TEXT("Title actions start at the upper-left position"),
                                ContinueSlot->GetPosition(), FVector2D(35, 371));
                Capture(Client, TEXT("00_Title_WithSave"));
            }
            else if (TitleHoverStep <= 3)
            {
                Test->TestEqual(TEXT("Pointer shows the brush over a primary action"),
                                Selection->GetVisibility(), ESlateVisibility::HitTestInvisible);
                const auto* Slot = CastChecked<UCanvasPanelSlot>(Selection->Slot);
                const auto* ActionSlot = CastChecked<UCanvasPanelSlot>(Menu->GetWidgetFromName(Actions[TitleHoverStep - 1])->Slot);
                Test->TestEqual(TEXT("Brush stays centered on the hovered row"), Slot->GetPosition() + Slot->GetSize() * .5,
                                ActionSlot->GetPosition() + ActionSlot->GetSize() * .5);
                const float Progress = Brush->K2_GetScalarParameterValue(TEXT("RevealProgress"));
                if (TitleHoverStep == 1)
                {
                    if (BrushCaptureIndex == 0)
                        Test->TestTrue(TEXT("Blue brush begins at the left edge"), Progress < .25f);
                    const float FrameThresholds[] = {-.1f, .13f, .30f, .47f, .64f, .81f, .98f};
                    if (BrushCaptureIndex < UE_ARRAY_COUNT(FrameThresholds) && Progress >= FrameThresholds[BrushCaptureIndex])
                    {
                        if (FParse::Param(FCommandLine::Get(), TEXT("ICCaptureTitleBrush")))
                            Capture(Client, FString::Printf(TEXT("TitleBrush_%02d"), BrushCaptureIndex));
                        ++BrushCaptureIndex;
                    }
                    if (Progress < 1.09f)
                        return false;
                    Test->TestTrue(TEXT("Blue brush completes its reveal"), Progress >= 1.09f);
                    Capture(Client, TEXT("00_Title_ContinueHover"));
                }
                else
                {
                    Test->TestTrue(TEXT("Moving to a different row restarts the reveal"), Progress < .25f);
                }
            }
            if (TitleHoverStep <= 3)
            {
                const auto Target = Menu->GetWidgetFromName(Actions[TitleHoverStep])->GetCachedGeometry();
                MovePointer(Target.LocalToAbsolute(Target.GetLocalSize() * .5));
                ++TitleHoverStep;
                return false;
            }
            Test->TestTrue(TEXT("Settings button is hovered"), SettingsButton->IsHovered());
            Test->TestEqual(TEXT("Hovering Settings clears the primary brush"),
                            Selection->GetVisibility(), ESlateVisibility::Collapsed);
            const auto& HoverBrush = SettingsButton->GetStyle().Hovered;
            Test->TestTrue(TEXT("Hovered settings has a rounded orange rim"),
                           HoverBrush.DrawAs == ESlateBrushDrawType::RoundedBox && HoverBrush.OutlineSettings.Width > 0 &&
                           HoverBrush.OutlineSettings.Color.GetSpecifiedColor().ToFColorSRGB() == FColor(255, 155, 54));
            Test->TestTrue(TEXT("Settings icon changes color on hover"), SettingsIcon->GetColorAndOpacity() != FLinearColor::White);
            Capture(Client, TEXT("00_Title_SettingsHover"));
            MovePointer(QuitGeometry.LocalToAbsolute(QuitGeometry.GetLocalSize() * .5f));
            Test->TestTrue(TEXT("Settings icon returns to its original color"), SettingsIcon->GetColorAndOpacity() == FLinearColor::White);
            Test->TestTrue(TEXT("Pointer over Exit activates its hover state"), Quit->IsHovered());
            Test->TestTrue(TEXT("Exit watercolor changes color on hover"), ExitCorner->GetColorAndOpacity() != FLinearColor::White);
            Test->TestTrue(TEXT("Exit icon stays white on hover"), ExitIcon->GetColorAndOpacity() == FLinearColor::White);
            Capture(Client, TEXT("00_Title_ExitHover"));
            if (!Click(Client, CastChecked<UButton>(Menu->GetWidgetFromName(TEXT("BTN_SaveList"))))) return false;
            Test->TestTrue(TEXT("Exit watercolor returns to its original color"), ExitCorner->GetColorAndOpacity() == FLinearColor::White);
            Test->TestEqual(TEXT("Save list opens from title"), PC->Menu, FString(TEXT("Load")));
            PC->CloseSessionMenu();
            Test->TestEqual(TEXT("Save list close returns to title"), PC->Menu, FString(TEXT("MainMenu")));
            NextStage(8);
            return false;
        }
        if (Stage == 8)
        {
            if (FPlatformTime::Seconds() - StageAt < .3) return false;
            TArray<UUserWidget*> Widgets;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICMainMenuWidget::StaticClass(), false);
            UICMainMenuWidget* Menu = nullptr;
            for (auto* Widget : Widgets)
                if (auto* Candidate = Cast<UICMainMenuWidget>(Widget))
                    if (Candidate->IsActivated()) Menu = Candidate;
            if (!Menu) return false;
            if (!Click(Client, CastChecked<UButton>(Menu->GetWidgetFromName(TEXT("BTN_Settings"))))) return false;
            Test->TestTrue(TEXT("Title settings opens existing options"), PC->Menu == TEXT("Settings") && PC->SettingsScreen);
            PC->CloseSessionMenu();
            Test->TestEqual(TEXT("Closing title settings returns to title"), PC->Menu, FString(TEXT("MainMenu")));
            NextStage(9);
            return false;
        }
        if (Stage == 9)
        {
            if (FPlatformTime::Seconds() - StageAt < .3) return false;
            TArray<UUserWidget*> Widgets;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICMainMenuWidget::StaticClass(), false);
            UICMainMenuWidget* Menu = nullptr;
            for (auto* Widget : Widgets)
                if (auto* Candidate = Cast<UICMainMenuWidget>(Widget))
                    if (Candidate->IsActivated()) Menu = Candidate;
            if (!Menu) return false;
            auto* Start = Cast<UButton>(Menu->GetWidgetFromName(TEXT("BTN_Start")));
            if (!Start)
            {
                Test->AddError(TEXT("Start button missing"));
                Cleanup();
                return true;
            }
            Start->SetUserFocus(PC);
            PressKey(EKeys::W);
            Test->TestTrue(TEXT("W selects the preceding title action"),Menu->GetWidgetFromName(TEXT("BTN_Continue"))->HasUserFocus(PC));
            PressKey(EKeys::S);
            Test->TestTrue(TEXT("S selects the next title action"),Start->HasUserFocus(PC));
            PressKey(EKeys::F);
            Test->TestEqual(TEXT("G opens character creation from focused title button"),PC->Menu,FString(TEXT("Create")));
            NextStage(10);
            return false;
        }
        if (Stage == 15)
        {
            if (FPlatformTime::Seconds() - StageAt < .3) return false;
            auto* Wizard = PC->CharacterCreateScreen.Get();
            if (!Wizard) return false;
            auto* Next = CastChecked<UButton>(Wizard->GetWidgetFromName(TEXT("BTN_Next")));
            Test->TestFalse(TEXT("A name alone cannot advance without choosing a gender"), Next->GetIsEnabled());
            auto* MaleButton = Cast<UButton>(Wizard->GetWidgetFromName(TEXT("BTN_Gender0")));
            auto* FemaleButton = Cast<UButton>(Wizard->GetWidgetFromName(TEXT("BTN_Gender1")));
            if (!Test->TestNotNull(TEXT("Male portrait button"), MaleButton) ||
                !Test->TestNotNull(TEXT("Female portrait button"), FemaleButton))
            { Cleanup(); return true; }
            if (!Click(Client, MaleButton)) return false;
            auto* Male = Wizard->GetWidgetFromName(TEXT("GenderSelected0"));
            auto* Female = Wizard->GetWidgetFromName(TEXT("GenderSelected1"));
            if (!Test->TestNotNull(TEXT("Male selection highlight"), Male) ||
                !Test->TestNotNull(TEXT("Female selection highlight"), Female))
            { Cleanup(); return true; }
            Test->TestTrue(TEXT("Selecting male highlights the male portrait"), Male->IsVisible() && !Female->IsVisible());
            Capture(Client, TEXT("01_Name_Male"));
            if (!Click(Client, FemaleButton)) return false;
            Test->TestTrue(TEXT("Selecting female moves the highlight"), Female->IsVisible() && !Male->IsVisible());
            Test->TestEqual(TEXT("Choosing gender stays on the combined screen"), Wizard->GetStep(), 0);
            Test->TestTrue(TEXT("Name and gender allow starting questions"), Next->GetIsEnabled());
            const auto& NameStyle = CastChecked<UEditableTextBox>(Wizard->GetWidgetFromName(TEXT("EDIT_Name")))->GetWidgetStyle();
            Test->TestEqual(TEXT("Typing a name leaves the textured frame visible"), NameStyle.BackgroundImageFocused.DrawAs.GetValue(), ESlateBrushDrawType::NoDrawType);
            Capture(Client, TEXT("01_Name"));
            if (!Click(Client, Next)) return false;
            NextStage(12); return false;
        }
        if (Stage >= 16 && Stage <= 18)
        {
            if (FPlatformTime::Seconds() - StageAt < .3) return false;
            auto* Wizard = PC->CharacterCreateScreen.Get();
            if (!Wizard) return false;
            auto* Keyboard = Wizard->GetWidgetFromName(TEXT("NameKeyboard"));
            auto* Name = CastChecked<UEditableTextBox>(Wizard->GetWidgetFromName(TEXT("EDIT_Name")));
            const FKey Accept = UICGameUserSettings::GamepadFaceKey(3);
            if (Stage == 16)
            {
                Test->TestTrue(TEXT("Controller input opens the name keyboard"), Keyboard && Keyboard->IsVisible());
                const auto ChooseVirtualKey = [&](int32 Index)
                {
                    auto* Key = Wizard->GetWidgetFromName(FName(*FString::Printf(TEXT("NameKey%d"), Index)));
                    Key->SetUserFocus(PC);
                    FICKeyboardTestAccess::Sync(Wizard);
                    PressKey(Accept);
                };
                for (int32 Index : {14, 17, 11})
                    ChooseVirtualKey(Index);
                Test->TestEqual(TEXT("Gamepad keyboard composes Hangul without OS IME"), Flow->Answers.Name, FString(TEXT("한")));
                PressKey(EKeys::Gamepad_LeftShoulder);
                ChooseVirtualKey(0);
                Test->TestEqual(TEXT("English name keys work with the controller"), Flow->Answers.Name, FString(TEXT("한q")));
                NextStage(17);
                return false;
            }
            if (Stage == 17)
            {
                Capture(Client, TEXT("01_Name_Gamepad"));
                PressKey(EKeys::LeftShift);
                NextStage(18);
                return false;
            }
            Test->TestTrue(TEXT("Returning to physical input hides the name keyboard"), Keyboard && !Keyboard->IsVisible());
            Test->TestEqual(TEXT("Changing input devices preserves the name"), Flow->Answers.Name, FString(TEXT("한q")));
            Test->TestTrue(TEXT("Physical input focus returns to the name field"), Name->HasKeyboardFocus() || Name->HasFocusedDescendants());
            Name->SetText(FText::GetEmpty());
            for (TCHAR Character : FString(TEXT("테스트여행자")))
                FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(Character, FModifierKeysState(), 0, false));
            Test->TestEqual(TEXT("Typed name reaches creation state"), Flow->Answers.Name, FString(TEXT("테스트여행자")));
            NextStage(15);
            return false;
        }
        if (Stage >= 10 && Stage <= 14)
        {
            if (FPlatformTime::Seconds() - StageAt < .3) return false;
            auto* Wizard = PC->CharacterCreateScreen.Get();
            if (!Wizard)
            {
                Test->AddError(TEXT("Start did not show questionnaire"));
                Cleanup();
                return true;
            }
            const int32 Question = Stage - 10;
            if (!Test->TestEqual(TEXT("Question advances exactly once"), Wizard->GetStep(), Question))
            { Cleanup(); return true; }
            for (const auto* Name : {TEXT("TXT_Detail"), TEXT("BTN_Back")})
                Test->TestNull(TEXT("Obsolete detail and back controls removed"), Wizard->GetWidgetFromName(Name));
            auto* Progress=Cast<UTextBlock>(Wizard->GetWidgetFromName(TEXT("TXT_Step")));
            if(Test->TestNotNull(TEXT("Creation stage caption is present"),Progress))
                Test->TestEqual(TEXT("Creation stage caption is visible"),Progress->GetVisibility(),ESlateVisibility::HitTestInvisible);
            auto* Prompt = CastChecked<UTextBlock>(Wizard->GetWidgetFromName(TEXT("TXT_Question")));
            Test->TestEqual(TEXT("Question uses the existing string table"),Prompt->GetText().ToString(),ICFrontendLayout::Text(*FString::Printf(TEXT("Question%d"),Question+1)).ToString());
            Wizard->Back();
            Test->TestEqual(TEXT("Back cannot reverse creation"), Wizard->GetStep(), Question);
            if (Question == 0)
            {
                auto* CreationMusic=World->GetSubsystem<UICBGMSubsystem>();CreationMusic->Tick(1.f);
                Test->TestEqual(TEXT("Creation uses its editable music row"),CreationMusic->GetCurrentMusicRow(),FName(TEXT("BGM_CharacterCreate")));
                auto* Keyboard = Wizard->GetWidgetFromName(TEXT("NameKeyboard"));
                auto* Next = CastChecked<UButton>(Wizard->GetWidgetFromName(TEXT("BTN_Next")));
                Test->TestTrue(TEXT("Keyboard and mouse entry starts with no virtual keyboard"), Keyboard && !Keyboard->IsVisible());
                Test->TestFalse(TEXT("Empty name cannot advance"), Next->GetIsEnabled());
                Test->TestEqual(TEXT("Continue button caption"), CastChecked<UTextBlock>(Next->GetContent())->GetText().ToString(), FString(TEXT("다음")));
                PressKey(EKeys::Gamepad_DPad_Down);
                NextStage(16);
                return false;
            }
            else
            {
                auto* Pages = Cast<UWidgetSwitcher>(Wizard->GetWidgetFromName(TEXT("CreationPages")));
                if (!Test->TestNotNull(TEXT("Character creation has separate pages"), Pages))
                { Cleanup(); return true; }
                Test->TestEqual(TEXT("Only the math page is active while answering"), Pages->GetActiveWidgetIndex(), 1);
                const int32 Answers[] = {0, 1, 1, 3, 0};
                const int32 Choice = Answers[Question];
                const FVector2D Outside = Wizard->GetCachedGeometry().LocalToAbsolute(FVector2D(30, 30));
                MovePointer(Outside);
                for (int32 I = 0; I < (Question == 1 ? 2 : 4); ++I)
                {
                    auto* Button = CastChecked<UButton>(Wizard->GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Choice%d"), I))));
                    auto* Caption = CastChecked<UTextBlock>(Button->GetContent());
                    Test->TestTrue(TEXT("Choice caption is a single line"), !Caption->GetAutoWrapText() && Caption->GetWrapTextAt() == 0.f);
                    Test->TestTrue(TEXT("Choice fits inside its button"), Caption->GetDesiredSize().X <= Button->GetCachedGeometry().GetLocalSize().X);
                    if (Question > 1)
                        Test->TestEqual(TEXT("Choice uses current StringTable label"), Caption->GetText().ToString(), Flow->GetOption(Question, I).Label.ToString());
                    Test->TestFalse(TEXT("An answer starts without mouse hover"), Button->IsHovered());
                    const FButtonStyle& Style = Button->GetStyle();
                    Test->TestTrue(TEXT("Keyboard focus does not apply the gold hover fill"),
                        Style.Normal.TintColor.GetSpecifiedColor().B > Style.Hovered.TintColor.GetSpecifiedColor().B + .4f);
                }
                Capture(Client, FString::Printf(TEXT("%02d_Question"), Question + 1));
                if (Question == 2)
                {
                    auto* Hovered = CastChecked<UButton>(Wizard->GetWidgetFromName(TEXT("BTN_Choice3")));
                    const FGeometry& Geometry = Hovered->GetCachedGeometry();
                    MovePointer(Geometry.LocalToAbsolute(Geometry.GetLocalSize() * .5f));
                    Test->TestTrue(TEXT("Hover follows the actual pointer instead of initial focus"), Hovered->IsHovered());
                    Capture(Client, TEXT("03_Question_Hover"));
                    MovePointer(Outside);
                }
                auto* Answer = CastChecked<UButton>(Wizard->GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Choice%d"), Choice))));
                Answer->SetUserFocus(PC);PressKey(Question%2?EKeys::F:EKeys::G);
            }
            if (Question == 4)
            {
                Test->TestEqual(TEXT("Last answer immediately shows loading"),Flow->Phase,EICGameFlowPhase::Loading);
                NextStage(1);
            }
            else NextStage(Stage + 1);
            return false;
        }
        if (Stage == 1)
        {
            if (Flow->Phase == EICGameFlowPhase::Loading && !Flow->bPendingNewGame && !bCapturedQuizRotation)
            {
                TArray<UUserWidget*> Loaders;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Loaders, UICLoadingWidget::StaticClass(), false);
                if (!Loaders.ContainsByPredicate([](const UUserWidget* Loader) {
                    return Loader->IsVisible() && Loader->GetCachedGeometry().GetLocalSize().X > 1;
                }))
                    return false;
                if (QuizLoadingFirst == 0)
                {
                    auto* Music = World->GetSubsystem<UICBGMSubsystem>();
                    Music->Tick(1.f);
                    Test->TestEqual(TEXT("Loading after the last answer is silent"), Music->GetCurrentMusicRow(), NAME_None);
                    QuizLoadingFirst = FPlatformTime::Seconds();
                    Capture(Client, TEXT("Loading_After_Quiz_01"));
                }
                else if (FPlatformTime::Seconds() - QuizLoadingFirst >= .28)
                {
                    bCapturedQuizRotation = true;
                    Capture(Client, TEXT("Loading_After_Quiz_02"));
                }
                return false;
            }
            if (Flow->Phase == EICGameFlowPhase::Failed)
            {
                Test->AddError(Flow->LastError);
                Cleanup();
                return true;
            }
            if (Flow->Phase != EICGameFlowPhase::Playing || !PC->bCreated)
                return false;
            for (auto& Volume : World->GetPostProcessVolumeIterator())
            {
                const auto Properties = Volume.GetProperties();
                if (!Properties.bIsEnabled || !Properties.bIsUnbound || Properties.BlendWeight <= 0 || !Properties.Settings)
                    continue;
                for (const auto& Blend : Properties.Settings->WeightedBlendables.Array)
                    if (auto* Material = Cast<UMaterialInterface>(Blend.Object.Get()); Material && Blend.Weight > 0)
                        Test->TestTrue(TEXT("Farm underwater distortion never covers the whole world"),
                            Material->GetBaseMaterial()->GetFName() != TEXT("PPM_RiverUnderwaterSharpLine"));
            }
            auto* Music = World->GetSubsystem<UICBGMSubsystem>();
            Test->TestEqual(TEXT("World music starts at the completed reveal"), Music->GetCurrentMusicRow(),
                            Music->ResolveMusicRow(PC->GetPawn()->GetActorLocation(), PC->bInCombat));
            Test->TestTrue(TEXT("Finishing the story presents a painted loading screen before travel"),bSawStoryLoading);
            Test->TestTrue(TEXT("Loading cover remains after save while the character is prepared"),bSawCharacterPreparation);
            if (GetDefault<UICGameFlowSettings>()->bUseScenarioPrologue)
            {
                Test->TestTrue(TEXT("Captured two frames of the loading screen after the last answer"), bCapturedQuizRotation);
                Test->TestTrue(TEXT("Post-story loading remains visible long enough to read"),StoryLoadingLast-StoryLoadingFirst>=.8);
                Test->TestTrue(TEXT("Animation is evaluated before the first world reveal"),bSawPreparedReveal);
            }
            Capture(Client,bSkipRun?TEXT("Startup_Pose_After_H"):TEXT("Startup_Pose_After_G"));
            Test->TestFalse(TEXT("Title replaced by gameplay map"), PC->IsMainMenuLevel());
            Test->TestEqual(TEXT("Gameplay uses the configured play map"), UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()), GetDefault<UICGameFlowSettings>()->PlayMap.GetLongPackageName());
            Test->TestTrue(TEXT("Playable pawn possessed"), PC->GetPawn() != nullptr);
            Test->TestTrue(TEXT("Gameplay input unlocked"), PC->Menu.IsEmpty() && !World->IsPaused());
            const auto Snapshot = PC->GetWorldState()->ExportState();
            Test->TestEqual(TEXT("Answers survive map travel"), Snapshot.CreationAnswers.Music, 3);
            Test->TestEqual(TEXT("Gender follows answer"), PC->Preset, 1);
            Test->TestEqual(TEXT("No NPC fabricated for unconfigured choice"), Snapshot.CreationAnswers.Story, 1);
            Test->TestEqual(TEXT("Three correct answers grant the mage staff"), PC->GetInventory()->GetSelectedWeaponFamily(),
                            EICWeaponFamily::Staff);
            Test->TestEqual(TEXT("New game starts with empty hands"), PC->GetInventory()->GetEquippedWeaponFamily(),
                            EICWeaponFamily::None);
            Test->TestTrue(TEXT("Starting weapon is owned but put away"), Snapshot.Inventory.bWeaponSheathed);
            Test->TestTrue(TEXT("Initial auto save completed"),
                           PC->GetSaves()->GetSlotList()[0].bValid && !PC->GetSaves()->bSaving);
            Test->TestNotNull(TEXT("HUD mounted"), PC->Screen.Get());
            Test->TestEqual(TEXT("New game replaced the auto save"), PC->GetSaves()->GetSlotList()[0].PlayerName, FString(TEXT("테스트여행자")));
            TArray<uint8> CurrentManual;
            FFileHelper::LoadFileToArray(CurrentManual, *PC->GetSaves()->GetSlotPath(1));
            Test->TestTrue(TEXT("New game preserves manual save bytes"), CurrentManual == ManualBytes);
            PC->HandleInputCommand(EICInputCommand::Menu);
            PausedAt = PC->GetTime()->GetClock().PlaySecond;
            StageAt = FPlatformTime::Seconds();
            Stage = 2;
            return false;
        }
        if (Stage == 2)
        {
            if(FPlatformTime::Seconds()-StageAt<.25)return false;
            Test->TestEqual(TEXT("Pause freezes PlayClock"),PC->GetTime()->GetClock().PlaySecond,PausedAt);
            auto* CurrentMenu=Cast<UICGameMenuWidget>(PC->Screen->GetWidgetFromName(TEXT("GameMenu")));
            if(!Test->TestNotNull(TEXT("Current tabbed gameplay menu mounted"),CurrentMenu)){Cleanup();return true;}
            Test->TestTrue(TEXT("Menu cursor is visible"),PC->bShowMouseCursor);
            Capture(Client,TEXT("Morpheus_Menu"));
            CurrentMenu->SelectTab(TEXT("Settings"));CurrentMenu->NavigationArea=1;CurrentMenu->SettingsActionIndex=0;
            Test->TestTrue(TEXT("G confirms the selected menu action"),CurrentMenu->HandleMenuKey(EKeys::G));
            Test->TestTrue(TEXT("G resumes gameplay"),PC->Menu.IsEmpty()&&!World->IsPaused());
            PC->HandleInputCommand(EICInputCommand::Menu);
            CurrentMenu->SelectTab(TEXT("Settings"));CurrentMenu->NavigationArea=1;CurrentMenu->SettingsActionIndex=0;
            Test->TestTrue(TEXT("F confirms the selected menu action"),CurrentMenu->HandleMenuKey(EKeys::F));
            Test->TestTrue(TEXT("F resumes gameplay"),PC->Menu.IsEmpty()&&!World->IsPaused());
            PC->SetMenu(TEXT("Settings"));
            NextStage(36);return false;
        }
        if(Stage==36)
        {
            if(FPlatformTime::Seconds()-StageAt<.3)return false;
            auto* Settings=PC->SettingsScreen.Get();
            if(!Test->TestNotNull(TEXT("Morpheus options screen opens"),Settings)){Cleanup();return true;}
            auto* Toggle=CastChecked<UCheckBox>(Settings->GetWidgetFromName(TEXT("OPTION_bAutoSelectTarget")));
            const bool PreviousToggle=Toggle->IsChecked();PressKey(EKeys::F);
            Test->TestEqual(TEXT("Actual F event toggles the selected setting"),Toggle->IsChecked(),!PreviousToggle);
            PressKey(EKeys::W);PressKey(EKeys::D);PressKey(EKeys::S);
            Capture(Client,TEXT("Morpheus_Settings"));
            PressKey(EKeys::Escape);
            Test->TestTrue(TEXT("ESC closes options and releases gameplay"),PC->Menu.IsEmpty()&&!World->IsPaused());
            StartPosition=PC->GetPawn()->GetActorLocation();MovementStartedAt=World->GetTimeSeconds();NextStage(3);return false;
        }
        if (Stage == 3)
        {
            PC->GetPawn()->AddMovementInput(FVector::ForwardVector, 1.f);
            // Loading and shader work can consume wall time without advancing
            // the resumed world. Allow actual gameplay ticks before checking movement.
            if (World->GetTimeSeconds() - MovementStartedAt < .35)
                return false;
            Test->TestTrue(TEXT("Gameplay movement accepts input after reveal"),PC->Menu.IsEmpty()&&!World->IsPaused()&&PC->bCreated&&!PC->IsMoveInputIgnored());
            if(auto* Player=Cast<AICPlayerCharacter>(PC->GetPawn()))
                Test->TestTrue(TEXT("The character movement speed is unlocked"),Player->GetCharacterMovement()->MaxWalkSpeed>0);
            Test->TestFalse(TEXT("Cursor returns to gameplay"), PC->bShowMouseCursor);
            PressKey(EKeys::N);
            Test->TestTrue(TEXT("N does not open the retired village map"),PC->Menu.IsEmpty());
            if (FParse::Param(FCommandLine::Get(), TEXT("ICCaptureHUD")) && PC->Screen)
            {
                if (!bPreparedHUDCapture)
                {
                    bPreparedHUDCapture = true;
                    const FName Party[] = {TEXT("NPC_R01_002"), TEXT("NPC_R01_008"), TEXT("NPC_R01_011")};
                    auto* State = PC->GetWorldState();
                    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Party); ++Index)
                    {
                        Test->TestTrue(TEXT("HUD capture NPC affinity set"), State->SetAffinity(Party[Index], 300));
                        Test->TestTrue(TEXT("HUD capture NPC joins the temporary party"), State->SetPartySlot(Party[Index], Index));
                    }
                    return false;
                }
                auto* Region = Cast<UTextBlock>(PC->Screen->GetWidgetFromName(TEXT("TXT_HUDRegion")));
                Test->TestTrue(TEXT("HUD displays the loaded minimap region name"), Region && Region->GetText().ToString().Contains(TEXT("R01")));
                if (auto* Card = Cast<UICCharacterStatusWidget>(PC->Screen->GetWidgetFromName(TEXT("HUD_PlayerStatus"))))
                {
                    auto Snapshot = PC->GetPlayerSnapshot();
                    auto* Definitions = GI->GetSubsystem<UICDefinitionSubsystem>();
                    const double Now = PC->GetTime()->GetClock().PlaySecond;
                    TArray<FName> IDs; Definitions->GetDefinitionIDs(EICDefinitionType::StatusEffect, IDs);
                    for (int32 Index = 0; Index < FMath::Min(2, IDs.Num()); ++Index)
                    {
                        auto& Effect = Snapshot.Combat.Effects.AddDefaulted_GetRef();
                        Effect.InstanceID = FGuid::NewGuid();
                        Effect.EffectID = IDs[Index];
                        Effect.ExpiresAtPlaySecond = Now + 30.;
                        Effect.bHarmful = Index == 1;
                    }
                    Card->UpdateStatusEffects(Snapshot, PC->GetWorldState()->ExportState(), Definitions, Now);
                    Card->UpdateSkillCooldown(true, .5f, 6.8);
                }
            }
            Capture(Client,TEXT("Gameplay_After_Reveal"));
            Test->TestTrue(TEXT("Initial save loads through save service"), PC->GetSaves()->LoadSlot(0));
            Test->TestEqual(TEXT("Questionnaire retained on load"),
                            PC->GetWorldState()->ExportState().CreationAnswers.Happiness, 0);
            Flow->ReturnToTitle(PC);
            NextStage(4);
            return false;
        }
        if (Stage == 4)
        {
            if (!PC->IsMainMenuLevel()) return false;
            TArray<UUserWidget*> Widgets;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICMainMenuWidget::StaticClass(), false);
            UICMainMenuWidget* Menu = nullptr;
            for (auto* Widget : Widgets)
                if (auto* Candidate = Cast<UICMainMenuWidget>(Widget))
                    if (Candidate->IsActivated()) Menu = Candidate;
            if (!Menu) return false;
            Test->TestTrue(TEXT("Continue is enabled after returning to title"),
                           CastChecked<UButton>(Menu->GetWidgetFromName(TEXT("BTN_Continue")))->GetIsEnabled());
            if (!Click(Client, CastChecked<UButton>(Menu->GetWidgetFromName(TEXT("BTN_Continue"))))) return false;
            Test->TestEqual(TEXT("Continue covers the title before reading the latest save"), PC->Menu, FString(TEXT("Loading")));
            NextStage(5);
            return false;
        }
        if (Stage == 5)
        {
            if (PC->IsMainMenuLevel() || !PC->bCreated || !PC->GetPawn() || Flow->Phase != EICGameFlowPhase::Playing) return false;
            Test->TestEqual(TEXT("Continue loads the newest valid save"), PC->PlayerName, FString(TEXT("테스트여행자")));
            Test->TestEqual(TEXT("Continue restores playing flow"), Flow->Phase, EICGameFlowPhase::Playing);
            Test->TestTrue(TEXT("Continue unlocks gameplay"), PC->Menu.IsEmpty() && !World->IsPaused());
            Flow->ReturnToTitle(PC);
            NextStage(30);
            return false;
        }
        if (Stage == 30 || Stage == 35)
        {
            if (!PC->IsMainMenuLevel()) return false;
            TArray<UUserWidget*> Widgets;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICMainMenuWidget::StaticClass(), false);
            UICMainMenuWidget* Menu = nullptr;
            for (auto* Widget : Widgets)
                if (auto* Candidate = Cast<UICMainMenuWidget>(Widget))
                    if (Candidate->IsActivated()) Menu = Candidate;
            if (!Menu) return false;
            if (!Click(Client, CastChecked<UButton>(Menu->GetWidgetFromName(TEXT("BTN_SaveList"))))) return false;
            const FGeometry MenuGeometry = Menu->GetCachedGeometry();
            MovePointer(MenuGeometry.LocalToAbsolute(MenuGeometry.GetLocalSize() * FVector2D(.95, .93)));
            NextStage(31);
            return false;
        }
        if ((Stage >= 31 && Stage <= 33) || Stage == 38 || Stage == 39)
        {
            if (FPlatformTime::Seconds() - StageAt < .3) return false;
            TArray<UUserWidget*> Widgets;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICSaveLoadWidget::StaticClass(), false);
            UICSaveLoadWidget* List = nullptr;
            for (auto* Widget : Widgets)
                if (auto* Candidate = Cast<UICSaveLoadWidget>(Widget))
                    if (Candidate->GetParent() || Candidate->IsInViewport()) List = Candidate;
            if (!List) return false;
            Test->TestEqual(TEXT("Title save list stays in load mode"), PC->GetSessionMenu(), FString(TEXT("Load")));
            if (Stage == 38)
            {
                PC->SelectSessionSlot(2);
                const FGeometry ListGeometry = List->GetCachedGeometry();
                MovePointer(ListGeometry.LocalToAbsolute(ListGeometry.GetLocalSize() * FVector2D(.95, .93)));
                NextStage(39);
                return false;
            }
            if (Stage == 39)
            {
                auto* Deck = CastChecked<UPanelWidget>(List->GetWidgetFromName(TEXT("IC_SaveLoad_CardDeck")));
                auto* Center = CastChecked<UICSaveSlotWidget>(Deck->GetChildAt(1));
                const auto* Label = CastChecked<UTextBlock>(Center->GetWidgetFromName(TEXT("SaveCardRegion")));
                const auto* Fit = Center->GetWidgetFromName(TEXT("SaveCardRegionNameFit"));
                Test->TestEqual(TEXT("The wide label shows the full long village name"), Label->GetText().ToString(),
                    ICSavePreviewUI::Location(PC->SaveSlots[2]).ToString());
                Test->TestTrue(TEXT("The long village name fits on one line inside the nameplate"), !Label->GetAutoWrapText() &&
                    Label->GetCachedGeometry().GetLayoutBoundingRect().Right <= Fit->GetCachedGeometry().GetLayoutBoundingRect().Right + 1);
                Capture(Client, TEXT("SaveSlotLongRegion"));
                PC->SelectSessionSlot(1);
                NextStage(32);
                return false;
            }
            if (Stage == 31 || Stage == 32)
            {
                if (!bCheckedSaveBack)
                {
                    Test->TestNotNull(TEXT("Back is a dedicated arrow icon"), List->GetWidgetFromName(TEXT("IMG_SaveBackArrow")));
                    if (!Click(Client, CastChecked<UButton>(List->GetWidgetFromName(TEXT("IC_SaveLoad_Close"))))) return false;
                    Test->TestEqual(TEXT("Clicking the arrow returns to title"), PC->Menu, FString(TEXT("MainMenu")));
                    bCheckedSaveBack = true;
                    NextStage(35);
                    return false;
                }
                const int32 Slot = Stage == 31 ? 1 : 0;
                TArray<UUserWidget*> Rows;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Rows,UICSaveSlotWidget::StaticClass(),false);
                const auto* Deck = List->GetWidgetFromName(TEXT("IC_SaveLoad_CardDeck"));
                if (Stage == 31)
                {
                    TSet<const UObject*> VisiblePhotos;
                    for (auto* Widget : Rows)
                    {
                        if (Widget->GetParent() != Deck) continue;
                        const auto* Photo = Cast<UImage>(Widget->GetWidgetFromName(TEXT("SaveCardThumbnail")));
                        if (Photo && Photo->GetBrush().GetResourceObject()) VisiblePhotos.Add(Photo->GetBrush().GetResourceObject());
                        const auto* Card = CastChecked<UICSaveSlotWidget>(Widget);
                        const auto* Time = CastChecked<UTextBlock>(Card->GetWidgetFromName(TEXT("SaveCardTime")));
                        const auto* Flag = CastChecked<UImage>(Card->GetWidgetFromName(TEXT("SaveCardAutoBadge")));
                        const auto* FlagText = CastChecked<UImage>(Card->GetWidgetFromName(TEXT("SaveCardAutoWordmark")));
                        Test->TestEqual(TEXT("Only the automatic save displays the banner"), Flag->IsVisible(), Card->GetSlotIndex() == 0);
                        if (Card->GetSlotIndex() == 0)
                            Test->TestEqual(TEXT("The Auto lettering uses its own texture"), GetNameSafe(FlagText->GetBrush().GetResourceObject()), FString(TEXT("T_IC_Save_AutoWordmark")));
                        if (PC->SaveSlots.IsValidIndex(Card->GetSlotIndex()))
                            Test->TestEqual(TEXT("Each occupied card displays just its elapsed time value"), Time->GetText().ToString(),
                                ICSavePreviewUI::PlayTime(PC->SaveSlots[Card->GetSlotIndex()]).ToString());
                    }
                    Test->TestEqual(TEXT("Carousel uses three separate photographs for occupied slots"), VisiblePhotos.Num(), 3);
                    Capture(Client, TEXT("SaveSlotSelection"));
                }
                UICSaveSlotWidget* Row = nullptr;
                for (auto* Widget : Rows)
                    if (auto* Candidate=Cast<UICSaveSlotWidget>(Widget); Candidate && Candidate->GetParent() == Deck
                        && Candidate->GetOwningPlayer()==PC && Candidate->GetSlotIndex()==Slot)
                    {
                        Row=Candidate;
                        break;
                    }
                if (!Row || !Click(Client, CastChecked<UButton>(Row->GetWidgetFromName(TEXT("IC_SaveSlot_Button"))))) return false;
                Test->TestEqual(TEXT("Clicking a saved row changes selected load slot"), PC->SelectedLoadSlot, Slot);
            }
            else
            {
                auto* Load = CastChecked<UButton>(List->GetWidgetFromName(TEXT("IC_SaveLoad_Load")));
                Test->TestTrue(TEXT("Selected save can be loaded"), Load->GetIsEnabled());
                if (bSavePresentationOnly)
                {
                    Cleanup();
                    return true;
                }
                if (!Click(Client, Load)) return false;
                Test->TestEqual(TEXT("Clicking title load shows loading before restoring the slot"), PC->Menu, FString(TEXT("Loading")));
            }
            NextStage(Stage == 31 ? 38 : Stage + 1);
            return false;
        }
        if (Stage == 34)
        {
            if (PC->IsMainMenuLevel() || !PC->bCreated || !PC->GetPawn() || Flow->Phase != EICGameFlowPhase::Playing) return false;
            Test->TestEqual(TEXT("Chosen title save restores the player"), PC->PlayerName, FString(TEXT("테스트여행자")));
            Test->TestTrue(TEXT("Chosen title save returns to active gameplay"), PC->Menu.IsEmpty() && !World->IsPaused());
            Cleanup();
            return true;
        }
        return false;
    }

private:
    FAutomationTestBase* Test;
    TWeakObjectPtr<UGameInstance> GI;
    int32 Stage = 0;
    int32 TitleHoverStep = 0;
    int32 BrushCaptureIndex = 0;
    bool bSeededSaves = false;
    bool bConfiguredEmptyTitle = false;
    bool bPreparedHUDCapture = false;
    bool bCheckedSaveBack = false;
    bool bSkipRun=false,bPartialSkip=false;
    bool bSavePresentationOnly = false;
    bool bSawStoryLoading=false;
    bool bSawCharacterPreparation=false,bSawPreparedReveal=false;
    bool bCapturedQuizRotation = false;
    double QuizLoadingFirst = 0;
    double StoryLoadingFirst=0,StoryLoadingLast=0;
    double MovementStartedAt=0;
    TArray<uint8> ManualBytes;
    double Started = 0, StageAt = 0, PausedAt = 0;
    FVector StartPosition = FVector::ZeroVector;
    void NextStage(int32 Value) { Stage = Value; StageAt = FPlatformTime::Seconds(); }
    void PressKey(FKey Key)
    {
        FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(Key,FModifierKeysState(),0,false,0,0));
        FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(Key,FModifierKeysState(),0,false,0,0));
    }
    void MovePointer(const FVector2D& Position)
    {
        auto& App = FSlateApplication::Get();
        const FVector2D Previous = App.GetCursorPos();
        App.SetCursorPos(Position);
        App.ProcessMouseMoveEvent(FPointerEvent(0, Position, Previous, TSet<FKey>{}, EKeys::Invalid, 0, FModifierKeysState()));
    }
    bool Click(UGameViewportClient* Client, UButton* Button)
    {
        const auto G = Button->GetCachedGeometry();
        if (G.GetLocalSize().X < 1 || G.GetLocalSize().Y < 1) return false;
        const FVector2D Position = G.LocalToAbsolute(G.GetLocalSize() * .5f);
        auto& App = FSlateApplication::Get(); MovePointer(Position);
        FPointerEvent Down(0, Position, Position, TSet<FKey>{EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0, FModifierKeysState()); App.ProcessMouseButtonDownEvent(Client->GetWindow()->GetNativeWindow(), Down);
        FPointerEvent Up(0, Position, Position, TSet<FKey>{}, EKeys::LeftMouseButton, 0, FModifierKeysState()); App.ProcessMouseButtonUpEvent(Up);
        return true;
    }
    void TestMenuButtons(AICPlayerController* PC, std::initializer_list<const TCHAR*> Visible)
    {
        for (const auto* Key : {TEXT("Party"), TEXT("Inventory"), TEXT("Quest"), TEXT("Codex"), TEXT("Settings"), TEXT("Resume"), TEXT("Save"), TEXT("Load"), TEXT("GameSettings"), TEXT("Quit")})
        {
            bool Expected = false;
            for (const auto* Entry : Visible) if (FCString::Strcmp(Key, Entry) == 0) Expected = true;
            auto* Button = CastChecked<UButton>(PC->Screen->GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_%s"), Key))));
            Test->TestEqual(TEXT("Only expected menu buttons are visible"), Button->GetVisibility() == ESlateVisibility::Visible, Expected);
        }
    }
    void Capture(UGameViewportClient* Client, const FString& Name)
    {
        TArray<FColor> Pixels; FIntVector Size;
        if (!FSlateApplication::Get().TakeScreenshot(Client->GetWindow().ToSharedRef(), Pixels, Size)) return;
        FString Folder;
        if (!FParse::Value(FCommandLine::Get(), TEXT("-ICFrontendCaptureDir="), Folder))
            Folder = FPaths::ProjectSavedDir() / TEXT("CreationMenuReview");
        IFileManager::Get().MakeDirectory(*Folder, true);
        for (auto& Pixel : Pixels) Pixel.A = 255;
        TArray64<uint8> PNG; FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Pixels, PNG);
        FFileHelper::SaveArrayToFile(PNG, *(Folder / Name + TEXT(".png")));
    }
    void Cleanup()
    {
        if (GI.IsValid())
            if (auto* Saves = GI->GetSubsystem<UICSaveSubsystem>())
                if (!Saves->bSaving)
                { for (int32 Slot : {0, 1, 2, 4}) Saves->DeleteSlot(Slot); }
    }
};
}

static bool StartFrontendPlaythrough(FAutomationTestBase* Test, bool bSavePresentationOnly)
{
    if (GEditor->PlayWorld)
    {
        Test->AddError(TEXT("Close the existing PIE session before running this test."));
        return false;
    }
    if (!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_Title"), false, true))
    {
        Test->AddError(TEXT("Could not open title map"));
        return false;
    }
    auto RestorePlayWindow = MakeShared<FICPlayWindowSettingsRestore>();
    auto Window = SNew(SWindow).ClientSize(FVector2D(1280, 720)).UseOSWindowBorder(false).CreateTitleBar(false);
    FSlateApplication::Get().AddWindow(Window);
    FRequestPlaySessionParams Params; Params.CustomPIEWindow = Window; Params.bAllowOnlineSubsystem = false;
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIEForAutomationCommand(Params));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FICPlaythroughCommand>(Test, false, bSavePresentationOnly));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    FAutomationTestFramework::Get().EnqueueLatentCommand(RestorePlayWindow);
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.5f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFrontendPlaythroughCheck, "IC.Frontend.TitleToPlay",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICFrontendPlaythroughCheck::RunTest(const FString& Parameters)
{
    return StartFrontendPlaythrough(this, false);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICSaveSlotPresentationCheck, "IC.UI.SaveSlotPresentation",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICSaveSlotPresentationCheck::RunTest(const FString& Parameters)
{
    return StartFrontendPlaythrough(this, true);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFrontendSkipCheck,"IC.Frontend.PrologueSkipToPlay",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICFrontendSkipCheck::RunTest(const FString& Parameters)
{
    if (GEditor->PlayWorld)
    {
        AddError(TEXT("Close the existing PIE session before running this test."));
        return false;
    }
    if (!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_Title"), false, true))
    {
        AddError(TEXT("Could not open title map"));
        return false;
    }
    auto RestorePlayWindow = MakeShared<FICPlayWindowSettingsRestore>();
    auto Window = SNew(SWindow).ClientSize(FVector2D(1280, 720)).UseOSWindowBorder(false).CreateTitleBar(false);
    FSlateApplication::Get().AddWindow(Window);
    FRequestPlaySessionParams Params; Params.CustomPIEWindow = Window; Params.bAllowOnlineSubsystem = false;
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIEForAutomationCommand(Params));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FICPlaythroughCommand>(this,true));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    FAutomationTestFramework::Get().EnqueueLatentCommand(RestorePlayWindow);
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.5f));
    return true;
}

namespace
{
class FICQuitCommand : public IAutomationLatentCommand
{
public:
    explicit FICQuitCommand(FAutomationTestBase* InTest) : Test(InTest), Started(FPlatformTime::Seconds())
    {
    }
    virtual bool Update() override
    {
        if (FPlatformTime::Seconds() - Started > 20)
        {
            Test->AddError(TEXT("Main menu quit timed out"));
            return true;
        }
        if (Clicked)
            return GEditor->PlayWorld == nullptr;
        UWorld* World = GEditor->PlayWorld;
        if (!World)
            return false;
        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICMainMenuWidget::StaticClass(), false);
        for (auto* Widget : Widgets)
            if (auto* Menu = Cast<UICMainMenuWidget>(Widget))
                if (Menu->IsActivated())
                {
                    auto* Button = Cast<UButton>(Menu->GetWidgetFromName(TEXT("BTN_Quit")));
                    if (!Button)
                    {
                        Test->AddError(TEXT("Main menu quit button missing"));
                        return true;
                    }
                    Clicked = true;
                    Button->OnClicked.Broadcast();
                    return false;
                }
        return false;
    }

private:
    FAutomationTestBase* Test;
    double Started;
    bool Clicked = false;
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFrontendQuitCheck, "IC.Frontend.TitleQuit",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICFrontendQuitCheck::RunTest(const FString& Parameters)
{
    if (!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_Title"), false, true))
    {
        AddError(TEXT("Could not open title map"));
        return false;
    }
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FICQuitCommand>(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.5f));
    return true;
}

namespace
{
class FICStandaloneLoadingCommand : public IAutomationLatentCommand
{
public:
    explicit FICStandaloneLoadingCommand(FAutomationTestBase* InTest) : Test(InTest) {}
    ~FICStandaloneLoadingCommand() override
    {
        if (Playback.IsValid())
            GetMoviePlayer()->OnMoviePlaybackStarted().Remove(Playback);
    }

    bool Update() override
    {
        auto* World = GEngine->GetCurrentPlayWorld();
        auto* Controller = World ? World->GetFirstPlayerController() : nullptr;
        if (bStarted)
        {
            if (World && FirstWorld.Get() != World && Controller)
            {
                Test->TestTrue(TEXT("MoviePlayer started its loading screen during OpenLevel"), bMoviePlayed);
                return true;
            }
        }
        else if (World && World->WorldType == EWorldType::Game && Controller && World->HasBegunPlay())
        {
            FirstWorld = World;
            bStarted = true;
            Playback = GetMoviePlayer()->OnMoviePlaybackStarted().AddLambda([this] { bMoviePlayed = true; });
            World->GetGameInstance()->GetSubsystem<UICLoadingScreenSubsystem>()->Arm();
            UGameplayStatics::OpenLevelBySoftObjectPtr(Controller, GetDefault<UICGameFlowSettings>()->TitleMap);
        }
        if (FPlatformTime::Seconds() - StartedAt < 30.0)
            return false;
        Test->AddError(TEXT("Standalone loading travel did not complete"));
        return true;
    }

private:
    FAutomationTestBase* Test;
    TWeakObjectPtr<UWorld> FirstWorld;
    FDelegateHandle Playback;
    double StartedAt = FPlatformTime::Seconds();
    bool bStarted = false;
    bool bMoviePlayed = false;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICStandaloneLoadingCheck, "IC.Frontend.StandaloneLoadingMovie",
                                 EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FICStandaloneLoadingCheck::RunTest(const FString&)
{
    if (!TestTrue(TEXT("Standalone client enables MoviePlayer"), IsMoviePlayerEnabled()))
        return false;
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FICStandaloneLoadingCommand>(this));
    return true;
}
#endif
#endif
