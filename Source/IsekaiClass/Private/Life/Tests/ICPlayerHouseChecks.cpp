// 집의 배치, 저장 및 사용 동작을 실제 오브젝트로 검사합니다.
// 배치 제한과 생활 가구의 연결이 변경 후에도 작동하는지 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Data/Rows/Life/ICRecipeRow.h"
#include "Life/World/ICHouseBuildTypes.h"
#include "Save/ICSaveGame.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICHouseGridCompatibilityCheck, "IC.House.HalfCellGrid",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICHouseGridCompatibilityCheck::RunTest(const FString&)
{
    auto* Save = NewObject<UICSaveGame>();
    auto& Old = Save->WorldState.PlayerHouse;
    Old.PlotTier = 3;
    const auto Add = [&Old](FIntPoint Cell, EICHousePiece Kind)
    {
        auto& Piece = Old.Pieces.AddDefaulted_GetRef();
        Piece.ID = FGuid::NewGuid();
        Piece.Cell = Cell;
        Piece.Kind = Kind;
        return Piece.ID;
    };
    const auto FloorID = Add({10, -4}, EICHousePiece::Floor);
    const auto WallID = Add({10, -4}, EICHousePiece::Wall);
    const auto BedID = Add({10, -4}, EICHousePiece::Bed);
    const auto FarmID = Add({12, -4}, EICHousePiece::FarmPlot);
    const auto RecentFloorID = Add({28, -6}, EICHousePiece::Floor);
    Old.Pieces.Last().FootprintCells = 1;
    const auto RecentBedID = Add({28, -6}, EICHousePiece::Bed);
    Old.Pieces.Last().FootprintCells = 1;
    Old.Beds.Add(TEXT("NPC_R01_001"), BedID);
    Old.FarmWorkers.Add(FarmID, TEXT("NPC_R01_002"));
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Old unversioned cells serialize"), UICSaveGame::EncodeForFile(Save, Bytes))) return false;
    auto* Loaded = UICSaveGame::DecodeFile(Bytes);
    if (!TestNotNull(TEXT("An existing save loads on the new grid"), Loaded)) return false;
    auto& Plot = Loaded->WorldState.PlayerHouse;
    TestNull(TEXT("Original construction tiles are retired"), Plot.Find(FloorID));
    TestNull(TEXT("Original construction walls are retired"), Plot.Find(WallID));
    TestNull(TEXT("Recent custom construction tiles are retired"), Plot.Find(RecentFloorID));
    TestNull(TEXT("A second custom bed is retired"), Plot.Find(RecentBedID));
    const auto* Bed = Plot.Find(BedID);
    if (TestNotNull(TEXT("The fixed bed retains the previous ID"), Bed))
        TestTrue(TEXT("The fixed bed uses the NPC appearance"), Bed->Variant.IsNone());
    const auto* Farm = Plot.Find(FarmID);
    if (TestNotNull(TEXT("The original farm still loads"), Farm))
    {
        TestEqual(TEXT("Legacy farm keeps its original large footprint"), Farm->Span(), 2);
        TestEqual(TEXT("Legacy farm keeps its location in the large plot"), Farm->Cell, FIntPoint(24, -8));
    }
    TestEqual(TEXT("Farm assignment keeps the original piece ID"), Plot.FarmWorkers.FindRef(FarmID), FName(TEXT("NPC_R01_002")));
    TestTrue(TEXT("The migration is idempotent"), Plot.UpgradeLegacyCells() && Plot.Find(FarmID) && Plot.Find(FarmID)->Cell == FIntPoint(24, -8));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICHouseUpperFloorCheck, "IC.House.UpperFloorAndFinishes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICHouseUpperFloorCheck::RunTest(const FString&)
{
    auto* Save = NewObject<UICSaveGame>();
    auto& House = Save->WorldState.PlayerHouse;
    House.PlotTier = 3;
    const auto Piece = [](EICHousePiece Kind, FIntPoint Cell, uint8 Storey = 0, uint8 Rotation = 0)
    {
        FICHousePiece Part;
        Part.ID = FGuid::NewGuid();
        Part.Kind = Kind;
        Part.Cell = Cell;
        Part.Storey = Storey;
        Part.Rotation = Rotation;
        Part.SetPlacementSize();
        return Part;
    };
    const auto Add = [this,&House](const FICHousePiece& Part)
    {
        if (!TestTrue(TEXT("Piece snaps into a valid grid location"),House.CanPlace(Part))) return;
        House.Pieces.Add(Part);
    };
    const auto Upper = Piece(EICHousePiece::Floor,{24,-8},1);
    TestFalse(TEXT("Second storey requires a solid edge below"),House.CanPlace(Upper));
    for (int32 Column = 20; Column <= 24; ++Column)
        Add(Piece(EICHousePiece::Floor,{Column,-8}));
    const auto Stairs = Piece(EICHousePiece::Stairs,{21,-8});
    Add(Stairs);
    const auto Support = Piece(EICHousePiece::Wall,{24,-8},0,1);
    Add(Support);
    Add(Upper);
    auto Window = Piece(EICHousePiece::Window,{24,-8},1,0);
    Window.Variant = TEXT("House01Country_Window");
    Window.WallFinish = TEXT("House01Country_Wall");
    Add(Window);
    Add(Piece(EICHousePiece::Curtain,{24,-8},1,0));
    Add(Piece(EICHousePiece::Railing,{24,-8},1,1));
    TestFalse(TEXT("Railings and walls cannot share an edge"),
        House.CanPlace(Piece(EICHousePiece::Railing,{24,-8},1,0)));
    TestFalse(TEXT("Railings cannot support a second storey"),
        House.CanPlace(Piece(EICHousePiece::Floor,{23,-8},1)));
    auto AfterRemoval = House;
    AfterRemoval.Remove(Support.ID);
    TestTrue(TEXT("Removing the only support clears the dependent parts"), AfterRemoval.IsValid() && !AfterRemoval.Find(Upper.ID));
    TestTrue(TEXT("The assembled house is valid"), House.IsValid());
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("The assembled house can be saved"), UICSaveGame::EncodeForFile(Save,Bytes))) return false;
    const auto* Loaded = UICSaveGame::DecodeFile(Bytes);
    if (!TestNotNull(TEXT("The assembled house loads"),Loaded)) return false;
    const auto& Converted = Loaded->WorldState.PlayerHouse;
    TestNull(TEXT("The former upstairs window and finish are removed"), Converted.Find(Window.ID));
    TestNull(TEXT("The former stairs are removed"), Converted.Find(Stairs.ID));
    TestTrue(TEXT("The replacement is a valid single-storey layout"), Converted.IsValid() &&
        !Converted.Pieces.ContainsByPredicate([](const auto& Part) { return Part.Storey != 0; }));
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICHouseBuildWorkflowV7Check, "IC.House.BuildWorkflowV7",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICHouseBuildWorkflowV7Check::RunTest(const FString&)
{
    const FVector Purple(6600,-1400,90), GreenOnly(5800,1400,90), BlackOnly(1000,-1400,90);
    const auto Initial=FICHouseBuildState::GetBuildBoundsForTier(1);
    const auto Second=FICHouseBuildState::GetBuildBoundsForTier(2);
    TestEqual(TEXT("Initial plot is exactly one quarter of tier two"),Initial.Area()*4,Second.Area());
    TestEqual(TEXT("Initial plot occupies the northern half of tier two"),Initial.Width()*2,Second.Width());
    TestEqual(TEXT("Initial plot occupies the western half of tier two"),Initial.Height()*2,Second.Height());
    for (int32 Tier=1; Tier<=3; ++Tier)
    {
        const auto Bounds=FICHouseBuildState::GetBuildBoundsForTier(Tier);
        TestTrue(TEXT("Red house position is accessible from the beginning"), FICHouseBuildState::ContainsBuildPositionForTier(Tier,Purple));
        TestEqual(TEXT("Green-only area unlocks at tier two"), FICHouseBuildState::ContainsBuildPositionForTier(Tier,GreenOnly), Tier>=2);
        TestEqual(TEXT("Former blue location unlocks only with the full plot"), FICHouseBuildState::ContainsBuildPositionForTier(Tier,BlackOnly), Tier==3);
        for (double X : {double(Bounds.Min.X)*200, double(Bounds.Max.X)*200})
            for (double Y : {double(Bounds.Min.Y)*200, double(Bounds.Max.Y)*200})
                TestTrue(TEXT("Every unlocked corner is included"), FICHouseBuildState::ContainsBuildPositionForTier(Tier,{X,Y,90}));
        for (const FVector Outside : {FVector(Bounds.Min.X*200-.1,Bounds.Min.Y*200,90),
            FVector(Bounds.Max.X*200+.1,Bounds.Min.Y*200,90),FVector(Bounds.Min.X*200,Bounds.Min.Y*200-.1,90),
            FVector(Bounds.Min.X*200,Bounds.Max.Y*200+.1,90)})
            TestFalse(TEXT("HUD/shortcut has no extra margin beyond the purchased border"), FICHouseBuildState::ContainsBuildPositionForTier(Tier,Outside));
    }
    FICHouseBuildState House;
    TestTrue(TEXT("Empty house migration succeeds"),House.UpgradeLegacyCells());
    TestTrue(TEXT("Empty migration cannot insert orphan farms"),House.Pieces.IsEmpty());
    if (!TestTrue(TEXT("Complete starter cottage is valid"), House.SetStarterLayout())) return false;
    TestEqual(TEXT("Six starter fields"), House.PlacedFarmCount(), 6);
    TestTrue(TEXT("Starter lies entirely inside unlocked plot"), !House.Pieces.ContainsByPredicate([&House](const auto& P)
        { return !House.GetBuildBounds().Contains(P.Cell) || !House.GetBuildBounds().Contains(P.Footprint().Max-FIntPoint(1,1)); }));
    TestFalse(TEXT("The starter has no stairs or second storey"), House.Pieces.ContainsByPredicate([](const auto& Piece)
        { return Piece.Storey != 0 || Piece.Kind == EICHousePiece::Stairs; }));
    TestFalse(TEXT("The walls sit directly on the ground-floor tiles"), House.Pieces.ContainsByPredicate([](const auto& Piece)
        { return Piece.Kind == EICHousePiece::Foundation; }));
    const auto Cottage = FICHouseBuildState::CottageBounds();
    const auto Interior = House.Pieces.FilterByPredicate([&Cottage](const auto& Piece)
        { return Cottage.Contains(Piece.Cell) && Piece.IsFurniture(); });
    TestEqual(TEXT("The cottage has a bed, chest and growth desk"), Interior.Num(), 3);
    TestTrue(TEXT("The bed uses the NPC appearance"), Interior.ContainsByPredicate([](const auto& Piece)
        { return Piece.Kind == EICHousePiece::Bed && Piece.Variant.IsNone(); }));
    TestTrue(TEXT("The cottage has one storage chest"), Interior.ContainsByPredicate([](const auto& Piece)
        { return Piece.Kind == EICHousePiece::StorageChest; }));
    const FName GrowthDesk(TEXT("ATLAS_GROWTH_DESK"));
    const auto IsGrowthDesk = [GrowthDesk](const FICHousePiece& Piece) { return Piece.Variant == GrowthDesk; };
    const auto* Desk = Interior.FindByPredicate(IsGrowthDesk);
    if (TestNotNull(TEXT("The growth desk is inside the house"), Desk))
    {
        TestFalse(TEXT("The growth desk is placed on the floor tiles"), Desk->bFreePlacement);
        auto PreviousGarden = House;
        PreviousGarden.LayoutVersion = 8;
        auto* PreviousDesk = PreviousGarden.Pieces.FindByPredicate(IsGrowthDesk);
        PreviousDesk->Cell = {30,-4};
        PreviousDesk->bFreePlacement = true;
        const FGuid DeskID = PreviousDesk->ID;
        auto& Foundation = PreviousGarden.Pieces.AddDefaulted_GetRef();
        Foundation.ID = FGuid::NewGuid();
        Foundation.Cell = Cottage.Min;
        Foundation.Kind = EICHousePiece::Foundation;
        Foundation.Variant = TEXT("STARTER_Foundation");
        Foundation.SetPlacementSize();
        const FGuid FoundationID = Foundation.ID;
        TestTrue(TEXT("The previous garden upgrades in place"), PreviousGarden.UpgradeLegacyCells());
        TestNull(TEXT("Existing foundations are removed from old saves"), PreviousGarden.Find(FoundationID));
        if (const auto* Relocated = PreviousGarden.Find(DeskID))
            TestEqual(TEXT("The existing growth desk moves indoors with the same ID"), Relocated->Cell, Desk->Cell);
        else AddError(TEXT("The saved growth desk was lost in the upgrade"));
        const auto* Farm = House.Pieces.FindByPredicate([](const auto& Piece) { return Piece.Kind == EICHousePiece::FarmPlot; });
        TestNotNull(TEXT("Previous garden placements keep their identities"), PreviousGarden.Find(Farm->ID));
    }
    TestEqual(TEXT("A starter workstation is available to install"),
        House.ConstructionStock.FindRef(TEXT("ATLAS_STATION_BUILD_01")), 1);
    TestEqual(TEXT("A new game can immediately add another field"),
        House.ConstructionStock.FindRef(TEXT("ATLAS_FARM_PLOT")), 1);
    TestTrue(TEXT("Farms and crafting benches can be built"),
        FICHouseBuildState::IsGardenStock(TEXT("ATLAS_FARM_PLOT")) && FICHouseBuildState::IsGardenStock(TEXT("ATLAS_STATION_BUILD_01")));
    TestTrue(TEXT("Essence crafting remains available in the garden"),
        FICHouseBuildState::IsGardenStock(TEXT("ATLAS_PET_COMBINER")));
    TestFalse(TEXT("Old structural construction is retired"), FICHouseBuildState::IsGardenStock(TEXT("BASE_Floor_01")));
    FICRecipeRow Construction;
    Construction.ResultKind = EICProductionResultKind::HousingPart;
    Construction.HousingVariant = TEXT("BASE_Floor_01");
    TestTrue(TEXT("Old structure recipes are retired"), FICHouseBuildState::IsRetiredConstructionRecipe(Construction));
    Construction.HousingVariant = TEXT("ATLAS_FARM_PLOT");
    TestFalse(TEXT("The field recipe stays available"), FICHouseBuildState::IsRetiredConstructionRecipe(Construction));

    auto Legacy = House;
    Legacy.LayoutVersion = 7;
    auto* LegacyFarm = Legacy.Pieces.FindByPredicate([](const auto& P) { return P.Kind == EICHousePiece::FarmPlot; });
    const FGuid FarmID = LegacyFarm->ID;
    const FIntPoint FarmCell = LegacyFarm->Cell;
    Legacy.FarmWorkers.Add(FarmID,TEXT("NPC_R01_001"));
    FICHousePiece RemovedStair;
    RemovedStair.ID = FGuid::NewGuid();
    RemovedStair.Kind = EICHousePiece::Stairs;
    RemovedStair.Cell = FIntPoint(31,-6);
    RemovedStair.SetPlacementSize();
    Legacy.Pieces.Add(RemovedStair);
    TestTrue(TEXT("Existing housing converts to the garden"), Legacy.UpgradeLegacyCells());
    TestNull(TEXT("Old stairs are removed"), Legacy.Find(RemovedStair.ID));
    if (TestNotNull(TEXT("Migration keeps the original planted plot ID"), Legacy.Find(FarmID)))
        TestEqual(TEXT("Migration keeps the farm location"), Legacy.Find(FarmID)->Cell, FarmCell);
    TestEqual(TEXT("Migration keeps farm worker assignment"), Legacy.FarmWorkers.FindRef(FarmID), FName(TEXT("NPC_R01_001")));
    TestEqual(TEXT("Upgrade reaches current layout"), Legacy.LayoutVersion, FICHouseBuildState::CurrentLayoutVersion);
    const int32 Count = Legacy.Pieces.Num();
    TestTrue(TEXT("Upgrade is repeat safe"), Legacy.UpgradeLegacyCells() && Legacy.Pieces.Num()==Count);

    FICHouseBuildState Free;
    Free.LayoutVersion = FICHouseBuildState::CurrentLayoutVersion;
    FICHousePiece Table;
    Table.ID = FGuid::NewGuid(); Table.Kind = EICHousePiece::Desk; Table.Cell = {30,-11};
    Table.SetPlacementSize(); Table.bFreePlacement = true; Table.PlacementOffset = FVector(13,-24,-25);
    TestTrue(TEXT("Furniture can stand on terrain without grid floor"), Free.CanPlace(Table));
    Free.Pieces.Add(Table);
    FICHousePiece Ornament = Table;
    Ornament.ID = FGuid::NewGuid(); Ornament.Kind = EICHousePiece::Decor;
    Ornament.SupportPieceID = Table.ID; Ornament.PlacementOffset.Z = 80;
    TestTrue(TEXT("Small object can rest on furniture"), Free.CanPlace(Ornament));
    Free.Pieces.Add(Ornament);
    TestTrue(TEXT("Exact offsets form a valid saved layout"), Free.IsValid());
    auto Cycle = Free; Cycle.Pieces[0].SupportPieceID = Ornament.ID;
    TestFalse(TEXT("Support cycles are rejected"), Cycle.IsValid());
    Free.Remove(Table.ID);
    TestTrue(TEXT("Removing a support also returns supported objects"), Free.Pieces.IsEmpty());
    auto* Save = NewObject<UICSaveGame>();
    Save->WorldState.PlayerHouse = House;
    TArray<uint8> Bytes;
    TestTrue(TEXT("Starter state serializes"), UICSaveGame::EncodeForFile(Save, Bytes));
    const auto* Loaded = UICSaveGame::DecodeFile(Bytes);
    TestTrue(TEXT("Starter and six farms survive save/load"), Loaded && Loaded->WorldState.PlayerHouse.IsValid() &&
        Loaded->WorldState.PlayerHouse.PlacedFarmCount() == 6);
    return !HasAnyErrors();
}

#endif
