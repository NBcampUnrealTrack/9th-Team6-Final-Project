// 채집·채광·벌목을 시작하고 끝냈을 때의 결과를 검증합니다.
// 진행 표시, 취소, 보상 지급과 실제 도구 장착 같은 동작을 함께 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "EnhancedPlayerInput.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputKeyEventArgs.h"
#include "Widgets/SOverlay.h"
#include "Components/ProgressBar.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Life/Production/ICGatheringSubsystem.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Interaction/ICInteractionActor.h"
#include "Life/World/ICLifeActor.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "UI/Gameplay/ICGatherProgressWidget.h"
#include "UI/Gameplay/ICCombatFeedbackWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/VerticalBox.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGatheringCheck,"IC.Life.GatheringProgress",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGatheringCheck::RunTest(const FString&)
{
    auto* WidgetType=LoadClass<UICGatherProgressWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_GatherProgress.WBP_IC_GatherProgress_C"));
    if(!TestNotNull(TEXT("Gathering has its own authored WBP"),WidgetType))return false;
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);
    Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);World->InitializeActorsForPlay(FURL(),false);
    // Standalone automation worlds have no game window to create their viewport overlay.
    PRAGMA_DISABLE_DEPRECATION_WARNINGS
    Viewport->SetViewportOverlayWidget(nullptr,SNew(SOverlay));
    PRAGMA_ENABLE_DEPRECATION_WARNINGS
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* Gather=GI->GetSubsystem<UICGatheringSubsystem>();
    auto* PCType=LoadClass<AICPlayerController>(nullptr,TEXT("/Game/IsekaiClass/Core/GameFramework/BP_ICPlayerController.BP_ICPlayerController_C"));
    auto* PC=World->SpawnActor<AICPlayerController>(PCType);FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
    auto* Pawn=World->SpawnActor<AICPlayerCharacter>();Pawn->EnableCombat(true,true);PC->Possess(Pawn);PC->bCreated=true;PC->Menu.Empty();
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("채집검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Initial.Characters.Add(Player.CharacterId,Player);
    TestTrue(TEXT("Player state restores"),State->RestoreState(Initial));
    TestTrue(TEXT("Live player state initializes"),Pawn->InitializeState(Player.CharacterId));Pawn->Inventory->BindWorldState(State);
    Time->SetRunning(true);Time->SetMenuPaused(false);
    auto* FeedbackType=LoadClass<UICCombatFeedbackWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_CombatFeedback.WBP_IC_CombatFeedback_C"));
    auto* Feedback=CreateWidget<UICCombatFeedbackWidget>(PC,FeedbackType);const auto FeedbackSlate=Feedback->TakeWidget();
    auto* RewardCanvas=CastChecked<UCanvasPanel>(Feedback->GetWidgetFromName(TEXT("FeedbackCanvas")));
    auto NoticeCount=[&](){int32 Count=0;for(auto* Child:RewardCanvas->GetAllChildren())if(Cast<UICRewardNoticeWidget>(Child))++Count;return Count;};
    auto FirstNotice=[&]()->UICRewardNoticeWidget*{for(auto* Child:RewardCanvas->GetAllChildren())if(auto* Notice=Cast<UICRewardNoticeWidget>(Child))return Notice;return nullptr;};
    FICDefinitionResult R;const auto* Resource=D->Find<FICResourceRow>(TEXT("RES_R01_GATHER_07"),R);
    if(!TestNotNull(TEXT("Real gathering resource DT"),Resource)){GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return false;}
    auto* Plant=World->SpawnActor<AICLifeActor>(Resource->ResourceActorClass.LoadSynchronous(),Pawn->GetActorLocation()+FVector(180,0,0),FRotator::ZeroRotator);
    Plant->PointID=TEXT("TEST_GATHER_PROGRESS");
    const FText AvailablePrompt = Plant->GetInteractionText();
    auto* Inventory=NewObject<UICInventoryComponent>();Inventory->BeginStaging(D,0);
    auto Count=[&](){Inventory->ApplySnapshot(State->GetInventorySnapshot());return Inventory->CountItem(Resource->Yields[0].ItemID);};
    auto Step=[&](double Seconds){Time->AdvanceClock(Seconds,false);Gather->Tick(Seconds);};
    const double Started=FPlatformTime::Seconds();
    TestTrue(TEXT("F starts gathering immediately"),Plant->TryInteract(PC));
    AddInfo(FString::Printf(TEXT("Gathering start returned in %.3f ms"),(FPlatformTime::Seconds()-Started)*1000));
    TestTrue(TEXT("World keeps running while gathering"),Time->IsRunning()&&!World->IsPaused());
    TestEqual(TEXT("No upfront reward"),Count(),0);TestFalse(TEXT("No upfront resource depletion"),State->ExportState().ResourceReadyAtGameMinute.Contains(Plant->PointID));
    TestFalse(TEXT("Repeated F cannot start a second pending reward"),Plant->TryInteract(PC));
    auto* Widget=Gather->GetProgressWidget();
    if(TestNotNull(TEXT("Progress overlay is visible"),Widget))
    {
        TestTrue(TEXT("Progress overlay belongs to the WBP"),Widget->IsA(WidgetType));
        TestTrue(TEXT("Progress overlay does not capture input"),Widget->GetVisibility()==ESlateVisibility::HitTestInvisible);
        TestEqual(TEXT("Gauge begins empty"),Widget->Progress,0.f);
    }
    Step(2.5);TestTrue(TEXT("Clock advances during gathering"),Time->GetClock().PlaySecond>=2.5);
    TestEqual(TEXT("Gauge is half full after 2.5 seconds"),Gather->GetProgress(),.5f);
    if(Widget)
        if(auto* Bar=Cast<UProgressBar>(Widget->GetWidgetFromName(TEXT("BAR_GatherProgress"))))TestEqual(TEXT("Actual WBP bar follows progress"),Bar->GetPercent(),.5f);
        else AddError(TEXT("Missing progress bar"));
    Step(2.49);TestEqual(TEXT("No reward before five seconds"),Count(),0);
    Step(.01);TestFalse(TEXT("Action completes at five seconds"),Gather->IsGathering());
    TestNull(TEXT("Progress overlay is removed on completion"),Gather->GetProgressWidget());
    TestEqual(TEXT("Completion grants the real resource yield once"),Count(),Resource->Yields[0].Count);
    TestEqual(TEXT("Gathering creates exactly one HUD reward notice"),NoticeCount(),1);
    if(auto* Toast=FirstNotice())
    {
        const auto* Item=D->Find<FICItemRow>(Resource->Yields[0].ItemID,R);
        auto* Rows=Cast<UVerticalBox>(Toast->GetWidgetFromName(TEXT("RewardRows")));
        if(TestNotNull(TEXT("Reward notice has an authored icon list"),Rows))
        {
            TestEqual(TEXT("Gathering shows just the item with no gold or essence row"),Rows->GetChildrenCount(),1);
            const auto* Entry=Cast<UUserWidget>(Rows->GetChildAt(0));
            const auto* Text=Entry?Cast<UTextBlock>(Entry->GetWidgetFromName(TEXT("TXT_RewardCount"))):nullptr;
            const auto* Icon=Entry?Cast<UImage>(Entry->GetWidgetFromName(TEXT("IMG_RewardIcon"))):nullptr;
            TestTrue(TEXT("Item toast has the actual acquired texture"),Item&&Icon&&Icon->GetBrush().GetResourceObject()==Item->Icon.LoadSynchronous());
            TestTrue(TEXT("Item toast text contains only the positive count"),Text&&Text->GetText().ToString()==
                FString::Printf(TEXT("+%d"),Resource->Yields[0].Count));
        }
    }
    TestTrue(TEXT("Completion starts the saved resource cooldown"),State->ExportState().ResourceReadyAtGameMinute.Contains(Plant->PointID));
    TestTrue(TEXT("The depleted resource prompt omits the regeneration countdown"), Plant->GetInteractionText().EqualTo(AvailablePrompt));
    TestFalse(TEXT("Depleted resource cannot start another gather"),Plant->TryInteract(PC));
    const FString ExistingNotice = TEXT("Existing notice");
    PC->Show(ExistingNotice);
    PC->HandleInputCommand(EICInputCommand::Interact);
    TestEqual(TEXT("A rejected interaction leaves the HUD notice alone"), PC->Notice, ExistingNotice);
    const FVector PreviousLocation=Pawn->GetActorLocation();
    Pawn->SetActorLocation(PreviousLocation+FVector(2000,0,0));
    auto* DistantChest=World->SpawnActor<AICInteractionActor>(Pawn->GetActorLocation()+FVector(600,0,0),FRotator::ZeroRotator);
    DistantChest->Action=TEXT("Storage");
    TestNull(TEXT("The test chest is outside the interaction range"),PC->FindInteractionTarget());
    PC->HandleInputCommand(EICInputCommand::Interact);
    TestEqual(TEXT("A distant chest leaves the HUD notice alone"),PC->Notice,ExistingNotice);
    DistantChest->Destroy();
    Pawn->SetActorLocation(PreviousLocation);
    Step(1);TestEqual(TEXT("Further ticks cannot duplicate rewards"),Count(),Resource->Yields[0].Count);
    TestEqual(TEXT("Further ticks cannot duplicate HUD notices"),NoticeCount(),1);

    auto Reset=[&](){Gather->CancelGather();PC->Menu.Empty();TestTrue(TEXT("Fresh resource state restores"),State->RestoreState(Initial));Time->SetRunning(true);Time->SetMenuPaused(false);};
    for(auto Command:{EICInputCommand::Interact,EICInputCommand::Menu})
    {
        Reset();TestTrue(TEXT("Start for input cancellation"),Plant->TryInteract(PC));Step(2);
        PC->HandleInputCommand(Command);TestFalse(TEXT("F and ESC cancel gathering"),Gather->IsGathering());
        TestTrue(TEXT("Cancellation keeps gameplay active"),PC->Menu.IsEmpty()&&Time->IsRunning());
        Step(6);TestEqual(TEXT("Cancellation grants no reward"),Count(),0);
        TestFalse(TEXT("Cancellation consumes no resource"),State->ExportState().ResourceReadyAtGameMinute.Contains(Plant->PointID));
        TestEqual(TEXT("Cancellation displays no reward notice"),NoticeCount(),0);
    }
    Reset();Plant->TryInteract(PC);Pawn->SetActorLocation(Pawn->GetActorLocation()+FVector(25,0,0));Gather->Tick(0);
    TestFalse(TEXT("Moving cancels gathering"),Gather->IsGathering());TestFalse(TEXT("Movement remains enabled"),PC->IsMoveInputIgnored());
    if(!PC->InputComponent)PC->InitInputSystem();
    auto* Input=CastChecked<UEnhancedPlayerInput>(PC->PlayerInput);
    FModifyContextOptions Options;Options.bForceImmediately=true;Options.bIgnoreAllPressedKeysUntilRelease=false;
    PC->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->AddMappingContext(PC->DefaultMappingContext,0,Options);
    const TArray<UInputComponent*> InputStack{PC->InputComponent};
    Reset();TestTrue(TEXT("Gather begins before WASD"),Plant->TryInteract(PC));
    Input->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::W,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
    Input->ProcessInputStack(InputStack,.016f,false);
    TestFalse(TEXT("Actual mapped W input immediately cancels gathering"),Gather->IsGathering());
    TestFalse(TEXT("Mapped W still moves the player"),Pawn->GetPendingMovementInputVector().IsNearlyZero());
    Input->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::W,IE_Released,0.f,false,FPlatformTime::Cycles64()));
    Input->ProcessInputStack(InputStack,.016f,false);Pawn->ConsumeMovementInputVector();
    Reset();Plant->TryInteract(PC);State->OnCombatDamageReceived.Broadcast(Pawn,10);
    TestFalse(TEXT("Taking damage cancels gathering"),Gather->IsGathering());
    Reset();Plant->TryInteract(PC);State->RestoreState(Initial);
    TestFalse(TEXT("Loading cancels an unfinished reward"),Gather->IsGathering());TestEqual(TEXT("Loading cannot grant pending loot"),Count(),0);
    Reset();Plant->TryInteract(PC);PC->SetMenu(TEXT("Pause"));
    TestFalse(TEXT("Opening a menu removes progress immediately"),Gather->IsGathering());PC->SetMenu(TEXT(""));

    Reset();Inventory->ApplySnapshot(State->GetInventorySnapshot());
    int32 FillAttempts=0;while(Inventory->AddItem(TEXT("ITM_NEW_SEED_R01_01_C"),99,false)&&++FillAttempts<1000){}
    TestTrue(TEXT("Full inventory fixture commits"),State->CommitInventoryState(Inventory->GetSnapshot()));
    TestTrue(TEXT("Gather starts before final capacity check"),Plant->TryInteract(PC));Step(5);
    TestEqual(TEXT("Full bag grants no partial loot"),Count(),0);
    TestFalse(TEXT("Full bag does not deplete the plant"),State->ExportState().ResourceReadyAtGameMinute.Contains(Plant->PointID));
    TestTrue(TEXT("Full bag reports why reward failed"),PC->Notice.Contains(TEXT("가방")));
    TestEqual(TEXT("Full bag displays no reward notice"),NoticeCount(),0);

    auto CheckCombatInterrupt = [&](AICLifeActor* Node, FName RewardItem)
    {
        Reset();
        PC->SetCombatState(true);
        TestFalse(TEXT("Resource interaction cannot start in combat"), Node->TryInteract(PC));
        PC->SetCombatState(false);
        TestTrue(TEXT("Resource interaction starts outside combat"), Node->TryInteract(PC));
        Step(4.9);
        Pawn->GetICAbilitySystem()->MarkCombat();
        Step(.2);
        TestFalse(TEXT("Combat without damage cancels before completion"), Gather->IsGathering());
        TestEqual(TEXT("Interrupted work grants no item"), Pawn->Inventory->CountItem(RewardItem), 0);
        TestFalse(TEXT("Interrupted node has no cooldown"), State->ExportState().ResourceReadyAtGameMinute.Contains(Node->PointID));
        TestFalse(TEXT("Recent combat prevents immediate retry"), Node->TryInteract(PC));
        Step(60);
        TestTrue(TEXT("Node can be used after combat expires"), Node->TryInteract(PC));
        Gather->CancelGather();
    };
    CheckCombatInterrupt(Plant, Resource->Yields[0].ItemID);
    Reset();TestTrue(TEXT("Final gathering starts"),Plant->TryInteract(PC));Plant->Destroy();Gather->Tick(0);
    TestNull(TEXT("Destroying target removes the overlay"),Gather->GetProgressWidget());TestEqual(TEXT("Destroyed target grants no reward"),Count(),0);
    Reset();const auto* OreRow=D->Find<FICResourceRow>(TEXT("RES_NEW_R01_M01"),R);
    const auto* Mining=D->Find<FICProductionRow>(OreRow ? OreRow->ProductionID : NAME_None,R);
    const auto CheckHeldGrip=[&](const FICProductionRow& Action)
    {
        const auto* ToolClass=Action.WorkToolClass.LoadSynchronous();
        for (TActorIterator<AActor> It(World);It;++It)
            if (ToolClass && It->GetOwner()==Pawn && It->IsA(ToolClass) && !It->IsActorBeingDestroyed())
            {
                const FName Socket=Pawn->GetMesh()->DoesSocketExist(TEXT("weapon_grip_sword"))?TEXT("weapon_grip_sword"):TEXT("weapon_r");
                TestEqual(TEXT("The temporary tool attaches at the player's palm"),It->GetAttachParentSocketName(),Socket);
                TestTrue(TEXT("The tool is seated at the palm while swinging"),
                    It->GetActorLocation().Equals(Pawn->GetMesh()->GetSocketLocation(Socket),1.));
                return;
            }
        AddError(TEXT("Expected the real held tool actor"));
    };
    if(TestNotNull(TEXT("Current mining resource"),OreRow)&&TestNotNull(TEXT("Current mining action"),Mining))
    {
        auto* Ore=World->SpawnActor<AICLifeActor>(OreRow->ResourceActorClass.LoadSynchronous(),Pawn->GetActorLocation()+FVector(180,0,0),FRotator::ZeroRotator);
        Ore->PointID=TEXT("TEST_MINING_NOTICE");
        Ore->RefreshLife();
        CheckCombatInterrupt(Ore, OreRow->Yields[0].ItemID);
        TestTrue(TEXT("Real ore begins mining"),Ore->TryInteract(PC));
        CheckHeldGrip(*Mining);
        Step(Mining->DurationPlaySeconds+.05);
        TestEqual(TEXT("Mining creates one HUD reward notice"),NoticeCount(),1);
        TestEqual(TEXT("Mining grants the active ore item once"),Pawn->Inventory->CountItem(OreRow->Yields[0].ItemID),OreRow->Yields[0].Count);
        const auto* Collection=OreRow->OreCollection.LoadSynchronous();
        UGeometryCollectionComponent* Debris=nullptr;
        for(TActorIterator<AActor> It(World);Collection&&It;++It)
            if(auto* Part=Cast<UGeometryCollectionComponent>(It->GetRootComponent());Part&&Part->GetRestCollection()==Collection)
            {
                Debris=Part;
                break;
            }
        if(TestNotNull(TEXT("Mining spawns the ore's fractured geometry"),Debris))
        {
            TestFalse(TEXT("Debris starts as separate fracture pieces"),Debris->EnableClustering);
            TestTrue(TEXT("Debris is simulated by Chaos"),Debris->IsSimulatingPhysics());
            TestEqual(TEXT("Debris does not block the player"),Debris->GetCollisionResponseToChannel(ECC_Pawn),ECR_Ignore);
        }
    }
    if (const auto* Woodcutting=D->Find<FICProductionRow>(TEXT("PRD_NEW_TREE_R01"),R))
    {
        Reset();
        if (TestTrue(TEXT("Player starts the real axe animation"),Pawn->LifeActions->BeginWork(EICLifeActivity::Woodcutting,Woodcutting,nullptr)))
            CheckHeldGrip(*Woodcutting);
        Pawn->LifeActions->EndWork();
    }
    Feedback->RemoveFromParent();
    GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
