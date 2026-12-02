#include "Life/World/ICHouseBuildTypes.h"
#include "Life/World/ICHouseStyleRow.h"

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
    const bool bLongFurniture = (Piece.Kind == EICHousePiece::Bed || Piece.Kind == EICHousePiece::Sofa) &&
        Piece.FootprintCells == 1 && Piece.LengthCells == 2;
    const bool bStairs = Piece.Kind == EICHousePiece::Stairs && Piece.FootprintCells == 1 &&
        Piece.LengthCells == 3 && Piece.Storey == 0;
    return Piece.FootprintCells <= 2 && Piece.Storey < 2 &&
        (Piece.Storey == 0 || (Piece.Kind != EICHousePiece::FarmPlot && Piece.Kind != EICHousePiece::PetFence)) &&
        (Piece.LengthCells == 0 || bLongFurniture || bStairs) &&
        Bounds.Contains(Piece.Cell) &&
        Bounds.Contains(Piece.Footprint().Max - FIntPoint(1, 1));
}

bool Overlaps(const FIntRect& A, const FIntRect& B)
{
    return A.Min.X < B.Max.X && B.Min.X < A.Max.X && A.Min.Y < B.Max.Y && B.Min.Y < A.Max.Y;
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
}

void FICHousePiece::SetPlacementSize()
{
    FootprintCells = Kind == EICHousePiece::PetFence ? 2 : 1;
    LengthCells = Kind == EICHousePiece::Stairs ? 3 :
        (Kind == EICHousePiece::Bed || Kind == EICHousePiece::Sofa ? 2 : 0);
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
    // The access road meets the far end of the plot on its west side.
    return FIntRect(Tier >= 3 ? 0 : GridWidth / 2, FirstRow, GridWidth, Tier >= 2 ? LastRow : 0);
}

bool FICHouseBuildState::UpgradeLegacyCells()
{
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
        return Piece.Storey == Storey && Piece.Kind == EICHousePiece::Floor && Piece.Footprint().Contains(Cell);
    });
}

bool FICHouseBuildState::HasUpperFloorSupport(FIntPoint Cell) const
{
    return Pieces.ContainsByPredicate([Cell](const FICHousePiece& Wall)
    {
        if (Wall.Storey != 0 || !Wall.IsWall()) return false;
        for (int32 Index = 0; Index < Wall.Span(); ++Index)
        {
            const FIntVector Edge = Wall.WallSegment(Index);
            if (Edge.Z == 0 && Edge.Y == Cell.Y && (Edge.X == Cell.X || Edge.X == Cell.X+1)) return true;
            if (Edge.Z == 1 && Edge.X == Cell.X && (Edge.Y == Cell.Y || Edge.Y == Cell.Y+1)) return true;
        }
        return false;
    });
}

bool FICHouseBuildState::HasWindow(const FICHousePiece& Piece) const
{
    return Pieces.ContainsByPredicate([&Piece](const FICHousePiece& Window)
    {
        return Window.Kind == EICHousePiece::Window && Window.WallSegment(0) == Piece.WallSegment(0);
    });
}

bool FICHouseBuildState::CanPlace(const FICHousePiece& Piece, FGuid Ignore) const
{
    if (!Fits(GetBuildBounds(), Piece) || Piece.Rotation > 3 || Piece.Kind > EICHousePiece::Bath)
        return false;
    if (!Piece.OccupiesGround() && !AllCells(Piece, [this,&Piece](FIntPoint Cell) { return HasFloor(Cell,Piece.Storey); }))
        return false;
    if (Piece.Kind == EICHousePiece::Floor && Piece.Storey == 1 &&
        !AllCells(Piece, [this](FIntPoint Cell) { return HasUpperFloorSupport(Cell); }))
        return false;
    if (Piece.IsWallMounted() && !HasWindow(Piece))
        return false;

    const auto Area = Piece.Footprint();
    return !Pieces.ContainsByPredicate([&Piece, &Area, Ignore](const FICHousePiece& Existing)
    {
        if (Ignore.IsValid() && Existing.ID == Ignore) return false;
        if (((Piece.Kind == EICHousePiece::Floor && Piece.Storey == 1 && Existing.Storey == 0 &&
              (Existing.Kind == EICHousePiece::Stairs || Existing.Kind == EICHousePiece::Roof)) ||
             (Existing.Kind == EICHousePiece::Floor && Existing.Storey == 1 && Piece.Storey == 0 &&
              (Piece.Kind == EICHousePiece::Stairs || Piece.Kind == EICHousePiece::Roof))) &&
            Overlaps(Area,Existing.Footprint())) return true;
        if (Existing.Storey != Piece.Storey) return false;
        if (Piece.OccupiesGround()) return Existing.OccupiesGround() && Overlaps(Area, Existing.Footprint());
        if (Piece.IsFurniture()) return Existing.IsFurniture() && Overlaps(Area, Existing.Footprint());
        if (Piece.IsWallMounted()) return Existing.IsWallMounted() && Piece.WallSegment(0) == Existing.WallSegment(0);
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
    const FICHousePiece* Target = Find(ID);
    if (!Target) return;
    const FICHousePiece Copy = *Target;
    Pieces.RemoveAll([&Copy](const FICHousePiece& Piece)
    {
        return Piece.ID == Copy.ID ||
            (Copy.Storey == Piece.Storey && Copy.Kind == EICHousePiece::Floor && !Piece.OccupiesGround() &&
             Overlaps(Copy.Footprint(), Piece.Footprint())) ||
            (Copy.Kind == EICHousePiece::Window && Piece.IsWallMounted() &&
             Copy.WallSegment(0) == Piece.WallSegment(0));
    });
    for (auto It = Beds.CreateIterator(); It; ++It)
        if (!Find(It.Value())) It.RemoveCurrent();
    FarmWorkers.Remove(ID);
}

bool FICHouseBuildState::IsValid() const
{
    constexpr int32 MaxCells = GridWidth * GridDepth;
    if (PlotTier < 1 || PlotTier > MaxPlotTier || Pieces.Num() > MaxCells * 6 || Beds.Num() > MaxCells || FarmWorkers.Num() > MaxCells)
        return false;
    const FIntRect Bounds(0, FirstRow, GridWidth, LastRow);
    TSet<FGuid> IDs;
    TSet<FIntVector> Floors;
    TSet<FIntVector> Ground;
    for (const FICHousePiece& Piece : Pieces)
    {
        if (!Piece.ID.IsValid() || IDs.Contains(Piece.ID) || !Fits(Bounds, Piece) ||
            Piece.Kind > EICHousePiece::Bath || Piece.Rotation > 3)
            return false;
        IDs.Add(Piece.ID);
        if (Piece.OccupiesGround() && !AllCells(Piece, [&](FIntPoint Cell)
        {
            const FIntVector Position(Cell.X,Cell.Y,Piece.Storey);
            if (Ground.Contains(Position)) return false;
            Ground.Add(Position);
            if (Piece.Kind == EICHousePiece::Floor)
            {
                if (Piece.Storey == 1 && !HasUpperFloorSupport(Cell)) return false;
                Floors.Add(Position);
            }
            return true;
        })) return false;
    }
    TSet<FIntVector> Furniture;
    TSet<FIntVector> WallEdges;
    TSet<FIntVector> WindowCovers;
    TSet<FIntVector> Roofs;
    TSet<FGuid> BedIDs;
    TSet<FGuid> Farms;
    for (const FICHousePiece& Piece : Pieces)
    {
        if (Piece.OccupiesGround())
        {
            if (Piece.Kind == EICHousePiece::FarmPlot) Farms.Add(Piece.ID);
            continue;
        }
        if (!AllCells(Piece, [&](FIntPoint Cell)
        {
            const FIntVector Position(Cell.X,Cell.Y,Piece.Storey);
            if (!Floors.Contains(Position)) return false;
            if (Piece.IsFurniture())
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
                Floors.Contains(FIntVector(Cell.X,Cell.Y,1))) return false;
            return true;
        })) return false;
        if (Piece.IsWallMounted())
        {
            const FIntVector Edge = Piece.WallSegment(0);
            if (!HasWindow(Piece) || WindowCovers.Contains(Edge)) return false;
            WindowCovers.Add(Edge);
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
