#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Tests/AutomationEditorCommon.h"
#include "PlayInEditorDataTypes.h"
#include "Widgets/SWindow.h"
#include "Framework/Application/SlateApplication.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "UI/MainMenu/ICMainMenuWidget.h"
#include "UI/CharacterCreate/ICCharacterCreateWidget.h"
#include "UI/Framework/ICPrologueWidget.h"
<<<<<<< HEAD
#include "UI/Gameplay/ICGameplayWidget.h"
#include "InputMappingContext.h"
#include "InputKeyEventArgs.h"
=======
#include "UI/Dialogue/ICDialogueEntryWidget.h"
#include "UI/Dialogue/ICNPCDialogueWidget.h"
#include "Character/Animation/ICFacialAnimationComponent.h"
#include "Components/VerticalBox.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
>>>>>>> dev
#include "Player/Character/ICPlayerCharacter.h"
#include "Save/ICSaveSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/Warp/ICWarpStone.h"
#include "World/Warp/ICPartyWarpComponent.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"

namespace ICWPCheck
{
FString CaptureDirectory()
{
    FString Directory;
    if (FParse::Value(FCommandLine::Get(), TEXT("-ICWPStartupOutput="), Directory))
        return Directory;
    return TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/WorldPartition_20261207/Startup");
}

const FString Output = CaptureDirectory();
bool CaptureGameWindow(UWorld* World,const TCHAR* Filename)
{
    auto* Viewport=World?World->GetGameViewport():nullptr;
    const auto Window=Viewport?Viewport->GetWindow():TSharedPtr<SWindow>();
    if(!Window.IsValid())return false;
    TArray<FColor> Pixels;FIntVector Size;
    if(!FSlateApplication::Get().TakeScreenshot(Window.ToSharedRef(),Pixels,Size))return false;
    TArray64<uint8> PNG;
    FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);
    IFileManager::Get().MakeDirectory(*Output,true);
    return FFileHelper::SaveArrayToFile(PNG,*(Output/Filename));
}
class FRun final : public IAutomationLatentCommand
{
public:
    explicit FRun(FAutomationTestBase* InTest, bool bInFirstQuestOnly = false)
        : Test(InTest), Started(FPlatformTime::Seconds()), bFirstQuestOnly(bInFirstQuestOnly) {}
    bool Update() override
    {
        const double Now=FPlatformTime::Seconds();
        const double Timeout = bFirstQuestOnly ? 180.0 : 1200.0;
        if (Now - Started > Timeout)
        {
            Test->AddError(FString::Printf(TEXT("WP startup/streaming checks timed out at stage %d"), Stage));
            return Finish();
        }
        UWorld* World=GEditor?GEditor->PlayWorld:nullptr;
        auto* PC=World?Cast<AICPlayerController>(UGameplayStatics::GetPlayerController(World,0)):nullptr;
        if(!PC)return false;
        auto* Flow=PC->GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>();
        if(Flow->Phase==EICGameFlowPhase::Failed){Test->AddError(Flow->LastError);return Finish();}
        if(Stage==0)
        {
            if(!PC->IsMainMenuLevel())return false;
            TArray<UUserWidget*> Widgets;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Widgets,UICMainMenuWidget::StaticClass(),false);
            for(auto* W:Widgets)
            {
                auto* Menu=Cast<UICMainMenuWidget>(W);if(!Menu||!Menu->IsActivated())continue;
                auto* Button=Cast<UButton>(Menu->GetWidgetFromName(TEXT("BTN_Start")));if(!Button)return false;
                if(!bFirstQuestOnly&&!bCapturedTitle){Test->TestTrue(TEXT("Capture actual title window"),CaptureGameWindow(World,TEXT("01_Title.png")));bCapturedTitle=true;return false;}
                Test->TestNull(TEXT("L_Title starts with menu and no pawn"),PC->GetPawn());
                Test->TestTrue(TEXT("Isolate test saves"),PC->GetSaves()->ConfigureServices(PC->GetWorldState(),PC->GetTime(),TEXT("IC_Test_WP_")+FGuid::NewGuid().ToString(EGuidFormats::Digits)));
                if (bFirstQuestOnly)
                {
                    Flow->BeginQuestions();
                    FICCreationAnswers Draft;
                    Draft.Name = TEXT("QuestTest");
                    Draft.Gender = 0;
                    Draft.Story = 1;
                    Draft.Music = 3;
                    Draft.Happiness = 0;
                    Flow->SetAnswers(Draft);
                    if (!Test->TestTrue(TEXT("Start a new game from the title world"), Flow->BeginNewGame(PC))) return true;
                    Next(2);
                    return false;
                }
                Button->OnClicked.Broadcast();Next(1);return false;
            }
            return false;
        }
        if(Stage==1)
        {
            if(Flow->Phase==EICGameFlowPhase::Prologue||Flow->Phase==EICGameFlowPhase::Loading||Flow->Phase==EICGameFlowPhase::Initializing||Flow->Phase==EICGameFlowPhase::Playing)
            {Next(2);return false;}
            auto* Wizard=PC->CharacterCreateScreen.Get();if(!Wizard||Now-StageAt<.5)return false;
            const int32 Step=Wizard->GetStep();
            if(Step==0)
            {
                auto Identity = Flow->Answers;
                Identity.Name = TEXT("월드검증");
                Identity.Gender = 0;
                Flow->SetAnswers(Identity);
                Wizard->RefreshState();
                Wizard->Next();
                if (!Test->TestEqual(TEXT("Initial identity advances to the questions"), Wizard->GetStep(), 2))
                    return Finish();
            }
            else {const int32 Answers[]={0,0,1,3,0};Wizard->SelectAnswer(Answers[FMath::Clamp(Step,1,4)]);}
            StageAt=Now;
            if(Flow->Phase==EICGameFlowPhase::Prologue)Next(2);
            return false;
        }
        if(Stage==2)
        {
            TArray<UUserWidget*> Widgets;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Widgets,UICPrologueWidget::StaticClass(),false);
            for(auto* W:Widgets)if(auto* P=Cast<UICPrologueWidget>(W);P&&P->IsVisible())P->HandleProgressKey(FKeyEvent(EKeys::H,FModifierKeysState(),0,false,0,0));
            if(Flow->Phase==EICGameFlowPhase::Playing&&PC->bCreated&&PC->Menu.IsEmpty())Next(3);
            return false;
        }
        if(Stage==7)
        {
            if(!PC->IsMainMenuLevel()||PC->Menu!=TEXT("MainMenu"))return false;
            Test->TestTrue(TEXT("Continue accepts the isolated distant save"),PC->ContinueLatestSave());Next(8);return false;
        }
        auto* Player=Cast<AICPlayerCharacter>(PC->GetPawn());if(!Player)return false;
        auto* Partition=World->GetSubsystem<UWorldPartitionSubsystem>();
        if(Stage==3)
        {
            if (bFirstQuestOnly)
                return CheckFirstQuest(World, PC, Player, Partition, Now);
            if(Now-StageAt<10||!Partition||!Partition->IsAllStreamingCompleted())return false;
            FNavLocation Projected;auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
            const bool NavigationReady=Nav&&Nav->ProjectPointToNavigation(Player->GetActorLocation(),Projected,FVector(500,500,500));
            if(!NavigationReady&&Now-StageAt<60)return false;
            Test->TestTrue(TEXT("Actual gameplay world is partitioned"),World->IsPartitionedWorld());
            Test->TestTrue(TEXT("New game enters the new WP map"),World->GetMapName().EndsWith(TEXT("L_NewOpenWorld_WP")));
            const FVector P=Player->GetActorLocation();
            Test->TestTrue(TEXT("Player spawns in R01 instead of origin"),FVector::Dist2D(P,FVector(-47033,624358,0))<2000);
            Test->TestFalse(TEXT("Player is alive"),PC->IsDead());
            FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(Player);
            Test->TestTrue(TEXT("Ground collision is active beneath the player"),World->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,450),ECC_Visibility,Q));
            Test->TestTrue(TEXT("Player is supported on ground"),Player->GetCharacterMovement()->IsMovingOnGround());
            int32 NPCs=0;for(TActorIterator<AICNPCBase> It(World);It;++It)++NPCs;
            Test->TestTrue(TEXT("Village NPCs spawned after loading"),NPCs>0);
            int32 HouseBeds=0;
            for(TActorIterator<AICLifeObjectActor> It(World);It;++It)
                if(It->bPlayerCanSleep && It->OwnerNPCID.IsNone())++HouseBeds;
            Test->TestTrue(TEXT("Player house regenerates its runtime bed"),HouseBeds>0);
            Test->TestTrue(TEXT("Village navigation is available"),NavigationReady);
            const auto InitialState = PC->GetWorldState()->ExportState();
            Test->TestTrue(TEXT("New game discovers the village before interacting with the warp stone"),
                           InitialState.DiscoveredRegionIDs.Contains(TEXT("R01")));
            Test->TestTrue(TEXT("New game unlocks the village warp"),
                           InitialState.UnlockedWarps.Contains(TEXT("WRP_ATLAS_R01")));
            const auto* Keyboard = PC->GetKeyboardInputMapping();
            const auto HasBinding = [Keyboard, PC](FKey Key, EICInputCommand Command)
            {
                if (Keyboard)
                    for (const auto& Mapping : Keyboard->GetMappings())
                        if (Mapping.Key == Key && PC->CommandActions.ContainsByPredicate([&](const FICInputCommandBinding& Binding) {
                            return Binding.Action == Mapping.Action && Binding.Command == Command;
                        }))
                            return true;
                return false;
            };
            Test->TestTrue(TEXT("Esc is mapped to the gameplay menu"), HasBinding(EKeys::Escape, EICInputCommand::Menu));
            Test->TestTrue(TEXT("F10 is mapped to game settings"), HasBinding(EKeys::F10, EICInputCommand::Settings));
            Test->TestFalse(TEXT("Esc does not map to game settings"), HasBinding(EKeys::Escape, EICInputCommand::Settings));
            if (PC->Screen)
                for (int32 Page = 0; Page < 12 && PC->Screen->IsControlGuideVisible(); ++Page)
                    PC->Screen->AdvanceControlGuide();
            PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::Escape, IE_Pressed, 1.f));
            Test->TestEqual(TEXT("Gameplay controller routes Esc to the menu"), PC->Menu, FString(TEXT("Pause")));
            PC->CloseSessionMenu();
            Start=P;Test->TestTrue(TEXT("Capture actual R01 play window"),CaptureGameWindow(World,TEXT("02_R01_Play.png")));Next(4);return false;
        }
        if(Stage==4)
        {
            if(Now-StageAt<2){Player->AddMovementInput(Player->GetActorForwardVector(),1.f);return false;}
            Test->TestTrue(TEXT("Movement input moves the player"),FVector::Dist2D(Start,Player->GetActorLocation())>20);
            Test->TestFalse(TEXT("No fall/death after movement"),PC->IsDead());
            Next(5);return false;
        }
        if(Stage==5)
        {
            const FName Regions[]={TEXT("R08"),TEXT("R09"),TEXT("R01"),TEXT("R16")};
            AICWarpStone* Target=nullptr;
            for(TActorIterator<AICWarpStone> It(World);It;++It)if(It->AtlasRegionID==Regions[WarpIndex]){Target=*It;break;}
            if(!Test->TestNotNull(TEXT("Distant portal metadata remains available"),Target))return Finish();
            const FName ID=Target->GetEffectiveWarpID();
            if (Regions[WarpIndex] != TEXT("R01"))
            {
                auto Snapshot=PC->GetWorldState()->ExportState();Snapshot.UnlockedWarps.Add(ID);Snapshot.DiscoveredRegionIDs.Add(Regions[WarpIndex]);
                Test->TestTrue(TEXT("Unlock portal in isolated test state"),PC->GetWorldState()->ApplyWorldProgress(Snapshot));
            }
            FString Reason;
            const bool Moved=Player->PartyWarp->WarpParty(ID,0,Reason);
            Test->TestTrue(*FString::Printf(TEXT("Destination cells load before warp %s: %s"),*Regions[WarpIndex].ToString(),*Reason),Moved);
            if(!Moved)return Finish();
            Next(6);return false;
        }
        if(Stage==6)
        {
            if(Now-StageAt<5||!Partition||!Partition->IsAllStreamingCompleted())return false;
            FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(Player);const FVector P=Player->GetActorLocation();
            FNavLocation Projected;auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
            const bool NavigationReady=Nav&&Nav->ProjectPointToNavigation(P,Projected,FVector(500,500,500));
            if(!NavigationReady&&Now-StageAt<60)return false;
            Test->TestTrue(*FString::Printf(TEXT("Warp destination %d has streamed navigation"),WarpIndex),NavigationReady);
            Test->TestTrue(TEXT("Distant warp retains ground collision"),World->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,450),ECC_Visibility,Q));
            Test->TestFalse(TEXT("Distant warp does not kill the player"),PC->IsDead());
            if(WarpIndex==0)
            {
                int32 ChildDoors=0;
                for(TActorIterator<AActor> It(World);It;++It)
                    if(It->GetParentActor() && It->GetClass()->GetName()==TEXT("BP_R08_GrasslandDoor_C"))++ChildDoors;
                Test->TestTrue(TEXT("R08 retains its three component-owned automatic doors"),ChildDoors>=3);
            }
            if(++WarpIndex<4){Next(5);return false;}
            SavedPosition=P;
            if(!Test->TestTrue(TEXT("Save at distant R16 destination"),PC->GetSaves()->SaveSlotSynchronously(1)))return Finish();
            Flow->ReturnToTitle(PC);Next(7);return false;
        }
        if(Stage==8)
        {
            if(PC->IsMainMenuLevel()||Flow->Phase!=EICGameFlowPhase::Playing||!PC->Menu.IsEmpty()||!Partition||!Partition->IsAllStreamingCompleted())return false;
            Test->TestTrue(TEXT("Continue restores the far position"),FVector::Dist(Player->GetActorLocation(),SavedPosition)<150);
            FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(Player);const FVector P=Player->GetActorLocation();
            Test->TestTrue(TEXT("Continue waits for far ground collision"),World->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,450),ECC_Visibility,Q));
            Next(9);return false;
        }
        if(Stage==9)
        {
            if(Now-StageAt<5)return false;
            Test->TestFalse(TEXT("Restored player remains alive"),PC->IsDead());
            Test->TestTrue(TEXT("Capture actual continued play window"),CaptureGameWindow(World,TEXT("03_R16_Continue.png")));
            return Finish();
        }
        return false;
    }
private:
    bool CheckFirstQuest(UWorld* World, AICPlayerController* PC, AICPlayerCharacter* Player,
        UWorldPartitionSubsystem* Partition, double Now)
    {
        const FName First(TEXT("QST_MAIN_001"));
        const FName Second(TEXT("QST_MAIN_002"));
        if (!bOpenedFirstDialogue)
        {
            if (Now - StageAt < 3 || !Partition || !Partition->IsAllStreamingCompleted()) return false;
            AICNPCBase* Helmon = nullptr;
            for (TActorIterator<AICNPCBase> It(World); It; ++It)
                if (It->GetCharacterID() == TEXT("NPC_R01_004")) { Helmon = *It; break; }
            if ((!Helmon || Helmon->IsSleepingForInteraction()) && Now - StageAt < 45) return false;
            if (!Test->TestNotNull(TEXT("Helmon spawned in actual R01"), Helmon)) return true;
            Test->TestTrue(TEXT("New game loaded the World Partition play map"), World->GetMapName().EndsWith(TEXT("L_NewOpenWorld_WP")));
            const auto Before = PC->GetWorldState()->ExportState();
            const auto InitialQuest = Before.Quests.FindRef(First);
            Test->TestTrue(TEXT("First quest was accepted and tracked before speaking"), InitialQuest.bAccepted && InitialQuest.bStarted);
            Test->TestFalse(TEXT("First quest starts incomplete"), InitialQuest.bCompleted);
            Test->TestFalse(TEXT("Second quest has not yet been accepted"), Before.Quests.FindRef(Second).bAccepted);
            const FVector InteractionPosition = Helmon->GetActorLocation() + FVector(150, 0, 0);
            Player->SetActorLocation(InteractionPosition, false, nullptr, ETeleportType::TeleportPhysics);
            PC->SetControlRotation((Helmon->GetActorLocation() - InteractionPosition).Rotation());
            FScriptDelegate OpenDialogue;
            OpenDialogue.BindUFunction(PC, TEXT("HandleNPCInteractionStarted"));
            Helmon->OnInteractionStarted.AddUnique(OpenDialogue);
            const bool bInteracted = Helmon->TryInteract(PC);
            Helmon->OnInteractionStarted.Remove(OpenDialogue);
            if (!Test->TestTrue(TEXT("The live Helmon actor accepts the interaction"), bInteracted)) return true;
            if (!Test->TestNotNull(TEXT("The live dialogue widget opens"), PC->DialogueScreen.Get())) return true;
            Test->TestTrue(TEXT("Helmon starts speech animation in PIE"), Helmon->FacialAnimation && Helmon->FacialAnimation->IsSpeaking());
            FirstSpeaker = Helmon;
            bOpenedFirstDialogue = true;
            StageAt = Now;
            return false;
        }

        if (const auto* Speaker = FirstSpeaker.Get())
        {
            const auto* Mesh = Speaker->GetMesh();
            const auto MorphWeight = [Mesh](FName Name)
            {
                const auto* Target = Mesh->GetSkeletalMeshAsset()->FindMorphTarget(Name);
                const int32* Index = Mesh->ActiveMorphTargets.Find(Target);
                return Index && Mesh->MorphTargetWeights.IsValidIndex(*Index) ? Mesh->MorphTargetWeights[*Index] : 0.f;
            };
            for (const FName Morph : {FName(TEXT("Fcl_MTH_A")), FName(TEXT("Fcl_MTH_I")), FName(TEXT("Fcl_MTH_U")),
                FName(TEXT("Fcl_MTH_E")), FName(TEXT("Fcl_MTH_O"))})
                bMouthMoved |= MorphWeight(Morph) > .08f;
            for (const FName Morph : {FName(TEXT("Fcl_BRW_Sorrow")), FName(TEXT("Fcl_EYE_Sorrow")), FName(TEXT("Fcl_MTH_Sorrow"))})
                bExpressionMoved |= MorphWeight(Morph) > .08f;
        }
        if (Now - StageAt < 1) return false;
        if (const auto* Speaker = FirstSpeaker.Get(); Speaker && Speaker->FacialAnimation && (!bMouthMoved || !bExpressionMoved))
        {
            const auto* Face = Speaker->FacialAnimation.Get();
            Test->AddInfo(FString::Printf(TEXT("Live face after 1s: paused=%d delta=%.4f registered=%d enabled=%d speaking=%d sleeping=%d morphs=%d"),
                World->IsPaused(), World->GetDeltaSeconds(), Face->PrimaryComponentTick.IsTickFunctionRegistered(), Face->IsComponentTickEnabled(),
                Face->IsSpeaking(), Speaker->IsSleepingForInteraction(), Speaker->GetMesh()->ActiveMorphTargets.Num()));
        }
        Test->TestTrue(TEXT("Helmon's mouth morph moves while the line is open"), bMouthMoved);
        Test->TestTrue(TEXT("The authored worried expression reaches the live mesh"), bExpressionMoved);
        const auto Open = PC->GetWorldState()->ExportState();
        Test->TestFalse(TEXT("An open dialogue does not complete the first quest"), Open.Quests.FindRef(First).bCompleted);
        Test->TestFalse(TEXT("An open dialogue does not accept the second quest"), Open.Quests.FindRef(Second).bAccepted);
        auto* Dialogue = PC->DialogueScreen.Get();
        auto* Entries = Dialogue ? Cast<UVerticalBox>(Dialogue->GetWidgetFromName(TEXT("Entries"))) : nullptr;
        auto* NextEntry = Entries && Entries->GetChildrenCount() == 1
            ? Cast<UICDialogueEntryWidget>(Entries->GetChildAt(0)) : nullptr;
        if (!Test->TestNotNull(TEXT("The single-line objective has one advance button"), NextEntry)) return true;
        Test->TestEqual(TEXT("The button advances to options instead of accepting a quest"),
            NextEntry->GetEntryID(), FName(TEXT("IC.Dialogue.Options")));
        NextEntry->ActivateEntry();
        const auto Advanced = PC->GetWorldState()->ExportState();
        Test->TestTrue(TEXT("Advancing the line completes the first quest"), Advanced.Quests.FindRef(First).bCompleted);
        Test->TestTrue(TEXT("Completing the first quest auto-accepts the second"), Advanced.Quests.FindRef(Second).bAccepted);
        return true;
    }
    void Next(int32 Value){Stage=Value;StageAt=FPlatformTime::Seconds();if(bFirstQuestOnly)return;IFileManager::Get().MakeDirectory(*Output,true);FFileHelper::SaveStringToFile(FString::Printf(TEXT("Stage=%d\nElapsed=%.1f\n"),Stage,StageAt-Started),*(Output/TEXT("Progress.txt")));}
    bool Finish(){if(!bFirstQuestOnly){IFileManager::Get().MakeDirectory(*Output,true);FFileHelper::SaveStringToFile(Test->HasAnyErrors()?TEXT("FAILED\n"):TEXT("PASSED\n"),*(Output/TEXT("Result.txt")));}return true;}
    FAutomationTestBase* Test;int32 Stage=0,WarpIndex=0;double Started,StageAt=0;FVector Start,SavedPosition;bool bCapturedTitle=false;
    bool bFirstQuestOnly = false;
    bool bOpenedFirstDialogue = false;
    bool bMouthMoved = false;
    bool bExpressionMoved = false;
    TWeakObjectPtr<AICNPCBase> FirstSpeaker;
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICWorldPartitionStartupCheck,"IC.WorldPartition.TitleToR01",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICWorldPartitionStartupCheck::RunTest(const FString&)
{
    if(GEditor->PlayWorld){AddError(TEXT("An existing play session must not be interrupted."));return false;}
    if(!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_Title"),false,true))return false;
    auto Window=SNew(SWindow).ClientSize(FVector2D(1280,720)).UseOSWindowBorder(false).CreateTitleBar(false);
    FSlateApplication::Get().AddWindow(Window);
    FRequestPlaySessionParams Params;Params.CustomPIEWindow=Window;Params.bAllowOnlineSubsystem=false;
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIEForAutomationCommand(Params));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<ICWPCheck::FRun>(this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFirstQuestPIECheck, "IC.WorldPartition.FirstQuestDialogue", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICFirstQuestPIECheck::RunTest(const FString&)
{
    if (GEditor->PlayWorld) { AddError(TEXT("An existing play session must not be interrupted.")); return false; }
    if (!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_Title"), false, true)) return false;
    auto Window = SNew(SWindow).ClientSize(FVector2D(1280, 720)).UseOSWindowBorder(false).CreateTitleBar(false);
    FSlateApplication::Get().AddWindow(Window);
    FRequestPlaySessionParams Params;
    Params.CustomPIEWindow = Window;
    Params.bAllowOnlineSubsystem = false;
    GEditor->RequestPlaySession(Params);
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<ICWPCheck::FRun>(this, true));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
