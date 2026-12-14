// 제작 화면에서 레시피 선택부터 실제 작업 시작까지 이어지는지 검사합니다.
// 작업대와 제작 화면에 있는 레시피·재료·완성 결과를 실제 정의와 비교합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "HAL/PlatformProcess.h"
#include "UI/Life/ICCraftingStationWidget.h"
#include "Life/Crafting/ICCraftingStation.h"
#include "Life/Production/ICProductionSubsystem.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Inventory/Use/ICItemUseService.h"
#include "UI/Gameplay/ICHungerBubble.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Save/ICSaveSubsystem.h"
#include "World/ICTreasureChest.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Components/ProgressBar.h"
#include "Components/Image.h"
#include "Components/WidgetSwitcher.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Camera/CameraComponent.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "EnhancedPlayerInput.h"
#include "EnhancedInputSubsystems.h"
#include "InputKeyEventArgs.h"
#include "Inventory/Actors/ICDroppedItem.h"
#include "GameFramework/SpringArmComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCraftingStationCheck,"IC.Life.CraftingStationFlow",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCraftingStationCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);World->InitializeActorsForPlay(FURL(),false);
    auto* PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
    auto* Player=World->SpawnActor<AICPlayerCharacter>();PC->Possess(Player);
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(D,0);
    for(const auto* ID:{TEXT("ITM_NEW_R01_M01"),TEXT("ITM_NEW_TREE_R01"),
        TEXT("ITM_NEW_CROP_R01_01"),TEXT("ITM_NEW_CROP_R01_03"),TEXT("ITM_PLAN_PROLOGUE_APPLE_TEA_01")})Staging->AddItem(ID,10,false);
    const FName ChestRecipeID(TEXT("PLAN_REGION_DISH_001"));
    const FName IllustratedRecipeID(TEXT("PLAN_REGION_DISH_015"));
    FICDefinitionResult ChestRecipeLookup;
    const auto* ChestRecipe=D->Find<FICRecipeRow>(ChestRecipeID,ChestRecipeLookup);
    if (TestNotNull(TEXT("The cooking recipe from R01's recipe chest exists"),ChestRecipe))
        for (const auto& Ingredient : ChestRecipe->Ingredients)
            TestTrue(TEXT("Stock ingredients for the chest recipe"),Staging->AddItem(Ingredient.ItemID,Ingredient.Count,false));
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("제작 UI 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");Initial.Inventory=Staging->GetSnapshot();
    for (const FName Recipe : {FName(TEXT("PLAN_WEAPON_SWORD_01")), FName(TEXT("PLAN_WEAPON_BOW_01")),
        FName(TEXT("PLAN_PROLOGUE_APPLE_TEA_01")), IllustratedRecipeID})
        Initial.UnlockedRecipeIDs.Add(Recipe);
    FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;Initial.Characters.Add(P.CharacterId,P);
    TestTrue(TEXT("Crafting test state restores"),State->RestoreState(Initial));Player->InitializeState(P.CharacterId);Player->Inventory->BindWorldState(State);PC->bCreated=true;PC->Menu.Reset();Time->SetRunning(true);Time->SetMenuPaused(false);
    FICCharacterState Hungry = PC->GetPlayerSnapshot();
    Hungry.SP = 0.f;
    const auto Tea = UICItemUseService::Prepare(PC->GetInventory(), D, TEXT("ITM_PLAN_PROLOGUE_APPLE_TEA_01"), Hungry);
    TestTrue(TEXT("R01 apple tea restores 30 SP to a tired player"), Tea.bSuccess && Tea.Character.SP == 30.f);
    for(const auto* Kind:{TEXT("Cooking"),TEXT("Crafting")})
    {
        const bool Cook=FString(Kind)==TEXT("Cooking");
        auto* Class=LoadClass<AICCraftingStation>(nullptr,Cook?
            TEXT("/Game/IsekaiClass/Life/Rebuild/Furniture/BP_NewHome_Kitchen1.BP_NewHome_Kitchen1_C"):
            TEXT("/Game/IsekaiClass/Life/Rebuild/Furniture/BP_NewHome_Workbench1.BP_NewHome_Workbench1_C"));
        auto* Station=Class?World->SpawnActor<AICCraftingStation>(Class):nullptr;if(!TestNotNull(TEXT("Station BP loads"),Station))continue;
        Station->RecipeAnchorID=Cook?TEXT("ANC_ATLAS_COOK_01"):TEXT("ANC_ATLAS_CRAFT_01");
        Station->WorkAnchorID=Cook?TEXT("HOUSE_WORK_KITCHEN_A"):TEXT("HOUSE_WORK_BENCH_A");
        auto* UI=CreateWidget<UICCraftingStationWidget>(PC,Station->StationWidgetClass);if(!TestNotNull(TEXT("Editable station WBP loads"),UI))continue;
        UI->OpenStation(Station);const auto StationSlate=UI->TakeWidget();
        TestTrue(TEXT("Station UI opens"),UI->IsOpen());TestTrue(TEXT("Production clock runs while station UI is open"),Time->IsRunning());
        if (Cook)
        {
            auto* ExpectedIcon = LoadObject<UObject>(nullptr, TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Icons/T_IC_WC_Production_ITM_PLAN_REGION_DISH_015.T_IC_WC_Production_ITM_PLAN_REGION_DISH_015"));
            TestNotNull(TEXT("The imported illustrated dish icon exists"), ExpectedIcon);
            const auto* List = CastChecked<UScrollBox>(UI->GetWidgetFromName(TEXT("RecipeScroll")));
            const auto Choices = List->GetAllChildren();
            auto* Found = Choices.FindByPredicate([IllustratedRecipeID](UWidget* Child)
            {
                const auto* Choice = Cast<UICRecipeChoiceButton>(Child);
                return Choice && Choice->RecipeID == IllustratedRecipeID;
            });
            if (TestTrue(TEXT("The illustrated recipe is in the normal cooking list"), Found != nullptr))
            {
                const auto* Icon = Cast<UImage>(CastChecked<UICRecipeChoiceButton>(*Found)->GetWidgetFromName(TEXT("IMG_RecipeResult")));
                TestTrue(TEXT("Cooking list uses the finished dish icon"), ExpectedIcon && Icon && Icon->GetBrush().GetResourceObject() == ExpectedIcon);
                UI->SelectRecipe(IllustratedRecipeID);
                const auto* DetailIcon = Cast<UImage>(UI->GetWidgetFromName(TEXT("IMG_RecipeResult")));
                TestTrue(TEXT("Cooking details use the same finished dish icon"), ExpectedIcon && DetailIcon && DetailIcon->GetBrush().GetResourceObject() == ExpectedIcon);
                UI->ShowRecipeList();
            }
        }
        if (Cook && ChestRecipe)
        {
            const auto FindChestRecipeButton=[UI,ChestRecipeID]() -> UICRecipeChoiceButton*
            {
                const auto* List=CastChecked<UScrollBox>(UI->GetWidgetFromName(TEXT("RecipeScroll")));
                for (auto* Child : List->GetAllChildren())
                    if (auto* Choice=Cast<UICRecipeChoiceButton>(Child); Choice && Choice->RecipeID==ChestRecipeID)
                        return Choice;
                return nullptr;
            };
            TestNull(TEXT("The chest recipe stays hidden even with the right ingredients"),FindChestRecipeButton());
            UI->CloseStation();

            auto* Save=GI->GetSubsystem<UICSaveSubsystem>();
            Save->SetAutoSaveSuspended(true);
            if (TestTrue(TEXT("Chest autosaves are isolated from player slots"),Save->ConfigureServices(State,Time,
                TEXT("IC_Test_CookingChest_")+FGuid::NewGuid().ToString(EGuidFormats::Digits))))
            {
                auto* Chest=World->SpawnActor<AICTreasureChest>(Player->GetActorLocation(),FRotator::ZeroRotator);
                Chest->ChestID=TEXT("CH_R01_008");
                TestTrue(TEXT("Interact with the R01 recipe chest"),Chest->TryInteract(PC));
                Chest->Tick(.7f);
                Chest->Tick(1.1f);
                TestTrue(TEXT("The chest directly teaches the recipe"),State->ExportState().UnlockedRecipeIDs.Contains(ChestRecipeID));
                Chest->Destroy();
            }

            UI->OpenStation(Station);
            if (auto* Choice=FindChestRecipeButton(); TestNotNull(TEXT("The learned recipe appears in the regular kitchen list"),Choice))
            {
                Choice->Choose();
                const auto Output=ChestRecipe->Results[0];
                const auto Before=PC->GetInventory()->CountItem(Output.ItemID);
                UI->MakeRecipe();
                if (TestTrue(TEXT("The learned recipe starts a normal cooking job"),UI->ActiveJob.IsValid()))
                {
                    Time->AdvanceClock(ChestRecipe->WorkDurationPlaySeconds+.01,false);
                    UI->NativeTick(FGeometry(),.01f);
                    UI->MakeRecipe();
                    TestEqual(TEXT("The unlocked recipe's dish is received from the kitchen"),
                        PC->GetInventory()->CountItem(Output.ItemID),Before+Output.Count);
                }
                UI->ShowRecipeList();
            }
        }
        const auto First=UI->SelectedRecipe;UI->HandleStationKey(EKeys::S);TestTrue(TEXT("S selects a different recipe"),First!=UI->SelectedRecipe);UI->HandleStationKey(EKeys::W);TestEqual(TEXT("W returns to first recipe"),UI->SelectedRecipe,First);
        UI->HandleStationKey(EKeys::Enter);TestTrue(TEXT("Enter opens recipe details"),UI->bDetails);UI->HandleStationKey(EKeys::Escape);TestFalse(TEXT("Detail cancel returns to list"),UI->bDetails);TestTrue(TEXT("Detail cancel keeps UI open"),UI->IsOpen());
        const FName RecipeID=Cook?TEXT("PLAN_PROLOGUE_APPLE_TEA_01"):TEXT("PLAN_WEAPON_SWORD_01");FICDefinitionResult Result;const auto* Recipe=D->Find<FICRecipeRow>(RecipeID,Result);
        if(TestNotNull(TEXT("Requested actual DT recipe"),Recipe))
        {
            const auto Output=Recipe->Results[0];const int32 Before=PC->GetInventory()->CountItem(Output.ItemID);
            UI->SelectRecipe(RecipeID);
            if (Cook)
            {
                const auto VitalState = *State->GetStoredCharacter(UICWorldStateSubsystem::PlayerId());
                auto Depleted = VitalState;
                Depleted.SP = 0.f;
                TestTrue(TEXT("The production transaction sees the player with zero SP"), State->SetCharacterState(Depleted));
                UI->MakeRecipe();
                TestFalse(TEXT("Cooking with insufficient SP cannot start a job"), UI->ActiveJob.IsValid());
                const auto* Notice=UI->GetWidgetFromName(TEXT("StationErrorNotice"));
                TestTrue(TEXT("A real failed recipe shows its watercolor notice"),Notice&&Notice->IsVisible());
                if (Notice)
                {
                    FPlatformProcess::SleepNoStats(3.30f);
                    UI->NativeTick(FGeometry(),.01f);
                    TestEqual(TEXT("The recipe failure notice automatically hides"),Notice->GetVisibility(),ESlateVisibility::Collapsed);
                }
                TArray<UUserWidget*> Bubbles;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(PC, Bubbles, UICHungerBubble::StaticClass(), false);
                TestTrue(TEXT("SP rejection creates a hunger bubble for the player"), Bubbles.ContainsByPredicate([PC](const UUserWidget* Bubble)
                    { return Bubble->GetOwningPlayer() == PC; }));
                State->SetCharacterState(VitalState);
            }
            UI->MakeRecipe();const FGuid Job=UI->ActiveJob;
            const auto* ErrorText = Cast<UTextBlock>(UI->GetWidgetFromName(TEXT("TXT_Error")));
            if (!TestTrue(FString::Printf(TEXT("Make starts real %s production (%s)"), Kind,
                ErrorText ? *ErrorText->GetText().ToString() : TEXT("")), Job.IsValid()))
            {UI->CloseStation();Station->Destroy();continue;}
            auto* Production=GI->GetSubsystem<UICProductionSubsystem>();
            auto* Second=World->SpawnActor<AICCraftingStation>(Class,FVector(500,0,0),FRotator::ZeroRotator);
            Second->RecipeAnchorID=Station->RecipeAnchorID;
            Second->WorkAnchorID=Cook?TEXT("HOUSE_WORK_KITCHEN_B"):TEXT("HOUSE_WORK_BENCH_B");
            FGuid OtherJob;FString Reason;
            TestFalse(TEXT("The first bench rejects an additional job"),Production->StartRecipe(RecipeID,Station->WorkAnchorID,PC->GetInventory(),OtherJob,Reason));
            TestTrue(TEXT("A second bench runs its own job"),Production->StartRecipe(RecipeID,Second->WorkAnchorID,PC->GetInventory(),OtherJob,Reason));
            if (Cook)
            {
                auto Existing = State->ExportState();
                auto& OldJob = Existing.ProductionJobs.FindChecked(Job);
                OldJob.DurationPlaySeconds = 5600.0;
                OldJob.CompletesAtPlaySecond = OldJob.StartedAtPlaySecond + OldJob.DurationPlaySeconds;
                TestTrue(TEXT("An existing save can contain a long-running cooking job"), State->ApplyWorldProgress(Existing));
                Time->AdvanceClock(.01, false);
                TestEqual(TEXT("Existing cooking jobs take on the revised recipe duration"),
                    State->ExportState().ProductionJobs.FindChecked(Job).DurationPlaySeconds, Recipe->WorkDurationPlaySeconds);
            }
            const double Half=Recipe->WorkDurationPlaySeconds/2;
            Time->AdvanceClock(Half,false);UI->NativeTick(FGeometry(),.01f);
            auto* Bar=Cast<UProgressBar>(UI->GetWidgetFromName(TEXT("BAR_Work")));TestTrue(TEXT("The production gauge reaches halfway"),Bar&&FMath::IsNearlyEqual(Bar->GetPercent(),.5f,.02f));
            auto* Pages=Cast<UWidgetSwitcher>(UI->GetWidgetFromName(TEXT("StationPages")));
            TestTrue(TEXT("The work page is active before completion"),Pages&&Pages->GetActiveWidgetIndex()==2);
            TestFalse(TEXT("The collect button is hidden during production"),UI->GetWidgetFromName(TEXT("BTN_Collect"))&&UI->GetWidgetFromName(TEXT("BTN_Collect"))->IsVisible());
            TestEqual(TEXT("The result is not given before production completes"),PC->GetInventory()->CountItem(Output.ItemID),Before);
            auto* Back = Cast<UButton>(UI->GetWidgetFromName(TEXT("BTN_ProgressBack")));
            if (TestNotNull(TEXT("The progress page has a back-to-list button"), Back)) Back->OnClicked.Broadcast();
            TestTrue(TEXT("Back opens the recipe list while the job is running"), Pages && Pages->GetActiveWidgetIndex()==0);
            TestFalse(TEXT("The recipe list has no active details job selected"), UI->ActiveJob.IsValid());
            TestTrue(TEXT("The background job is still present"), State->ExportState().ProductionJobs.Contains(Job));
            UI->CloseStation();TestTrue(TEXT("Background production continues after closing"),Time->IsRunning());
            UI->OpenStation(Station);UI->SelectQueuedJob(OtherJob);
            TestFalse(TEXT("A job can only be selected at its own bench"),UI->ActiveJob.IsValid());
            UI->SelectQueuedJob(Job);TestEqual(TEXT("Reopening allows resuming the same job"),UI->ActiveJob,Job);
            Time->AdvanceClock(Half+.01,false);UI->NativeTick(FGeometry(),.01f);
            UI->MakeRecipe();TestEqual(TEXT("Actual item granted once"),PC->GetInventory()->CountItem(Output.ItemID),Before+Output.Count);
            auto* Receipt=UI->GetWidgetFromName(TEXT("TXT_Receipt"));
            TestTrue(TEXT("The result receipt opens only after collection"),Pages&&Receipt&&
                Pages->GetActiveWidget()&&Receipt->IsChildOf(Pages->GetActiveWidget()));
            TestTrue(TEXT("The second bench can collect independently"),Production->CompleteJob(OtherJob,PC->GetInventory(),Reason));
            Second->Destroy();
        }
        UI->CloseStation();Station->Destroy();
    }
    Player->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCraftingStationReachCheck,"IC.Life.CraftingStationActualFInteraction",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCraftingStationReachCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);World->InitializeActorsForPlay(FURL(),false);
    auto* PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
    auto* Player=World->SpawnActor<AICPlayerCharacter>();PC->Possess(Player);
    Player->EnableCombat(true,true);
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("주방 F키 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;Initial.Characters.Add(P.CharacterId,P);
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();State->RestoreState(Initial);Player->InitializeState(P.CharacterId);Player->Inventory->BindWorldState(State);
    PC->bCreated=true;PC->Menu.Reset();auto* Time=GI->GetSubsystem<UICTimeSubsystem>();Time->SetRunning(true);Time->SetMenuPaused(false);
    Player->Camera->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    for(const auto* Path:{TEXT("/Game/IsekaiClass/Life/Cooking/BP_IC_Kitchen.BP_IC_Kitchen_C"),TEXT("/Game/IsekaiClass/Life/Crafting/BP_IC_CraftingTable.BP_IC_CraftingTable_C")})
    {
        auto* Class=LoadClass<AICCraftingStation>(nullptr,Path);auto* Station=Class?World->SpawnActor<AICCraftingStation>(Class,FVector(5000,0,0),FRotator::ZeroRotator):nullptr;
        if(!TestNotNull(TEXT("Assembled station loads"),Station))continue;
        FBox Bounds(ForceInit);TInlineComponentArray<UStaticMeshComponent*> Meshes;Station->GetComponents(Meshes);
        for(const auto* Mesh:Meshes)if(Mesh->GetStaticMesh()&&Mesh->IsVisible())Bounds+=Mesh->CalcBounds(Mesh->GetComponentTransform()).GetBox();
        if(!TestTrue(TEXT("Station has visible furniture geometry"),Bounds.IsValid!=0)){Station->Destroy();continue;}
        const FVector Position(Bounds.Min.X-80,Bounds.GetCenter().Y,Bounds.Min.Z+96);
        TestTrue(TEXT("Reproduces an accessible edge outside the old pivot reach"),FVector::Distance(Position,Station->GetActorLocation())>250.f);
        Player->SetActorLocation(Position);PC->SetControlRotation(FRotator::ZeroRotator);
        const FVector Camera=Position+FVector(-180,0,140);Player->Camera->SetWorldLocationAndRotation(Camera,(Bounds.GetCenter()-Camera).Rotation());
        TestEqual(TEXT("F selector finds the visible edge of the station"),PC->FindInteractionTarget(),static_cast<AICInteractionActor*>(Station));
        if (!PC->InputComponent) PC->InitInputSystem();
        FModifyContextOptions Options;
        Options.bForceImmediately = true;
        PC->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->RequestRebuildControlMappings(Options);
        auto Wheel = [&](float Delta)
        {
            auto* Input = CastChecked<UEnhancedPlayerInput>(PC->PlayerInput);
            PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0),
                EKeys::MouseWheelAxis, Delta, .016f, 1, FPlatformTime::Cycles64()));
            Input->ProcessInputStack({PC->InputComponent}, .016f, false);
        };
        auto* Drop = World->SpawnActor<AICDroppedItem>(Camera + Player->Camera->GetForwardVector() * 75, FRotator::ZeroRotator);
        PC->PlayerTick(.016f);
        TestTrue(TEXT("Overlapping pickup and station show wheel choices"), PC->InteractionHint.Contains(TEXT("휠")));
        const float ArmBefore = Player->CameraArm->TargetArmLength;
        Wheel(-1);
        PC->PlayerTick(.016f);
        const auto StationAction = ICInteractionPrompt::Describe(*Station, *PC).Label.ToString();
        auto SelectedPrompt = [PC]() {
            return PC->InteractionPrompts.FindByPredicate([](const FICInteractionPrompt& Row) { return Row.bSelected; });
        };
        const auto* StationPrompt = SelectedPrompt();
        TestTrue(TEXT("Wheel down highlights the station's action"), StationPrompt && StationPrompt->bAllowsInput && StationPrompt->Label.ToString() == StationAction);
        Player->UpdateCameraDistance(1);
        TestEqual(TEXT("Selecting a target does not zoom"), Player->CameraArm->TargetArmLength, ArmBefore);
        Wheel(1);
        PC->PlayerTick(.016f);
        const auto* PickupPrompt = SelectedPrompt();
        TestTrue(TEXT("Wheel up returns to pickup"), PickupPrompt && PickupPrompt->bAllowsInput && PickupPrompt->Label.ToString().StartsWith(TEXT("줍기")));
        Drop->Destroy();
        PC->HandleInputCommand(EICInputCommand::Interact,0);
        TestTrue(TEXT("Vanished selection cannot open the station instead"), PC->Menu.IsEmpty());
        PC->PlayerTick(.016f);
        TestFalse(TEXT("Single station does not show the wheel selector"), PC->InteractionHint.Contains(TEXT("휠")));
        PC->HandleInputCommand(EICInputCommand::Interact,0);TestEqual(TEXT("Actual F input opens the station screen"),PC->Menu,FString(TEXT("Station")));
        TestEqual(TEXT("Actual F input selects the station's production anchor"),PC->ActiveWorkAnchor,Station->WorkAnchorID);
        TArray<UUserWidget*> Widgets;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(PC,Widgets,UICCraftingStationWidget::StaticClass(),false);
        for(auto* Widget:Widgets)if(auto* UI=Cast<UICCraftingStationWidget>(Widget);UI&&UI->IsOpen())UI->CloseStation();
        auto* Wall=World->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Wall);Wall->AddInstanceComponent(Box);Wall->SetRootComponent(Box);Box->SetBoxExtent(FVector(10,1000,1000));Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Block);Box->RegisterComponent();Wall->SetActorLocation(Position+FVector(40,0,0));
        TestNull(TEXT("A wall still blocks station interaction"),PC->FindInteractionTarget());Wall->Destroy();
        Player->SetActorLocation(Position-FVector(400,0,0));TestNull(TEXT("Distant furniture still remains outside reach"),PC->FindInteractionTarget());Station->Destroy();
    }
    Player->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return !HasAnyErrors();
}
#endif
