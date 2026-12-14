// 씨앗을 심고 작물을 수확하는 흐름이 실제 게임 상태에 반영되는지 검사합니다.
// 텃밭에 심을 조건, 시간 진행과 산출물 지급을 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "Widgets/SOverlay.h"
#include "Components/StaticMeshComponent.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Codex/ICCodexSubsystem.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Life/Production/ICGatheringSubsystem.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Life/World/ICPlayerHomeActors.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Life/World/ICPlayerHouse.h"
#include "Life/World/ICHouseStyleRow.h"
#include "Engine/DataTable.h"
#include "Save/ICSaveGame.h"
#include "Save/ICSaveSubsystem.h"
#include "Life/Crafting/ICCraftingStation.h"
#include "Life/Crafting/ICGrowthDesk.h"
#include "Life/Production/ICProductionSubsystem.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "Inventory/Actors/ICChestPresentationComponent.h"
#include "UI/Life/ICCraftingStationWidget.h"
#include "UI/Life/ICGrowthDeskWidget.h"
#include "UI/Life/ICStorageWidget.h"
#include "UI/Life/ICEnhancementWidget.h"
#include "UI/Life/ICPlayerHouseWidget.h"
#include "UI/Life/ICLifeWidgets.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"

namespace ICPlantingChecks
{
struct FSession
{
    UGameInstance* GI=NewObject<UGameInstance>(GEngine);
    UWorld* World=nullptr;
    UICWorldStateSubsystem* State=nullptr;
    UICTimeSubsystem* Time=nullptr;
    UICDefinitionSubsystem* Definitions=nullptr;
    UICGatheringSubsystem* Gather=nullptr;
    AICPlayerController* PC=nullptr;
    AICPlayerCharacter* Player=nullptr;
    UICInventoryComponent* Bag=nullptr;
    FSession()
    {
        GI->InitializeStandalone();World=GI->GetWorld();
        auto& Context=*GEngine->GetWorldContextFromWorld(World);
        auto* Viewport=NewObject<UGameViewportClient>(GEngine);Context.GameViewport=Viewport;
        Viewport->Init(Context,GI,false);World->InitializeActorsForPlay(FURL(),false);
        PRAGMA_DISABLE_DEPRECATION_WARNINGS
        Viewport->SetViewportOverlayWidget(nullptr,SNew(SOverlay));
        PRAGMA_ENABLE_DEPRECATION_WARNINGS
        State=GI->GetSubsystem<UICWorldStateSubsystem>();Time=GI->GetSubsystem<UICTimeSubsystem>();
        Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();Gather=GI->GetSubsystem<UICGatheringSubsystem>();
        PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
        Player=World->SpawnActor<AICPlayerCharacter>();PC->Possess(Player);PC->bCreated=true;PC->Menu.Reset();
        FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("심기 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
        FICCharacterState Character;Character.CharacterId=UICWorldStateSubsystem::PlayerId();Character.Kind=EICCharacterKind::Player;
        Initial.Characters.Add(Character.CharacterId,Character);State->RestoreState(Initial);
        // This isolated world deliberately does not begin gameplay; initialize the same
        // GAS components that BeginPlay supplies before binding the character state.
        Player->EnableCombat(true,true);
        Player->InitializeState(Character.CharacterId);Bag=Player->Inventory;Bag->BindWorldState(State);
        Time->SetRunning(true);Time->SetMenuPaused(false);
    }
    ~FSession()
    {
        Gather->CancelGather();Player->ReleaseForLoad();GI->Shutdown();
        GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    }
    AICFarmPlot* Plot()
    {
        auto* Type=LoadClass<AICFarmPlot>(nullptr,TEXT("/Game/IsekaiClass/Life/Farming/Blueprints/BP_IC_FarmPlot.BP_IC_FarmPlot_C"));
        return Type?World->SpawnActor<AICFarmPlot>(Type,Player->GetActorLocation()+FVector(180,0,0),FRotator::ZeroRotator):nullptr;
    }
    void Step(double Seconds){Time->AdvanceClock(Seconds,false);Gather->Tick(Seconds);}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPlantingProgressCheck,"IC.Life.Planting.ProgressAndSeedConsumption",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPlantingProgressCheck::RunTest(const FString&)
{
    ICPlantingChecks::FSession F;
    for(int32 Index=1;Index<=5;++Index)
    {
        const FName CropID(*FString::Printf(TEXT("CRP_R01_%02d"),Index));FICDefinitionResult Lookup;
        const auto* Crop=F.Definitions->Find<FICCropRow>(CropID,Lookup);
        if(!TestNotNull(TEXT("Default crop DT exists"),Crop))return false;
        const auto* Work=F.Definitions->Find<FICProductionRow>(Crop->PlantingProductionID,Lookup);
        if(!TestNotNull(TEXT("Planting duration is defined"),Work))return false;
        auto* Plot=F.Plot();if(!TestNotNull(TEXT("Actual farm blueprint loads"),Plot))return false;
        TestTrue(TEXT("Newly placed plots have no hardcoded anchor"),Plot->PointID.IsNone());
        TestTrue(TEXT("Seed fixture commits"),F.Bag->AddItem(Crop->SeedItemID,2,false));
        TestTrue(TEXT("Selecting this seed starts timed planting"),F.Gather->StartPlant(Plot,F.PC,CropID));
        TestTrue(TEXT("Planting work presentation starts"),F.Player->LifeActions->IsWorking());
        F.Step(Work->DurationPlaySeconds/2);Plot->RefreshLife();F.Gather->Tick(0);
        TestTrue(TEXT("Refreshing an empty plot does not cancel pending planting"),F.Gather->IsGathering());
        TestEqual(TEXT("Seed remains until completion"),F.Bag->CountItem(Crop->SeedItemID),2);
        TestFalse(TEXT("No crop record before completion"),F.State->ExportState().Crops.Contains(Plot->GetFName()));
        F.Step(Work->DurationPlaySeconds/2+.01);
        TestFalse(TEXT("Planting finishes after its DT duration"),F.Gather->IsGathering());
        TestFalse(TEXT("Work presentation ends"),F.Player->LifeActions->IsWorking());
        TestEqual(TEXT("Completion consumes exactly one seed"),F.Bag->CountItem(Crop->SeedItemID),1);
        TestEqual(TEXT("Crop immediately displays growth stage one"),Plot->GetGrowthStage(),0);
        TestNotNull(TEXT("Planted crop has a visible mesh"),Plot->VisualMesh->GetStaticMesh().Get());
        const auto Snapshot=F.State->ExportState();const auto* Saved=Snapshot.Crops.Find(Plot->GetFName());
        if(TestNotNull(TEXT("Crop persists using the placed actor's unique name"),Saved))TestEqual(TEXT("Correct selected crop persists"),Saved->CropID,CropID);
        F.Step(Work->DurationPlaySeconds);
        TestEqual(TEXT("Extra ticks cannot consume a second seed"),F.Bag->CountItem(Crop->SeedItemID),1);
        TestFalse(TEXT("An occupied plot cannot replay planting"),F.Gather->StartPlant(Plot,F.PC,CropID));
        TestFalse(TEXT("Rejected planting does not play work presentation"),F.Player->LifeActions->IsWorking());
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPlacedFarmPlantingCheck,"IC.Life.Planting.PlacedOpenWorldPlots",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPlacedFarmPlantingCheck::RunTest(const FString&)
{
    auto* Map=LoadObject<UWorld>(nullptr,TEXT("/Game/IsekaiClass/World/Maps/L_OpenWorld.L_OpenWorld"));
    if(!TestTrue(TEXT("Current saved open world loads"),Map&&Map->PersistentLevel))return false;
    ICPlantingChecks::FSession F;FICDefinitionResult Lookup;
    const FName CropID=TEXT("CRP_R01_01");const auto* Crop=F.Definitions->Find<FICCropRow>(CropID,Lookup);
    const auto* Work=Crop?F.Definitions->Find<FICProductionRow>(Crop->PlantingProductionID,Lookup):nullptr;
    if(!TestNotNull(TEXT("Current planting production loads"),Work))return false;
    int32 PlotCount=0;
    for(const auto& Actor:Map->PersistentLevel->Actors)if(auto* Placed=Cast<AICFarmPlot>(Actor.Get()))
    {
        FActorSpawnParameters Params;Params.Name=Placed->GetFName();
        auto* Plot=F.World->SpawnActor<AICFarmPlot>(Placed->GetClass(),F.Player->GetActorLocation()+FVector(180,0,0),FRotator::ZeroRotator,Params);
        if(!TestNotNull(TEXT("Placed farm plot class spawns"),Plot))return false;
        Plot->PointID=Placed->PointID;F.Bag->AddItem(Crop->SeedItemID,1,false);
        TestTrue(*FString::Printf(TEXT("Current placed plot %s accepts a seed"),*Placed->GetName()),F.Gather->StartPlant(Plot,F.PC,CropID));
        F.Step(Work->DurationPlaySeconds+.01);
        TestEqual(TEXT("Placed plot consumes its seed"),F.Bag->CountItem(Crop->SeedItemID),0);
        TestEqual(TEXT("Placed plot displays its crop"),Plot->GetGrowthStage(),0);++PlotCount;
    }
    TestTrue(TEXT("Current open world contains farm plots"),PlotCount>0);
    TestEqual(TEXT("Each placed plot saves independently"),F.State->ExportState().Crops.Num(),PlotCount);
    AddInfo(FString::Printf(TEXT("Verified all %d currently placed open-world plots"),PlotCount));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPlantingCancellationCheck,"IC.Life.Planting.CancelAndRevalidate",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPlantingCancellationCheck::RunTest(const FString&)
{
    ICPlantingChecks::FSession F;auto* Plot=F.Plot();if(!TestNotNull(TEXT("Farm blueprint loads"),Plot))return false;
    const FName CropID=TEXT("CRP_R01_01"),Seed=TEXT("ITM_R01_SEED_01");FText Failure;
    TestFalse(TEXT("Missing seed rejects planting before the animation"),F.Gather->StartPlant(Plot,F.PC,CropID));
    TestFalse(TEXT("Missing seed produces no work animation"),F.Player->LifeActions->IsWorking());
    TestFalse(TEXT("Missing seed reports a reason"),F.PC->Notice.IsEmpty());
    F.Bag->AddItem(Seed,1,false);
    TestTrue(TEXT("Planting starts before cancellation"),F.Gather->StartPlant(Plot,F.PC,CropID));F.Step(1);
    F.Gather->CancelGather();F.Step(5);
    TestEqual(TEXT("Cancellation keeps the seed"),F.Bag->CountItem(Seed),1);
    TestTrue(TEXT("Cancellation creates no saved crop"),F.State->ExportState().Crops.IsEmpty());
    TestTrue(TEXT("Retry can start immediately"),F.Gather->StartPlant(Plot,F.PC,CropID));
    F.Bag->Consume(Seed,1);F.Step(5);
    TestTrue(TEXT("Losing the seed during work cannot create a free crop"),F.State->ExportState().Crops.IsEmpty());
    TestEqual(TEXT("Failed completion leaves the plot definition empty"),Plot->DefinitionID,NAME_None);
    F.Bag->AddItem(Seed,1,false);
    TestTrue(TEXT("Failed completion leaves the plot usable"),F.Gather->StartPlant(Plot,F.PC,CropID));F.Step(5);
    TestEqual(TEXT("Successful retry consumes one seed"),F.Bag->CountItem(Seed),0);
    TestEqual(TEXT("Successful retry creates exactly one crop"),F.State->ExportState().Crops.Num(),1);
    TestFalse(TEXT("Completion cannot replace an occupied plot"),Plot->CompletePlayerAction(F.PC,TEXT("CRP_R01_02"),Failure));
    TestEqual(TEXT("Rejected completion retains original crop"),Plot->DefinitionID,CropID);
    F.Time->JumpGameMinutes(1440*6);Plot->RefreshLife();
    TestTrue(TEXT("A planted crop grows and can be harvested"),Plot->CompletePlayerAction(F.PC,NAME_None,Failure));
    TestTrue(TEXT("Harvest frees the saved plot"),F.State->ExportState().Crops.IsEmpty());
    F.Bag->AddItem(Seed,1,false);
    TestTrue(TEXT("Harvested plot can be replanted"),F.Gather->StartPlant(Plot,F.PC,CropID));F.Step(5);
    TestEqual(TEXT("Replanting consumes exactly one seed"),F.Bag->CountItem(Seed),0);
    return !HasAnyErrors();
}
struct FICHouseRuntimeChecks
{
    static AActor* Spawn(AICPlayerHouse& House, const FICHousePiece& Piece)
    {
        auto* Actor=House.SpawnPiece(Piece);
        if (Actor) House.Placed.Add(Piece.ID,Actor);
        return Actor;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFreeFurnitureRuntimeCheck,"IC.House.FreeFurnitureRuntime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICFreeFurnitureRuntimeCheck::RunTest(const FString&)
{
    ICPlantingChecks::FSession F;
    auto* House=F.World->SpawnActor<AICPlayerHouse>();
    auto Snapshot=F.State->ExportState();Snapshot.PlayerHouse.SetStarterLayout();
    F.State->RestoreState(Snapshot);
    FICHousePiece Desk;Desk.ID=FGuid::NewGuid();Desk.Kind=EICHousePiece::Workbench1;Desk.Variant=TEXT("ATLAS_STATION_CRAFT_01");
    Desk.Cell={30,-11};Desk.SetPlacementSize();Desk.bFreePlacement=true;Desk.PlacementOffset={13,-24,0};
    TestTrue(TEXT("Actual placement accepts a workstation between grid positions"),House->CanPlace(Desk));
    Snapshot.PlayerHouse.Pieces.Add(Desk);F.State->RestoreState(Snapshot);
    auto* Actor=FICHouseRuntimeChecks::Spawn(*House,Desk);
    if(!TestNotNull(TEXT("Actual furniture actor is created"),Actor))return false;
    auto Overlap=Desk;Overlap.ID=FGuid::NewGuid();Overlap.PlacementOffset.X+=10;
    TestFalse(TEXT("Actual collision prevents intersecting furniture"),House->CanPlace(Overlap));
    FICHousePiece Decor;Decor.ID=FGuid::NewGuid();Decor.Kind=EICHousePiece::Decor;Decor.Variant=TEXT("BASE_Decor_01");
    Decor.Cell=Desk.Cell;Decor.SetPlacementSize();Decor.bFreePlacement=true;Decor.SupportPieceID=Desk.ID;
    Decor.PlacementOffset={13,-24,Actor->GetComponentsBoundingBox(true).Max.Z-House->GetPlotTransform().GetLocation().Z};
    TestFalse(TEXT("Old decorative items cannot be installed in the garden"),House->CanPlace(Decor));
    auto Outside=Desk;Outside.ID=FGuid::NewGuid();Outside.Cell={36,-11};
    TestFalse(TEXT("Furniture cannot cross the unlocked plot edge"),House->CanPlace(Outside));
    auto* Save=NewObject<UICSaveGame>();Save->WorldState=Snapshot;TArray<uint8> Bytes;
    UICSaveGame::EncodeForFile(Save,Bytes);const auto* Loaded=UICSaveGame::DecodeFile(Bytes);
    const auto* Saved=Loaded?Loaded->WorldState.PlayerHouse.Find(Desk.ID):nullptr;
    TestTrue(TEXT("Save/load preserves the exact free position"),Saved&&Saved->bFreePlacement&&Saved->PlacementOffset.Equals(Desk.PlacementOffset,.001));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICBuiltFarmAtlasCycleCheck,"IC.Life.Planting.BuiltFarmAtlasCycle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICBuiltFarmAtlasCycleCheck::RunTest(const FString&)
{
    ICPlantingChecks::FSession F;
    auto* House=F.World->SpawnActor<AICPlayerHouse>();
    auto Base=F.State->ExportState();
    Base.PlayerHouse.SetStarterLayout();
    TestTrue(TEXT("Starter house fixture restores"),F.State->RestoreState(Base));
    TArray<AICFarmPlot*> Plots;
    for(const auto& Piece:Base.PlayerHouse.Pieces) if(Piece.Kind==EICHousePiece::FarmPlot)
    {
        auto* Plot=Cast<AICFarmPlot>(FICHouseRuntimeChecks::Spawn(*House,Piece));
        if(!TestNotNull(TEXT("Construction creates a functional farm actor"),Plot))return false;
        TestTrue(TEXT("Construction farm has a persistent HOUSE_FIELD identity"),Plot->PointID.ToString().StartsWith(TEXT("HOUSE_FIELD_")));
        Plots.Add(Plot);
    }
    if(!TestEqual(TEXT("Six starter farms are functional actors"),Plots.Num(),6))return false;
    auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_Crop.DT_IC_Crop"));
    if(!TestNotNull(TEXT("Live crop DataTable exists"),Table))return false;
    int32 Audited=0,Exercised=0;
    for(FName ID:Table->GetRowNames())
    {
        const auto* Row=Table->FindRow<FICCropRow>(ID,TEXT("Atlas farm audit"));
        if(!Row||Row->bDeprecated||Row->bTestOnly||Row->RegionID.IsNone())continue;
        FICDefinitionResult Lookup;
        TestNotNull(*FString::Printf(TEXT("%s seed resolves"),*ID.ToString()),F.Definitions->Find<FICItemRow>(Row->SeedItemID,Lookup));
        const auto* PlantWork=F.Definitions->Find<FICProductionRow>(Row->PlantingProductionID,Lookup);
        const auto* HarvestWork=F.Definitions->Find<FICProductionRow>(Row->HarvestProductionID,Lookup);
        if(!TestTrue(TEXT("Both production definitions resolve"),PlantWork&&HarvestWork))return false;
        if(!TestTrue(TEXT("Crop has stages and yields"),Row->GrowthStages.Num()>1&&!Row->HarvestYields.IsEmpty()))return false;
        double Total=0;
        for(int32 I=0;I<Row->GrowthStages.Num();++I)
        {
            const auto& Stage=Row->GrowthStages[I];
            TestFalse(TEXT("Growth stage mesh is assigned"),Stage.Mesh.IsNull());
            TestTrue(TEXT("Only final stage is harvestable"),Stage.bHarvestable==(I==Row->GrowthStages.Num()-1));
            if(I<Row->GrowthStages.Num()-1)TestTrue(TEXT("Growing stages take positive time"),Stage.DurationGameMinutes>0);
            else TestEqual(TEXT("Mature stage has no extra hidden wait"),Stage.DurationGameMinutes,0.);
            Total+=Stage.DurationGameMinutes;
        }
        for(const auto& Yield:Row->HarvestYields)TestTrue(TEXT("Harvest reward resolves with positive count"),Yield.Count>0&&F.Definitions->Find<FICItemRow>(Yield.ItemID,Lookup));
        TestTrue(TEXT("Constructed farms are not restricted to old anchors"),Row->AllowedPlotAnchorIDs.IsEmpty());
        ++Audited;
        if(Row->RegionID!=TEXT("R01"))continue;
        TestTrue(TEXT("Reset only the isolated test state"),F.State->RestoreState(Base));
        auto* Plot=Plots[Exercised%Plots.Num()];
        for(auto* Other:Plots)Other->RefreshLife();
        F.Player->SetActorLocation(Plot->GetActorLocation()+FVector(150,0,120),false);
        TestTrue(TEXT("Give the selected current seed"),F.Bag->AddItem(Row->SeedItemID,1,false));
        if(!TestTrue(*FString::Printf(TEXT("%s starts planting on constructed plot"),*ID.ToString()),F.Gather->StartPlant(Plot,F.PC,ID)))return false;
        F.Step(PlantWork->DurationPlaySeconds+.01);
        TestEqual(TEXT("Exactly one seed is consumed"),F.Bag->CountItem(Row->SeedItemID),0);
        TestEqual(TEXT("Planted crop starts at stage zero"),Plot->GetGrowthStage(),0);
        TestFalse(TEXT("Unripe crop cannot be harvested"),Plot->IsHarvestable());
        const auto* Record=F.State->GetCropAt(Plot->PointID);
        if(!TestNotNull(TEXT("Stable construction ID holds the crop record"),Record))return false;
        const double PlantedAt=Record->PlantedAtGameMinute;
        double Elapsed=0;
        for(int32 Stage=0;Stage<Row->GrowthStages.Num()-1;++Stage)
        {
            Elapsed+=Row->GrowthStages[Stage].DurationGameMinutes;
            F.Time->JumpGameMinutes(PlantedAt+Elapsed+.001-F.Time->GetClock().GameMinute);
            Plot->RefreshLife();
            TestEqual(TEXT("Time advances the crop to the next real mesh"),Plot->GetGrowthStage(),Stage+1);
            TestEqual(TEXT("Displayed mesh matches current DT stage"),Plot->VisualMesh->GetStaticMesh().Get(),Row->GrowthStages[Stage+1].Mesh.LoadSynchronous());
        }
        auto* Save=NewObject<UICSaveGame>();Save->WorldState=F.State->ExportState();Save->Clock=F.Time->GetClock();TArray<uint8> Bytes;
        if(!TestTrue(TEXT("Crop state and clock serialize"),UICSaveGame::EncodeForFile(Save,Bytes)))return false;
        auto* Loaded=UICSaveGame::DecodeFile(Bytes);
        if(!TestNotNull(TEXT("Saved crop decodes"),Loaded))return false;
        TestTrue(TEXT("Crop state restores"),F.State->RestoreState(Loaded->WorldState));F.Time->RestoreClock(Loaded->Clock);Plot->RefreshLife();
        TestTrue(TEXT("Mature crop remains harvestable after loading"),Plot->IsHarvestable());
        TestTrue(TEXT("Harvest starts through the real gathering subsystem"),F.Gather->StartGather(Plot,F.PC));
        F.Step(HarvestWork->DurationPlaySeconds+.01);
        for(const auto& Yield:Row->HarvestYields)TestTrue(TEXT("Harvest grants the DT yield to inventory"),F.Bag->CountItem(Yield.ItemID)>=Yield.Count);
        TestFalse(TEXT("Harvest removes the crop record"),F.State->HasCropAt(Plot->PointID));
        TestNull(TEXT("Harvest removes the visible plant"),Plot->VisualMesh->GetStaticMesh().Get());
        FText Failure;TestFalse(TEXT("A second harvest cannot duplicate rewards"),Plot->CompletePlayerAction(F.PC,NAME_None,Failure));
        F.Bag->AddItem(Row->SeedItemID,1,false);
        TestTrue(TEXT("The same constructed farm accepts another seed"),F.Gather->StartPlant(Plot,F.PC,ID));
        F.Step(PlantWork->DurationPlaySeconds+.01);
        TestEqual(TEXT("Replanting returns to stage zero"),Plot->GetGrowthStage(),0);
        ++Exercised;
    }
    AddInfo(FString::Printf(TEXT("Audited %d active atlas crop rows; exercised %d R01 seed grades on all six constructed farms"),Audited,Exercised));
    TestTrue(TEXT("Current R01 grades were exercised"),Exercised>=20);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICStarterInstalledUtilitiesCheck,"IC.House.StarterInstalledUtilities",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICStarterInstalledUtilitiesCheck::RunTest(const FString&)
{
    ICPlantingChecks::FSession F;
    // Sleep performs its full recovery flow, but this isolated test must never write a user's save.
    auto* Saves=F.GI->GetSubsystem<UICSaveSubsystem>();
    Saves->ConfigureServices(F.State,F.Time,TEXT("IC_HouseUtilities_Automation"));
    Saves->AutoSaveHealthThreshold=1.f;
    auto* House=F.World->SpawnActor<AICPlayerHouse>();
    auto Snapshot=F.State->ExportState();
    if(!TestTrue(TEXT("Create furnished starter house"),Snapshot.PlayerHouse.SetStarterLayout()))return false;
    const auto Starter = Snapshot.PlayerHouse;
    const auto* Styles = FICHouseStyleRow::GetTable();
    if (!TestNotNull(TEXT("Garden workstation definitions are available"), Styles)) return false;
    int32 Column = Starter.GetBuildBounds().Min.X;
    for (const auto& Stock : Starter.ConstructionStock)
    {
        const auto* Style = Styles->FindRow<FICHouseStyleRow>(Stock.Key, TEXT("Garden utility test"), false);
        if (!Style || !Stock.Key.ToString().StartsWith(TEXT("ATLAS_STATION_"))) continue;
        FICHousePiece& Piece = Snapshot.PlayerHouse.Pieces.AddDefaulted_GetRef();
        Piece.ID = FGuid::NewGuid();
        Piece.Kind = Style->Kind;
        Piece.Variant = Stock.Key;
        Piece.Cell = {Column++, Starter.GetBuildBounds().Min.Y};
        Piece.bFreePlacement = true;
        Piece.SetPlacementSize();
    }
    TestTrue(TEXT("Garden stations are consumed from their placement stock"), Snapshot.PlayerHouse.ApplyStockDelta(Starter));
    const FName FarmRecipe(TEXT("RCP_ATLAS_H_ATLAS_FARM_PLOT"));
    const FName RetiredFloorRecipe(TEXT("RCP_ATLAS_H_BASE_FLOOR_01"));
    const TMap<FName,FName> LearnedRecipes = {
        {TEXT("BUILD"), FarmRecipe},
        {TEXT("CRAFT"), TEXT("PLAN_MIX_CRAFT_002")},
        {TEXT("SEW"), TEXT("PLAN_MIX_CRAFT_001")},
        {TEXT("WOOD"), TEXT("PLAN_MIX_CRAFT_003")},
        {TEXT("COOK"), TEXT("PLAN_MIX_FOOD_001")},
        {TEXT("SMOKE"), TEXT("PLAN_PROCESS_EXP_002")},
        {TEXT("FERMENT"), TEXT("PLAN_PROCESS_EXP_003")},
        {TEXT("DRY"), TEXT("PLAN_PROCESS_0")},
    };
    for (const auto& Recipe : LearnedRecipes) Snapshot.UnlockedRecipeIDs.Add(Recipe.Value);
    TestTrue(TEXT("Restore authored starter state"),F.State->RestoreState(Snapshot));
    auto* GardenClass=LoadClass<UICPlayerHouseWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerHouse.WBP_IC_PlayerHouse_C"));
    auto* Garden=GardenClass?CreateWidget<UICPlayerHouseWidget>(F.PC,GardenClass):nullptr;
    if (TestNotNull(TEXT("Garden uses its authored WBP"),Garden))
    {
        const auto Slate=Garden->TakeWidget();
        Garden->Configure(House);
        auto* Toggle=Cast<UButton>(Garden->GetWidgetFromName(TEXT("GardenToggleUI")));
        auto* Catalog=Garden->GetWidgetFromName(TEXT("HouseCatalog"));
        if (TestTrue(TEXT("Garden catalog and toggle are visible"),Toggle&&Catalog&&Catalog->IsVisible()))
        {
            Toggle->OnClicked.Broadcast();
            TestTrue(TEXT("Hide keeps the garden controls reachable while revealing the plot"),Toggle->IsVisible()&&!Catalog->IsVisible());
            Toggle->OnClicked.Broadcast();
            TestTrue(TEXT("Second click restores the current catalog"),Catalog->IsVisible());
        }
    }
    const auto CodexRecipes = F.GI->GetSubsystem<UICCodexSubsystem>()->Recipes(0);
    const auto CraftingRecipes = F.PC->GetCrafting()->GetRecipes(EPlayerRecipeType::Craft);
    TestTrue(TEXT("The field recipe is listed in the codex and at the workbench"),
        CodexRecipes.Contains(FarmRecipe) && CraftingRecipes.Contains(FarmRecipe));
    TestFalse(TEXT("The former floor blueprint is hidden in the codex and at the workbench"),
        CodexRecipes.Contains(RetiredFloorRecipe) || CraftingRecipes.Contains(RetiredFloorRecipe));
    auto* Production=F.GI->GetSubsystem<UICProductionSubsystem>();
    TSet<FName> WorkIDs;int32 StationCount=0,BedCount=0,ChestCount=0,DeskCount=0;
    for(const auto& Piece:Snapshot.PlayerHouse.Pieces)
    {
        if(!Piece.IsFurniture()||Piece.Kind==EICHousePiece::Stairs||Piece.IsLight())continue;
        auto* Actor=FICHouseRuntimeChecks::Spawn(*House,Piece);
        if(!TestNotNull(*FString::Printf(TEXT("Spawn actual installed %s"),*Piece.Variant.ToString()),Actor))return false;
        F.Player->SetActorLocation(Actor->GetActorLocation()+FVector(0,170,88),false);
        auto* ASC=F.Player->GetICAbilitySystem();const auto Vitals=ASC->Capture();
        ASC->SetVitals(Vitals.MaxHP,Vitals.MaxMP,Vitals.MaxSP);
        if(auto* Station=Cast<AICCraftingStation>(Actor))
        {
            ++StationCount;
            TestEqual(TEXT("Installed station is tier one"),Station->StationTier,1);
            TestEqual(TEXT("Construction ID is the production instance ID"),Station->StationInstanceID,Piece.ID);
            TestFalse(TEXT("Every station has an independent job slot"),WorkIDs.Contains(Station->WorkAnchorID));WorkIDs.Add(Station->WorkAnchorID);
            if(!TestTrue(TEXT("Placed station interaction opens its actual WBP"),Station->TryInteract(F.PC)))return false;
            TArray<UUserWidget*> Screens;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(F.World,Screens,UICCraftingStationWidget::StaticClass(),false);
            UICCraftingStationWidget* UI=nullptr;
            for(auto* Screen:Screens)if(auto* Candidate=Cast<UICCraftingStationWidget>(Screen);Candidate&&Candidate->IsOpen())UI=Candidate;
            if(!TestNotNull(TEXT("Actual workbench screen is open"),UI))return false;
            const auto WorkshopSlate=UI->TakeWidget();
            if(Station->StationType==TEXT("ENHANCE"))
            {
                F.Bag->AddItem(TEXT("EQP_WPN_SWORD_001"),1,false);
                const auto WeaponBag=F.Bag->GetSnapshot();
                const auto* Weapon=WeaponBag.Bag.Slots.FindByPredicate([](const auto& Item){return Item.ItemID==TEXT("EQP_WPN_SWORD_001");});
                if(!TestNotNull(TEXT("Enhancement weapon is in inventory"),Weapon))return false;
                const FGuid WeaponID=Weapon->InstanceID;FICDefinitionResult Lookup;
                const auto* Item=F.Definitions->Find<FICItemRow>(Weapon->ItemID,Lookup);
                const auto* Gear=Item?F.Definitions->Find<FICEquipmentRow>(Item->EquipmentID,Lookup):nullptr;
                const auto* Rule=Gear?F.Definitions->Find<FICEnhancementRow>(Gear->EnhancementID,Lookup):nullptr;
                if(!TestTrue(TEXT("Actual weapon has enhancement steps"),Rule&&!Rule->Steps.IsEmpty()))return false;
                const auto& Step=Rule->Steps[0];const FName Ore=Step.AllowedOreIDs[0];F.Bag->AddItem(Ore,Step.OreCount,false);
                UI->OpenGemcraft();
                auto* Host=CastChecked<UBorder>(UI->GetWidgetFromName(TEXT("EnhancementHost")));
                auto* Gemcraft=Cast<UICEnhancementWidget>(Host->GetContent());
                if(!TestTrue(TEXT("The dedicated gemcraft WBP has bag and ore slots"),Gemcraft&&Gemcraft->GetWidgetFromName(TEXT("EnhanceWeaponGrid"))&&
                    Gemcraft->GetWidgetFromName(TEXT("EnhanceOreGrid"))))return false;
                Gemcraft->SelectWeapon(WeaponID);
                Gemcraft->SelectOre(Ore);
                Gemcraft->Attempt();
                const FGuid Job=UI->ActiveJob;
                if(!TestTrue(TEXT("Inventory selection starts the enhancement and opens its progress"),Job.IsValid()))return false;
                F.Time->AdvanceClock(Step.WorkSeconds+.01,false);FString Message;
                UI->MakeRecipe();
                TestFalse(TEXT("Enhancement returns the weapon after its timer"),UI->ActiveJob.IsValid());
                TestTrue(TEXT("Returned weapon retains its identity"),F.Bag->GetSnapshot().Bag.Slots.ContainsByPredicate([WeaponID](const auto& Item){return Item.InstanceID==WeaponID;}));
                TestFalse(TEXT("Enhancement cannot be collected twice"),Production->CompleteJob(Job,F.Bag,Message));
            }
            else
            {
                if (Station->StationType==TEXT("CRAFT"))
                {
                    const auto* GemcraftButton=UI->GetWidgetFromName(TEXT("BTN_Gemcraft"));
                    TestTrue(TEXT("The workbench also has an inventory gemcraft entry"),GemcraftButton&&GemcraftButton->GetVisibility()==ESlateVisibility::Visible);
                }
                const FName RecipeID = LearnedRecipes.FindRef(Station->StationType);
                const auto* Recipe = F.PC->GetCrafting()->Find(RecipeID);
                if(!TestNotNull(*FString::Printf(TEXT("%s has an accessible current recipe"),*Station->StationType.ToString()),Recipe))return false;
                for(const auto& Ingredient:Recipe->Ingredients)TestTrue(TEXT("Provide actual recipe material"),F.Bag->AddItem(Ingredient.ItemID,Ingredient.Count,false));
                UI->SelectRecipe(RecipeID);
                TestEqual(TEXT("The actual station list includes this recipe"),UI->SelectedRecipe,RecipeID);
                const int32 Before=F.State->GetPlayerHouse().OwnedCount(Recipe->HousingVariant);
                UI->MakeRecipe();const FGuid Job=UI->ActiveJob;
                if(!TestTrue(*FString::Printf(TEXT("%s starts production from WBP"),*RecipeID.ToString()),Job.IsValid()))return false;
                FGuid Duplicate;FString Reason;
                TestFalse(TEXT("Occupied workstation rejects another job"),Production->StartRecipe(RecipeID,Station->WorkAnchorID,F.Bag,Duplicate,Reason));
                F.Time->AdvanceClock(Recipe->WorkDurationPlaySeconds+.1,false);UI->NativeTick(FGeometry(),.1f);UI->MakeRecipe();
                const auto Completed=F.State->ExportState();const auto* Receipt=Completed.ProductionJobs.Find(Job);
                TestTrue(TEXT("Actual WBP collection commits the result"),Receipt&&Receipt->bResultsCommitted);
                if(Recipe->ResultKind==EICProductionResultKind::HousingPart)
                    TestEqual(TEXT("Building parts go into construction stock"),F.State->GetPlayerHouse().OwnedCount(Recipe->HousingVariant),Before+Recipe->HousingCount);
                TestFalse(TEXT("Production cannot be collected twice"),Production->CompleteJob(Job,F.Bag,Reason));
            }
            UI->CloseStation();
        }
        else if(auto* Bed=Cast<AICLifeObjectActor>(Actor);Bed&&Piece.Kind==EICHousePiece::Bed)
        {
            ++BedCount;TestTrue(TEXT("Installed bed is player usable"),Bed->bPlayerCanSleep);
            TestTrue(TEXT("Installed bed has no affinity owner"),Bed->OwnerNPCID.IsNone());
            ASC->SetVitals(Vitals.MaxHP*.5f,Vitals.MaxMP*.5f,Vitals.MaxSP*.5f);
            const double Before=F.Time->GetClock().GameMinute;
            if(!TestTrue(TEXT("Bed interaction opens the sleep duration picker without assignment"),Bed->TryInteract(F.PC)))return false;
            TArray<UUserWidget*> SleepScreens;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(F.World, SleepScreens, UICSleepChoiceWidget::StaticClass(), false);
            UICSleepChoiceWidget* SleepChoice = nullptr;
            for (auto* Screen : SleepScreens)
                if (Screen->GetParent()) SleepChoice = CastChecked<UICSleepChoiceWidget>(Screen);
            if (!TestNotNull(TEXT("Eight-hour sleep is available"), SleepChoice)) return false;
            SleepChoice->Choose(480);
            SleepChoice->Confirm();
            TestTrue(TEXT("Player enters sleeping state"),F.Player->LifeActions->IsSleeping());
            for (int32 Tick = 0; Tick < 200 && F.Player->LifeActions->IsSleeping(); ++Tick)
                F.Player->LifeActions->TickComponent(.1f,LEVELTICK_All,nullptr);
            TestFalse(TEXT("Player wakes after the sleep sequence"),F.Player->LifeActions->IsSleeping());
            TestTrue(TEXT("Sleep advances game time"),F.Time->GetClock().GameMinute>Before);
            const auto Recovered=ASC->Capture();
            TestEqual(TEXT("Sleep restores HP"),Recovered.HP,Recovered.MaxHP);
            TestEqual(TEXT("Sleep restores SP"),Recovered.SP,Recovered.MaxSP);
        }
        else if(auto* Chest=Cast<AICPlayerStorage>(Actor))
        {
            ++ChestCount;TestTrue(TEXT("The cottage chest uses shared home storage"),Chest->bHome);
            if(!TestTrue(TEXT("Placed chest interaction starts opening"),Chest->TryInteract(F.PC)))return false;
            Chest->ChestPresentation->TickComponent(1.f,LEVELTICK_All,nullptr);
            if(!TestNotNull(TEXT("Installed chest opens storage WBP"),F.PC->StorageScreen.Get()))return false;
            TestEqual(TEXT("UI opens this chest's persistent container"),F.PC->StorageScreen->ContainerID,Chest->ContainerID);
            const FName Item(TEXT("ITM_NEW_R01_G01"));F.Bag->AddItem(Item,3,false);
            const int32 Source=F.Bag->GetSnapshot().Bag.Slots.IndexOfByPredicate([Item](const auto& I){return I.ItemID==Item;});FText Reason;
            TestTrue(TEXT("Deposit into this installed chest"),F.Bag->TransferAmount(Chest->ContainerID,Source,3,true,Reason));
            auto* Save=NewObject<UICSaveGame>();Save->WorldState=F.State->ExportState();Save->Clock=F.Time->GetClock();TArray<uint8> Bytes;
            TestTrue(TEXT("Chest contents serialize"),UICSaveGame::EncodeForFile(Save,Bytes));const auto* Loaded=UICSaveGame::DecodeFile(Bytes);
            const auto* Container=Loaded?Loaded->WorldState.Inventory.Storage.Find(Chest->ContainerID):nullptr;
            if(!TestNotNull(TEXT("Saved contents are attached to the same chest ID"),Container))return false;
            const int32 Slot=Container->Slots.IndexOfByPredicate([Item](const auto& I){return I.ItemID==Item&&I.Count>=3;});
            TestTrue(TEXT("Withdraw from the installed chest"),Slot!=INDEX_NONE&&F.Bag->TransferAmount(Chest->ContainerID,Slot,3,false,Reason));
            F.PC->StorageScreen->CloseStorage();Chest->ChestPresentation->TickComponent(1.f,LEVELTICK_All,nullptr);
            TestEqual(TEXT("Chest lid closes after use"),Chest->ChestPresentation->GetOpenAmount(),0.f);

            const FName RemovedChest(TEXT("HouseStorage_LegacyGardenFixture"));
            F.Bag->EnsureStorage(RemovedChest);
            const int32 Deposit = F.Bag->GetSnapshot().Bag.Slots.IndexOfByPredicate([Item](const auto& I) { return I.ItemID == Item; });
            if (!TestTrue(TEXT("Seed a removed chest with a recoverable item"), F.Bag->TransferAmount(RemovedChest,Deposit,3,true,Reason)))
                return false;
            if (!TestTrue(TEXT("A save with contents in a retired chest restores"), F.State->RestoreState(F.State->ExportState())))
                return false;
            if (!IsValid(Chest)) Chest = Cast<AICPlayerStorage>(FICHouseRuntimeChecks::Spawn(*House, Piece));
            if (!TestNotNull(TEXT("The home chest is available after restore"), Chest)) return false;
            TestTrue(TEXT("The home chest opens the recovered contents"), Chest->TryInteract(F.PC));
            Chest->ChestPresentation->TickComponent(1.f, LEVELTICK_All, nullptr);
            if (!TestNotNull(TEXT("The home chest opens the recovery page"), F.PC->StorageScreen.Get())) return false;
            const FName RecoveryPage(TEXT("PlayerBagOverflow_HouseStorage_LegacyGardenFixture"));
            TestEqual(TEXT("The original chest contents are reachable from the remaining chest"), F.PC->StorageScreen->ContainerID, RecoveryPage);
            const auto RecoveredInventory = F.Bag->GetSnapshot();
            if (const auto* Recovery = RecoveredInventory.Storage.Find(RecoveryPage))
            {
                const int32 RecoveredSlot = Recovery->Slots.IndexOfByPredicate([Item](const auto& I) { return I.ItemID == Item && I.Count == 3; });
                TestTrue(TEXT("The same stack can be withdrawn after conversion"), RecoveredSlot != INDEX_NONE &&
                    F.Bag->TransferAmount(RecoveryPage, RecoveredSlot, 3, false, Reason));
            }
            else AddError(TEXT("Retired chest contents were lost during conversion"));
            F.PC->StorageScreen->CloseStorage();
            Chest->ChestPresentation->TickComponent(1.f, LEVELTICK_All, nullptr);
        }
        else if(auto* Desk=Cast<AICGrowthDesk>(Actor))
        {
            ++DeskCount;TestTrue(TEXT("Installed growth desk opens"),Desk->TryInteract(F.PC));
            F.Bag->AddItem(TEXT("ITM_GROWTH_STR_01"),1,false);FText Reason;
            const int32 Before=F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId()).MainStats.STR;
            TestTrue(TEXT("Installed desk applies a real growth book"),Desk->ApplyBook(F.PC,UICWorldStateSubsystem::PlayerId(),TEXT("ITM_GROWTH_STR_01"),Reason));
            TestEqual(TEXT("Growth is permanent in character state"),F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId()).MainStats.STR,Before+1);
            TArray<UUserWidget*> Screens;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(F.World,Screens,UICGrowthDeskWidget::StaticClass(),false);
            for(auto* Screen:Screens)CastChecked<UICGrowthDeskWidget>(Screen)->CloseDesk();
        }
    }
    TestEqual(TEXT("All nine installable tier-one stations exercised"),StationCount,9);
    TestEqual(TEXT("Ground-floor bed exercised"),BedCount,1);TestEqual(TEXT("Ground-floor chest exercised"),ChestCount,1);
    TestEqual(TEXT("Growth desk exercised"),DeskCount,1);
    return !HasAnyErrors();
}
#endif
