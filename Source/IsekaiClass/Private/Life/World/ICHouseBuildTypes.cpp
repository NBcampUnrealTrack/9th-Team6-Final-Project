#include "Life/World/ICHouseBuildTypes.h"
#include "Life/World/ICHouseStyleRow.h"

namespace
{
FName StockKey(const FICHousePiece& Piece)
{
    return Piece.Variant.IsNone()?FName(*StaticEnum<EICHousePiece>()->GetNameStringByValue(int64(Piece.Kind))):Piece.Variant;
}
TMap<FName,int32> PlacedCounts(const FICHouseBuildState& State)
{
    TMap<FName,int32> Counts;
    for(const auto& Piece:State.Pieces){++Counts.FindOrAdd(StockKey(Piece));if(!Piece.WallFinish.IsNone())++Counts.FindOrAdd(Piece.WallFinish);}
    return Counts;
}
}
int32 FICHouseBuildState::OwnedCount(FName Variant) const
{
    return ConstructionStock.FindRef(Variant)+PlacedCounts(*this).FindRef(Variant);
}
bool FICHouseBuildState::IsFarmVariant(FName Variant)
{
    if(Variant==TEXT("FarmPlot") || Variant==TEXT("ATLAS_FARM_PLOT"))return true;
    const auto* Table=FICHouseStyleRow::GetTable();
    const auto* Style=Table?Table->FindRow<FICHouseStyleRow>(Variant,TEXT("Farm variant"),false):nullptr;
    return Style && Style->Kind==EICHousePiece::FarmPlot;
}
int32 FICHouseBuildState::PlacedFarmCount() const
{
    return Pieces.FilterByPredicate([](const auto& Piece){return Piece.Kind==EICHousePiece::FarmPlot;}).Num();
}
int32 FICHouseBuildState::OwnedFarmCount() const
{
    int32 Count=PlacedFarmCount();
    for(const auto& Stock:ConstructionStock)if(IsFarmVariant(Stock.Key))Count+=Stock.Value;
    return Count;
}
bool FICHouseBuildState::CanAddStock(FName Variant,int32 Count,int32 PendingCount) const
{
    if(Variant.IsNone()||Count<=0||PendingCount<0)return false;
    if(IsFarmVariant(Variant))return int64(OwnedFarmCount())+PendingCount+Count<=MaxFarmPlots;
    const auto* Table=FICHouseStyleRow::GetTable();
    const auto* Style=Table?Table->FindRow<FICHouseStyleRow>(Variant,TEXT("Construction capacity"),false):nullptr;
    const int32 Limit=Style?FMath::Clamp(Style->MaximumOwnedCount,1,999):999;
    return int64(OwnedCount(Variant))+PendingCount+Count<=Limit;
}
bool FICHouseBuildState::ApplyStockDelta(const FICHouseBuildState& Previous)
{
    const auto Old=PlacedCounts(Previous),Current=PlacedCounts(*this);
    TMap<FName,int32> Adjusted=Previous.ConstructionStock;
    TSet<FName> Keys;for(const auto& P:Old)Keys.Add(P.Key);for(const auto& P:Current)Keys.Add(P.Key);
    for(FName Key:Keys)
    {
        const int64 Count=int64(Adjusted.FindRef(Key))+Old.FindRef(Key)-Current.FindRef(Key);
        if(Count<0||Count>999)return false;
        Adjusted.Add(Key,int32(Count));
    }
    ConstructionStock=MoveTemp(Adjusted);FirstPlacedVariants=Previous.FirstPlacedVariants;return true;
}

const UDataTable* FICHouseStyleRow::GetTable()
{
    const auto* Table = LoadObject<UDataTable>(nullptr,
        TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_HouseStyle.DT_IC_HouseStyle"),nullptr,LOAD_NoWarn);
    return Table && Table->GetRowStruct() == StaticStruct() ? Table : nullptr;
}

const FICHouseStyleRow* FICHouseStyleRow::Find(const FICHousePiece& Piece)
{
    if (Piece.Variant.IsNone()) return nullptr;
    const auto* Table = GetTable();
    const auto* Entry = Table ? Table->FindRow<FICHouseStyleRow>(Piece.Variant,TEXT("House style"),false) : nullptr;
    return Entry && Entry->Kind == Piece.Kind ? Entry : nullptr;
}

namespace
{
bool Fits(const FIntRect& Bounds, const FICHousePiece& Piece)
{
    if (Piece.bFreePlacement)
    {
        if (!Piece.AllowsFreePlacement() || Piece.Storey > 1 || Piece.PlacementOffset.ContainsNaN() ||
            Piece.PlacementOffset.GetAbs().GetMax() > 2000.) return false;
        const auto Size = Piece.FootprintSize();
        const FVector2D Center((Piece.Cell.X + Size.X*.5)*FICHouseBuildState::CellSize + Piece.PlacementOffset.X,
            (Piece.Cell.Y + Size.Y*.5)*FICHouseBuildState::CellSize + Piece.PlacementOffset.Y);
        return Center.X >= Bounds.Min.X*FICHouseBuildState::CellSize && Center.X < Bounds.Max.X*FICHouseBuildState::CellSize &&
            Center.Y >= Bounds.Min.Y*FICHouseBuildState::CellSize && Center.Y < Bounds.Max.Y*FICHouseBuildState::CellSize;
    }
    const bool bLongFurniture = (Piece.Kind == EICHousePiece::Bed || Piece.Kind == EICHousePiece::Sofa) &&
        Piece.FootprintCells == 1 && Piece.LengthCells == 2;
    const bool bStairs = Piece.Kind == EICHousePiece::Stairs && Piece.FootprintCells == 1 &&
        Piece.LengthCells == 3 && Piece.Storey == 0;
    const bool bWideRoof = Piece.Kind == EICHousePiece::Roof && Piece.FootprintCells == 6 && Piece.LengthCells == 4;
    return (Piece.FootprintCells <= 2 || bWideRoof) && Piece.Storey < 2 &&
        (Piece.Storey == 0 || !Piece.OccupiesGround() || Piece.Kind == EICHousePiece::Floor) &&
        (Piece.Kind != EICHousePiece::GardenTree || Piece.FootprintCells == 2) &&
        (Piece.LengthCells == 0 || Piece.LengthCells == Piece.FootprintCells || bLongFurniture || bStairs || bWideRoof) &&
        Bounds.Contains(Piece.Cell) &&
        Bounds.Contains(Piece.Footprint().Max - FIntPoint(1, 1));
}

bool Overlaps(const FIntRect& A, const FIntRect& B)
{
    return A.Min.X < B.Max.X && B.Min.X < A.Max.X && A.Min.Y < B.Max.Y && B.Min.Y < A.Max.Y;
}

uint8 GroundMask(const FICHousePiece& Piece)
{
    if (Piece.Kind == EICHousePiece::Floor) return 1;
    if (Piece.Kind == EICHousePiece::Foundation) return 2;
    return 3;
}

template <typename Predicate>
bool AllCells(const FICHousePiece& Piece, Predicate&& Check)
{
    const FIntRect Area = Piece.Footprint();
    for (int32 X = Area.Min.X; X < Area.Max.X; ++X)
        for (int32 Y = Area.Min.Y; Y < Area.Max.Y; ++Y)
            if (!Check(FIntPoint(X, Y))) return false;
    return true;
}

bool NeedsFloorAt(const FICHousePiece& Piece, FIntPoint Cell)
{
    const auto Area = Piece.Footprint();
    if (Piece.IsWall() && Piece.Span() > 1)
    {
        switch (Piece.Rotation)
        {
        case 0: return Cell.X == Area.Max.X-1;
        case 1: return Cell.Y == Area.Max.Y-1;
        case 2: return Cell.X == Area.Min.X;
        default: return Cell.Y == Area.Min.Y;
        }
    }
    if (Piece.Kind != EICHousePiece::Roof || Piece.Span() <= 2) return true;
    return Cell.X == Area.Min.X || Cell.X == Area.Max.X-1 || Cell.Y == Area.Min.Y || Cell.Y == Area.Max.Y-1;
}

const FIntPoint LegacyStarterCorner(20, -9);
const FIntPoint Version3StarterCorner(2, -9);
const FIntPoint Version4StarterCorner(26, -9);
const FIntPoint StarterCorner(30, -9);
const FIntPoint StarterFarms[] = {{32,-4}, {33,-4}, {34,-4}, {32,-3}, {33,-3}, {34,-3}};

bool FurnishStarterHouse(FICHouseBuildState& State)
{
    // Keep the second row and the stair landing clear. Stable IDs retain storage, crops and jobs.
    const auto Install = [&State](EICHousePiece Kind, FName Variant, FIntPoint Cell, uint8 Storey, uint8 Rotation=0)
    {
        const int32 Existing = State.Pieces.IndexOfByPredicate([=](const FICHousePiece& P)
        { return P.Kind==Kind && (Kind==EICHousePiece::Bed || Kind==EICHousePiece::StorageChest || P.Variant==Variant); });
        FICHousePiece Part = Existing==INDEX_NONE ? FICHousePiece() : State.Pieces[Existing];
        if (Existing==INDEX_NONE) { Part.ID=FGuid::NewGuid(); Part.Kind=Kind; Part.Variant=Variant; }
        Part.Cell=Cell; Part.Storey=Storey; Part.Rotation=Rotation;
        Part.bFreePlacement=false; Part.PlacementOffset=FVector::ZeroVector; Part.SupportPieceID.Invalidate();
        Part.SetPlacementSize();
        if (!State.CanPlace(Part,Existing==INDEX_NONE?FGuid():Part.ID))
        {
            UE_LOG(LogTemp,Log,TEXT("[Starter.InstallRejected] %s Cell=%s Storey=%d Size=%s"),*Variant.ToString(),*Cell.ToString(),Storey,*Part.FootprintSize().ToString());
            return false;
        }
        if (Existing!=INDEX_NONE) State.Pieces[Existing]=Part;
        else
        {
            State.Pieces.Add(Part);
            if (int32* Stock=State.ConstructionStock.Find(StockKey(Part)); Stock && *Stock>0) --*Stock;
        }
        return true;
    };
    const TCHAR* Stations[] = {TEXT("CRAFT"),TEXT("SEW"),TEXT("WOOD"),TEXT("ENHANCE"),TEXT("COOK"),
        TEXT("BUILD"),TEXT("SMOKE"),TEXT("FERMENT"),TEXT("DRY")};
    for (int32 I=0; I<UE_ARRAY_COUNT(Stations); ++I)
    {
        const FIntPoint Cell=StarterCorner+FIntPoint(I<5?I+1:I-4,I<5?0:2);
        if (!Install(EICHousePiece::Workbench1,FName(*FString::Printf(TEXT("ATLAS_STATION_%s_01"),Stations[I])),Cell,0,I<5?1:3)) return false;
    }
    if (!Install(EICHousePiece::Desk,TEXT("ATLAS_GROWTH_DESK"),StarterCorner+FIntPoint(0,2),0,3) ||
        !Install(EICHousePiece::Bed,TEXT("BASE_Bed_01"),StarterCorner,1) ||
        !Install(EICHousePiece::StorageChest,NAME_None,StarterCorner+FIntPoint(5,0),1)) return false;
    for (const FIntPoint Cell:StarterFarms)
    {
        if (State.Pieces.ContainsByPredicate([Cell](const FICHousePiece& P)
            { return P.Kind==EICHousePiece::FarmPlot && P.Cell==Cell; })) continue;
        FICHousePiece Farm; Farm.ID=FGuid::NewGuid(); Farm.Kind=EICHousePiece::FarmPlot;
        Farm.Variant=TEXT("ATLAS_FARM_PLOT"); Farm.Cell=Cell; Farm.SetPlacementSize();
        if (State.OwnedFarmCount()>=FICHouseBuildState::MaxFarmPlots || !State.CanPlace(Farm)) return false;
        State.Pieces.Add(Farm);
    }
    return State.IsValid();
}

void AddRoofSections(TArray<FICHousePiece>& Pieces, FIntPoint Corner, FGuid FirstID = {})
{
    for (int32 Y = 0; Y < 2; ++Y)
        for (int32 X = 0; X < 3; ++X)
        {
            FICHousePiece& Part = Pieces.AddDefaulted_GetRef();
            Part.ID = X == 0 && Y == 0 && FirstID.IsValid() ? FirstID : FGuid::NewGuid();
            Part.Kind = EICHousePiece::Roof;
            Part.Variant = FName(*FString::Printf(TEXT("STARTER_Roof_%d%d"), Y+1, X+1));
            Part.Cell = Corner + FIntPoint(X*2, Y*2);
            Part.Storey = 1;
            Part.FootprintCells = 2;
        }
}
}

void FICHousePiece::SetPlacementSize()
{
    FootprintCells = Kind == EICHousePiece::PetFence || Kind == EICHousePiece::GardenTree ? 2 : 1;
    LengthCells = Kind == EICHousePiece::Stairs ? 3 :
        (Kind == EICHousePiece::Bed || Kind == EICHousePiece::Sofa ? 2 : 0);
    if (const auto* Style = FICHouseStyleRow::Find(*this); Style && Style->WidthCells > 0)
    {
        FootprintCells = Style->WidthCells;
        LengthCells = Style->LengthCells;
    }
}

FIntPoint FICHousePiece::FootprintSize() const
{
    const int32 Width = Span();
    const int32 Length = LengthCells > 0 ? LengthCells : Width;
    return Rotation % 2 == 0 ? FIntPoint(Length, Width) : FIntPoint(Width, Length);
}

FIntVector FICHousePiece::WallSegment(int32 AlongEdge) const
{
    const int32 Outside = Rotation < 2 ? Span() : 0;
    return Rotation % 2 == 0 ? FIntVector(Cell.X + Outside, Cell.Y + AlongEdge, Storey*2) :
        FIntVector(Cell.X + AlongEdge, Cell.Y + Outside, Storey*2+1);
}

bool FICHouseBuildState::InBounds(FIntPoint Cell)
{
    return Cell.X >= 0 && Cell.X < GridWidth && Cell.Y >= FirstRow && Cell.Y < LastRow;
}

FIntRect FICHouseBuildState::GetBuildBounds() const
{
    return GetBuildBoundsForTier(PlotTier);
}

FIntRect FICHouseBuildState::GetBuildBoundsForTier(int32 Tier)
{
    // User's marked overhead map: +X is screen-up, +Y is screen-right.
    // Purple = upper left, green = upper band, black = the entire existing plot.
    // Round the marked borders to the 2 m construction grid, keeping the outer plot fixed.
    return FIntRect(Tier >= 3 ? 0 : Tier == 2 ? 16 : 26, FirstRow,
        GridWidth, Tier >= 2 ? LastRow : 0);
}

bool FICHouseBuildState::ContainsBuildPositionForTier(int32 Tier, const FVector& PlotPosition)
{
    if (PlotPosition.ContainsNaN() || Tier < 1 || Tier > MaxPlotTier) return false;
    const auto Bounds = GetBuildBoundsForTier(Tier);
    return PlotPosition.X >= Bounds.Min.X*CellSize && PlotPosition.X <= Bounds.Max.X*CellSize &&
        PlotPosition.Y >= Bounds.Min.Y*CellSize && PlotPosition.Y <= Bounds.Max.Y*CellSize &&
        PlotPosition.Z > -200 && PlotPosition.Z < 1400;
}

bool FICHouseBuildState::SetStarterLayout()
{
    if (!Pieces.IsEmpty()) return false;
    FICHouseBuildState Starter = *this;
    bool bComplete = true;
    auto Add = [&Starter, &bComplete](EICHousePiece Kind, FName Variant, FIntPoint Cell, uint8 Storey, uint8 Rotation = 0)
    {
        FICHousePiece Piece;
        Piece.ID = FGuid::NewGuid();
        Piece.Kind = Kind;
        Piece.Variant = Variant;
        Piece.Cell = Cell;
        Piece.Storey = Storey;
        Piece.Rotation = Rotation;
        Piece.SetPlacementSize();
        const auto* Style = FICHouseStyleRow::Find(Piece);
        if ((Kind != EICHousePiece::FarmPlot && (!Style || Style->Mesh.IsNull())) || !Starter.CanPlace(Piece))
        {
            UE_LOG(LogTemp,Log,TEXT("[Starter.PartRejected] %s Cell=%s Storey=%d"),*Variant.ToString(),*Cell.ToString(),Storey);
            bComplete = false;
            return;
        }
        Starter.Pieces.Add(Piece);
    };
    const FIntPoint Corner = StarterCorner;
    const auto AddPerimeter = [&](uint8 Storey)
    {
        for (int32 X = 0; X < 6; X += 2)
        {
            const bool bDoor = Storey == 0 && X == 0;
            Add(bDoor ? EICHousePiece::Doorway : EICHousePiece::Window,
                bDoor ? TEXT("STARTER_CottageDoor") : TEXT("STARTER_CottageWindow"), Corner+FIntPoint(X,0), Storey, 3);
            Add(EICHousePiece::Wall, TEXT("STARTER_CottageWall"), Corner+FIntPoint(X,2), Storey, 1);
        }
        for (int32 Y = 0; Y < 4; Y += 2)
        {
            Add(EICHousePiece::Wall, TEXT("STARTER_CottageWall"), Corner+FIntPoint(0,Y), Storey, 2);
            Add(EICHousePiece::Wall, TEXT("STARTER_CottageWall"), Corner+FIntPoint(4,Y), Storey, 0);
        }
        for (int32 Y = 0; Y < 2; ++Y)
            for (int32 X = 0; X < 2; ++X)
                Add(EICHousePiece::CornerPost, TEXT("STARTER_CornerPost"), Corner+FIntPoint(X*5,Y*3),
                    Storey, X ? (Y ? 1 : 0) : (Y ? 2 : 3));
    };
    for (int32 X = 0; X < 6; X += 2)
        for (int32 Y = 0; Y < 4; Y += 2)
        {
            Add(EICHousePiece::Foundation, TEXT("STARTER_Foundation"), Corner+FIntPoint(X,Y), 0);
            Add(EICHousePiece::Floor, TEXT("STARTER_CottageFloor"), Corner+FIntPoint(X,Y), 0);
        }
    AddPerimeter(0);
    Add(EICHousePiece::Stairs, TEXT("STARTER_CottageStairs"), Corner+FIntPoint(1,3), 0);
    for (int32 X = 0; X < 6; ++X)
        for (int32 Y = 0; Y < 4; ++Y)
            if (Y != 3 || X < 1 || X > 3)
                Add(EICHousePiece::Floor, TEXT("STARTER_CottageFloorTile"), Corner+FIntPoint(X,Y), 1);
    AddPerimeter(1);
    AddRoofSections(Starter.Pieces, Corner);
    for (const FICHousePiece& Piece : Starter.Pieces)
        if (Piece.IsRoofSection())
        {
            const auto* Style = FICHouseStyleRow::Find(Piece);
            bComplete &= Style && !Style->Mesh.IsNull();
        }
    for (uint8 Storey = 0; Storey < 2; ++Storey)
        for (const FIntPoint Offset : {FIntPoint(1,0), FIntPoint(4,0), FIntPoint(1,2), FIntPoint(4,2)})
            Add(EICHousePiece::CeilingLamp, TEXT("STARTER_CeilingLantern"), Corner+Offset, Storey);
    bComplete &= FurnishStarterHouse(Starter);
    Starter.LayoutVersion = CurrentLayoutVersion;
    if (!bComplete || !Starter.IsValid()) return false;
    *this = MoveTemp(Starter);
    return true;
}

bool FICHouseBuildState::UpgradeLegacyCells()
{
    // An empty/new house has no legacy layout to move or supplement.
    // In particular, do not add farms here and prevent SetStarterLayout from running.
    if (Pieces.IsEmpty())
    {
        LayoutVersion = CurrentLayoutVersion;
        return true;
    }
    for (const auto& Piece : Pieces)
        if (Piece.FootprintCells == 0 && (Piece.Cell.X < 0 || Piece.Cell.X >= GridWidth / 2 ||
            Piece.Cell.Y < FirstRow / 2 || Piece.Cell.Y >= LastRow / 2))
            return false;
    for (auto& Piece : Pieces)
        if (Piece.FootprintCells == 0)
        {
            Piece.Cell *= 2;
            Piece.FootprintCells = 2;
        }
    if (LayoutVersion >= CurrentLayoutVersion) return true;
    // Split the old starter roof in place. Keep custom structures and their part IDs.
    const auto* Table = FICHouseStyleRow::GetTable();
    if (!Pieces.IsEmpty() && !Table) return true;
    const int32 OldRoof = LayoutVersion < 1 ? Pieces.IndexOfByPredicate([](const FICHousePiece& Piece)
    {
        return Piece.Variant == TEXT("STARTER_CottageRoof") && Piece.Cell == LegacyStarterCorner &&
            Piece.Storey == 1 && Piece.Rotation == 1 && Piece.Span() == 6 && Piece.LengthCells == 4;
    }) : INDEX_NONE;
    if (OldRoof != INDEX_NONE && Table->GetRowMap().Contains(TEXT("STARTER_Roof_11")))
    {
        const FGuid RoofID = Pieces[OldRoof].ID;
        Pieces.RemoveAt(OldRoof);
        AddRoofSections(Pieces, LegacyStarterCorner, RoofID);
        if (!IsValid())
        {
            Pieces.SetNum(Pieces.Num()-6);
            auto& Roof = Pieces.AddDefaulted_GetRef();
            Roof.ID = RoofID;
            Roof.Cell = LegacyStarterCorner;
            Roof.Kind = EICHousePiece::Roof;
            Roof.Variant = TEXT("STARTER_CottageRoof");
            Roof.Storey = 1;
            Roof.Rotation = 1;
            Roof.FootprintCells = 6;
            Roof.LengthCells = 4;
        }
    }
    if (OldRoof != INDEX_NONE)
    {
        auto MovedStair = *this;
        auto* Stair = MovedStair.Pieces.FindByPredicate([](const FICHousePiece& Piece)
        {
            return Piece.Variant == TEXT("STARTER_CottageStairs") && Piece.Storey == 0 &&
                Piece.Rotation == 0 && Piece.Cell == LegacyStarterCorner+FIntPoint(1,1);
        });
        if (Stair)
        {
            TArray<FICHousePiece*> Tiles;
            for (int32 X = 1; X <= 3; ++X)
                if (auto* Tile = MovedStair.Pieces.FindByPredicate([X](const FICHousePiece& Piece)
                {
                    return Piece.Variant == TEXT("STARTER_CottageFloorTile") && Piece.Storey == 1 &&
                        Piece.Cell == LegacyStarterCorner+FIntPoint(X,2);
                })) Tiles.Add(Tile);
            if (Tiles.Num() == 3)
            {
                ++Stair->Cell.Y;
                for (auto* Tile : Tiles) --Tile->Cell.Y;
                if (MovedStair.IsValid()) *this = MoveTemp(MovedStair);
            }
        }
        for (uint8 Storey = 0; Storey < 2; ++Storey)
            for (int32 Y = 0; Y < 2; ++Y)
                for (int32 X = 0; X < 2; ++X)
                {
                    FICHousePiece Post;
                    Post.ID = FGuid::NewGuid();
                    Post.Kind = EICHousePiece::CornerPost;
                    Post.Variant = TEXT("STARTER_CornerPost");
                    Post.Storey = Storey;
                    Post.Cell = LegacyStarterCorner + FIntPoint(X*5, Y*3);
                    Post.Rotation = X ? (Y ? 1 : 0) : (Y ? 2 : 3);
                    Post.FootprintCells = 1;
                    if (FICHouseStyleRow::Find(Post) && CanPlace(Post)) Pieces.Add(Post);
                }
    }
    TArray<FICHousePiece> CeilingLights;
    for (const FICHousePiece& Surface : Pieces)
    {
        if (LayoutVersion >= 1) break;
        if (Surface.Kind != EICHousePiece::Roof && !(Surface.Kind == EICHousePiece::Floor && Surface.Storey == 1))
            continue;
        if (Surface.Kind == EICHousePiece::Floor && Surface.Span() == 1 &&
            (Surface.Cell.X % 2 != 0 || Surface.Cell.Y % 2 != 0)) continue;
        FICHousePiece& Light = CeilingLights.AddDefaulted_GetRef();
        Light.ID = FGuid::NewGuid();
        Light.Kind = EICHousePiece::CeilingLamp;
        Light.Variant = TEXT("STARTER_CeilingLantern");
        Light.Storey = Surface.Kind == EICHousePiece::Floor ? 0 : Surface.Storey;
        Light.Cell = Surface.Cell + (Surface.FootprintSize() - FIntPoint(1,1))/2;
        Light.FootprintCells = 1;
    }
    for (const auto& Light : CeilingLights)
        if (FICHouseStyleRow::Find(Light) && CanPlace(Light)) Pieces.Add(Light);
    TArray<FICHousePiece> Foundations;
    for (const auto& Surface : Pieces)
        if (Surface.Storey == 0 && Surface.Kind == EICHousePiece::Floor &&
            (Surface.Variant == TEXT("STARTER_CottageFloor") || Surface.Variant == TEXT("STARTER_CottageFloorTile")))
        {
            auto Foundation = Surface;
            Foundation.ID = FGuid::NewGuid();
            Foundation.Kind = EICHousePiece::Foundation;
            Foundation.Variant = Surface.Span() == 2 ? TEXT("STARTER_Foundation") : TEXT("BASE_FoundationStone");
            Foundations.Add(Foundation);
        }
    for (const auto& Foundation : Foundations)
        if (FICHouseStyleRow::Find(Foundation) && CanPlace(Foundation)) Pieces.Add(Foundation);
    if (LayoutVersion < 6)
    {
        // Move authored starter parts, their contents and default farms, preserving stable IDs.
        auto Relocated = *this;
        for (const FIntPoint SourceCorner : {Version4StarterCorner, Version3StarterCorner, LegacyStarterCorner})
        {
            const FIntRect OldHouse(SourceCorner, SourceCorner + FIntPoint(6,4));
            const bool bOriginalCottage = Pieces.ContainsByPredicate([SourceCorner](const FICHousePiece& P)
            { return P.Variant == TEXT("STARTER_CottageFloor") && P.Cell == SourceCorner; });
            if (!bOriginalCottage) continue;
            for (auto& P : Relocated.Pieces)
                if (OldHouse.Contains(P.Cell) && OldHouse.Contains(P.Footprint().Max-FIntPoint(1,1)))
                    P.Cell += StarterCorner-SourceCorner;
            break;
        }
        if (LayoutVersion == 3)
            for (auto& P : Relocated.Pieces)
                if (P.Kind == EICHousePiece::FarmPlot && P.Variant == TEXT("ATLAS_FARM_PLOT") && !P.bFreePlacement)
                    for (int32 Index=0; Index<3; ++Index)
                        if (P.Cell == FIntPoint(3+Index*2,-3)) { P.Cell=StarterFarms[Index]; break; }
        if (LayoutVersion == 4 || LayoutVersion == 5)
            for (auto& P : Relocated.Pieces)
                if (P.Kind == EICHousePiece::FarmPlot && P.Variant == TEXT("ATLAS_FARM_PLOT") && !P.bFreePlacement)
                    for (int32 Index=0; Index<3; ++Index)
                    {
                        const FIntPoint Previous = LayoutVersion==4 ? FIntPoint(26+Index*3,-3) : FIntPoint(28+Index,-4);
                        if (P.Cell==Previous) { P.Cell=StarterFarms[Index]; break; }
                    }
        if (!Relocated.IsValid())
        {
            UE_LOG(LogTemp, Warning, TEXT("House marked-placement migration blocked by an existing structure; original layout retained."));
            return true; // Do not mark an unapplied relocation as migrated.
        }
        *this = MoveTemp(Relocated);
        for (const FIntPoint Position : StarterFarms)
        {
            if (PlacedFarmCount() >= 3 || OwnedFarmCount() >= MaxFarmPlots) break;
            FICHousePiece Farm; Farm.ID=FGuid::NewGuid(); Farm.Kind=EICHousePiece::FarmPlot;
            Farm.Variant=TEXT("ATLAS_FARM_PLOT"); Farm.Cell=Position; Farm.SetPlacementSize();
            if (CanPlace(Farm)) Pieces.Add(Farm);
        }
    }
    if (LayoutVersion<7 && Pieces.ContainsByPredicate([](const FICHousePiece& P)
        { return P.Variant==TEXT("STARTER_CottageFloor") && P.Cell==StarterCorner; }))
    {
        auto Furnished=*this;
        auto* Stair=Furnished.Pieces.FindByPredicate([](const FICHousePiece& P)
            { return P.Variant==TEXT("STARTER_CottageStairs") && P.Cell==StarterCorner+FIntPoint(1,2); });
        if (Stair)
        {
            Stair->Cell.Y+=1;
            for (auto& Part:Furnished.Pieces)
            {
                if (Part.Storey==1 && Part.Variant==TEXT("STARTER_CottageFloorTile") &&
                    Part.Cell.Y==StarterCorner.Y+3 && Part.Cell.X>=StarterCorner.X+1 && Part.Cell.X<=StarterCorner.X+3) --Part.Cell.Y;
                if (Part.Variant==TEXT("STARTER_CeilingLantern") && Part.Cell.Y==StarterCorner.Y+3) --Part.Cell.Y;
            }
        }
        if (!FurnishStarterHouse(Furnished))
        {
            UE_LOG(LogTemp,Warning,TEXT("Starter furnishings overlap an existing edited part; saved layout kept for review."));
            return true;
        }
        *this=MoveTemp(Furnished);
    }
    LayoutVersion = CurrentLayoutVersion;
    return true;
}

const FICHousePiece* FICHouseBuildState::Find(FGuid ID) const
{
    return Pieces.FindByPredicate([ID](const FICHousePiece& Piece) { return Piece.ID == ID; });
}

bool FICHouseBuildState::HasFloor(FIntPoint Cell, uint8 Storey) const
{
    return Pieces.ContainsByPredicate([Cell,Storey](const FICHousePiece& Piece)
    {
        return Piece.Storey == Storey && Piece.IsFloorSurface() && Piece.Footprint().Contains(Cell);
    });
}

bool FICHouseBuildState::HasUpperFloorSupport(FIntPoint Cell, uint8 UpperStorey) const
{
    if (UpperStorey == 0) return true;
    const auto HasWallAt = [this,UpperStorey](const FIntVector& Edge)
    {
        return Pieces.ContainsByPredicate([&Edge,UpperStorey](const FICHousePiece& Wall)
        {
            if (Wall.Storey != UpperStorey-1 || !Wall.IsWall()) return false;
            for (int32 Index = 0; Index < Wall.Span(); ++Index)
                if (Wall.WallSegment(Index) == Edge) return true;
            return false;
        });
    };
    for (int32 Axis = 0; Axis < 2; ++Axis)
    {
        const auto Edge = [Cell, Axis,UpperStorey](int32 Offset)
        {
            return FIntVector(Cell.X + (Axis == 0 ? Offset : 0), Cell.Y + (Axis == 1 ? Offset : 0), (UpperStorey-1)*2+Axis);
        };
        if (HasWallAt(Edge(0)) || HasWallAt(Edge(1)) || (HasWallAt(Edge(-1)) && HasWallAt(Edge(2))) ||
            (HasWallAt(Edge(-2)) && HasWallAt(Edge(2))) || (HasWallAt(Edge(-1)) && HasWallAt(Edge(3))))
            return true;
    }
    return false;
}

bool FICHouseBuildState::HasSupport(const FICHousePiece& Piece) const
{
    if (Piece.bFreePlacement)
    {
        const FICHousePiece* Current = &Piece;
        TSet<FGuid> Visited;
        while (Current->bFreePlacement && Current->SupportPieceID.IsValid())
        {
            if (Visited.Contains(Current->ID) || Current->SupportPieceID == Piece.ID) return false;
            Visited.Add(Current->ID);
            Current = Find(Current->SupportPieceID);
            if (!Current) return false;
        }
        return !Current->bFreePlacement || Current->Storey == 0;
    }
    if (Piece.Kind == EICHousePiece::Floor)
        return Piece.Storey == 0 || AllCells(Piece, [this](FIntPoint Cell) { return HasUpperFloorSupport(Cell); });
    if (Piece.OccupiesGround()) return true;
    if (Piece.Kind == EICHousePiece::CeilingLamp)
    {
        return (Piece.Storey == 0 && HasFloor(Piece.Cell, 1)) ||
            Pieces.ContainsByPredicate([&Piece](const FICHousePiece& Roof)
            {
                return Roof.Kind == EICHousePiece::Roof && Roof.Storey == Piece.Storey && Roof.Footprint().Contains(Piece.Cell);
            });
    }
    if (Piece.IsWallMounted())
    {
        const auto Edge = Piece.WallSegment(0);
        const auto Mount = Piece.Kind == EICHousePiece::Curtain ? EICHousePiece::Window : EICHousePiece::Wall;
        if (!Pieces.ContainsByPredicate([Edge, Mount](const FICHousePiece& Panel)
        {
            if (Panel.Kind != Mount) return false;
            for (int32 Segment = 0; Segment < Panel.Span(); ++Segment)
                if (Panel.WallSegment(Segment) == Edge) return true;
            return false;
        })) return false;
    }
    if (Piece.IsRoofSection())
        return !AllCells(Piece, [this,&Piece](FIntPoint Cell) { return !HasFloor(Cell, Piece.Storey); });
    if (Piece.Kind == EICHousePiece::Roof)
        // Preserve old saved roofs; newly placed roofs additionally require wall-top support in CanPlace.
        return !AllCells(Piece, [this,&Piece](FIntPoint Cell) { return !HasFloor(Cell, Piece.Storey) && !HasUpperFloorSupport(Cell, Piece.Storey+1); });
    return AllCells(Piece, [this,&Piece](FIntPoint Cell)
    {
        if (!NeedsFloorAt(Piece, Cell) || HasFloor(Cell, Piece.Storey)) return true;
        // A stairwell may meet an exterior wall. The wall directly below still supports
        // its upper wall even where the walkable floor is deliberately open.
        if (Piece.IsWall() && Piece.Storey>0)
        {
            FIntVector Edge=Piece.WallSegment(Piece.Rotation%2==0?Cell.Y-Piece.Cell.Y:Cell.X-Piece.Cell.X);
            Edge.Z-=2;
            return Pieces.ContainsByPredicate([Edge,&Piece](const FICHousePiece& Lower)
            {
                if (!Lower.IsWall() || Lower.Storey+1!=Piece.Storey) return false;
                for(int32 Segment=0;Segment<Lower.Span();++Segment)
                    if(Lower.WallSegment(Segment)==Edge)return true;
                return false;
            });
        }
        return false;
    });
}

bool FICHouseBuildState::CanPlace(const FICHousePiece& Piece, FGuid Ignore) const
{
    if (Piece.Rotation > 3 || Piece.Kind > EICHousePiece::StorageChest || !Fits(GetBuildBounds(), Piece) || !HasSupport(Piece))
        return false;
    if (Piece.Kind == EICHousePiece::Roof &&
        AllCells(Piece, [this,&Piece](FIntPoint Cell) { return !HasUpperFloorSupport(Cell, Piece.Storey+1); })) return false;
    if (Piece.Kind == EICHousePiece::PetFence && PlotTier < 2 && !Ignore.IsValid()) return false;
    if(Piece.Kind==EICHousePiece::FarmPlot && PlacedFarmCount()>=MaxFarmPlots)
    {
        const auto* Moving=Find(Ignore);
        if(!Moving||Moving->Kind!=EICHousePiece::FarmPlot)return false;
    }
    if (Piece.Kind == EICHousePiece::StorageChest && Pieces.FilterByPredicate([Ignore](const FICHousePiece& Existing)
        { return Existing.Kind == EICHousePiece::StorageChest && Existing.ID != Ignore; }).Num() >= 10) return false;

    const auto Area = Piece.Footprint();
    return !Pieces.ContainsByPredicate([&Piece, &Area, Ignore](const FICHousePiece& Existing)
    {
        if (Ignore.IsValid() && Existing.ID == Ignore) return false;
        // Free objects use their actual mesh bounds in AICPlayerHouse::CanPlace, not occupied grid cells.
        if (Piece.bFreePlacement || Existing.bFreePlacement) return false;
        if (((Piece.Kind == EICHousePiece::Floor && Piece.Storey == 1 && Existing.Storey == 0 &&
              (Existing.Kind == EICHousePiece::Stairs || Existing.Kind == EICHousePiece::Roof)) ||
             (Existing.Kind == EICHousePiece::Floor && Existing.Storey == 1 && Piece.Storey == 0 &&
              (Piece.Kind == EICHousePiece::Stairs || Piece.Kind == EICHousePiece::Roof))) &&
            Overlaps(Area,Existing.Footprint())) return true;
        if (Existing.Storey != Piece.Storey) return false;
        if (Piece.OccupiesGround())
            return Existing.OccupiesGround() && (GroundMask(Piece) & GroundMask(Existing)) != 0 &&
                Overlaps(Area, Existing.Footprint());
        if (Piece.OccupiesFurnitureSpace()) return Existing.OccupiesFurnitureSpace() && Overlaps(Area, Existing.Footprint());
        if (Piece.IsWallMounted()) return Existing.Kind == Piece.Kind && Piece.WallSegment(0) == Existing.WallSegment(0);
        if (Piece.Kind == EICHousePiece::CeilingLamp) return Existing.Kind == Piece.Kind && Existing.Cell == Piece.Cell;
        if (Piece.Kind == EICHousePiece::CornerPost) return Existing.Kind == Piece.Kind && Existing.Corner() == Piece.Corner();
        if (Piece.Kind == EICHousePiece::Roof) return Existing.Kind == Piece.Kind && Overlaps(Area,Existing.Footprint());
        if ((!Piece.IsWall() && Piece.Kind != EICHousePiece::Railing) ||
            (!Existing.IsWall() && Existing.Kind != EICHousePiece::Railing)) return false;
        for (int32 A = 0; A < Piece.Span(); ++A)
            for (int32 B = 0; B < Existing.Span(); ++B)
                if (Piece.WallSegment(A) == Existing.WallSegment(B)) return true;
        return false;
    });
}

void FICHouseBuildState::Remove(FGuid ID)
{
    if (!Pieces.RemoveAll([ID](const FICHousePiece& Piece) { return Piece.ID == ID; })) return;
    TSet<FGuid> Unsupported;
    do
    {
        Unsupported.Reset();
        for (const FICHousePiece& Piece : Pieces)
            if (!HasSupport(Piece)) Unsupported.Add(Piece.ID);
        Pieces.RemoveAll([&Unsupported](const FICHousePiece& Piece) { return Unsupported.Contains(Piece.ID); });
    }
    while (!Unsupported.IsEmpty());
    for (auto It = Beds.CreateIterator(); It; ++It)
        if (!Find(It.Value())) It.RemoveCurrent();
    FarmWorkers.Remove(ID);
}

bool FICHouseBuildState::IsValid() const
{
    for(const auto& Stock:ConstructionStock)if(Stock.Key.IsNone()||Stock.Value<0||Stock.Value>999)return false;
    constexpr int32 MaxCells = GridWidth * GridDepth;
    if (PlotTier < 1 || PlotTier > MaxPlotTier || Pieces.Num() > MaxCells * 6 || Beds.Num() > MaxCells || FarmWorkers.Num() > MaxCells)
        return false;
    const FIntRect Bounds(0, FirstRow, GridWidth, LastRow);
    TSet<FGuid> IDs;
    TMap<FIntVector, uint8> Ground;
    for (const FICHousePiece& Piece : Pieces)
    {
        if (!Piece.ID.IsValid() || IDs.Contains(Piece.ID) || !Fits(Bounds, Piece) ||
            Piece.Kind > EICHousePiece::StorageChest || Piece.Rotation > 3 || !HasSupport(Piece))
            return false;
        IDs.Add(Piece.ID);
        if (!Piece.bFreePlacement && Piece.OccupiesGround() && !AllCells(Piece, [&](FIntPoint Cell)
        {
            const FIntVector Position(Cell.X,Cell.Y,Piece.Storey);
            auto& Mask = Ground.FindOrAdd(Position);
            const uint8 Occupied = GroundMask(Piece);
            if ((Mask & Occupied) != 0) return false;
            Mask |= Occupied;
            return true;
        })) return false;
    }
    TSet<FIntVector> Furniture;
    TSet<FIntVector> WallEdges;
    TSet<FIntVector> WindowCovers;
    TSet<FIntVector> WallLights;
    TSet<FIntVector> CeilingLights;
    TSet<FIntVector> Corners;
    TSet<FIntVector> Roofs;
    TSet<FGuid> BedIDs;
    TSet<FGuid> Farms;
    for (const FICHousePiece& Piece : Pieces)
    {
        if (Piece.bFreePlacement)
        {
            if (Piece.Kind == EICHousePiece::Bed) BedIDs.Add(Piece.ID);
            if (Piece.Kind == EICHousePiece::FarmPlot) Farms.Add(Piece.ID);
            continue;
        }
        if (Piece.OccupiesGround())
        {
            if (Piece.Kind == EICHousePiece::FarmPlot) Farms.Add(Piece.ID);
            continue;
        }
        if (!AllCells(Piece, [&](FIntPoint Cell)
        {
            const FIntVector Position(Cell.X,Cell.Y,Piece.Storey);
            if (Piece.OccupiesFurnitureSpace())
            {
                if (Furniture.Contains(Position)) return false;
                Furniture.Add(Position);
            }
            if (Piece.Kind == EICHousePiece::Roof)
            {
                if (Roofs.Contains(Position)) return false;
                Roofs.Add(Position);
            }
            if (Piece.Storey == 0 && (Piece.Kind == EICHousePiece::Roof || Piece.Kind == EICHousePiece::Stairs) &&
                HasFloor(Cell, 1)) return false;
            return true;
        })) return false;
        if (Piece.IsWallMounted())
        {
            const FIntVector Edge = Piece.WallSegment(0);
            auto& Mounts = Piece.Kind == EICHousePiece::Curtain ? WindowCovers : WallLights;
            if (Mounts.Contains(Edge)) return false;
            Mounts.Add(Edge);
        }
        if (Piece.Kind == EICHousePiece::CeilingLamp || Piece.Kind == EICHousePiece::CornerPost)
        {
            const bool bCorner = Piece.Kind == EICHousePiece::CornerPost;
            const FIntPoint Cell = bCorner ? Piece.Corner() : Piece.Cell;
            auto& Points = bCorner ? Corners : CeilingLights;
            const FIntVector Position(Cell.X, Cell.Y, Piece.Storey);
            if (Points.Contains(Position)) return false;
            Points.Add(Position);
        }
        if (Piece.Kind == EICHousePiece::Bed) BedIDs.Add(Piece.ID);
        if (Piece.IsWall() || Piece.Kind == EICHousePiece::Railing)
            for (int32 Segment = 0; Segment < Piece.Span(); ++Segment)
            {
                const FIntVector Edge = Piece.WallSegment(Segment);
                if (WallEdges.Contains(Edge)) return false;
                WallEdges.Add(Edge);
            }
    }
    TSet<FGuid> Assigned;
    for (const auto& Pair : Beds)
    {
        if (Pair.Key.IsNone() || !BedIDs.Contains(Pair.Value) || Assigned.Contains(Pair.Value))
            return false;
        Assigned.Add(Pair.Value);
    }
    for (const auto& Pair : FarmWorkers)
        if (Pair.Value.IsNone() || !Farms.Contains(Pair.Key))
            return false;
    return true;
}
