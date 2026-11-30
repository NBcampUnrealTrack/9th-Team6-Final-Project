#include "Life/World/ICHouseBuildTypes.h"

namespace
{
bool Fits(const FIntRect& Bounds, const FICHousePiece& Piece)
{
    return Piece.FootprintCells <= 2 &&
        (Piece.LengthCells == 0 || (Piece.Kind == EICHousePiece::Bed && Piece.FootprintCells == 1 && Piece.LengthCells == 2)) &&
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
    LengthCells = Kind == EICHousePiece::Bed ? 2 : 0;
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
    return Rotation % 2 == 0 ? FIntVector(Cell.X + Outside, Cell.Y + AlongEdge, 0) :
        FIntVector(Cell.X + AlongEdge, Cell.Y + Outside, 1);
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

bool FICHouseBuildState::HasFloor(FIntPoint Cell) const
{
    return Pieces.ContainsByPredicate([Cell](const FICHousePiece& Piece)
    {
        return Piece.Kind == EICHousePiece::Floor && Piece.Footprint().Contains(Cell);
    });
}

bool FICHouseBuildState::CanPlace(const FICHousePiece& Piece, FGuid Ignore) const
{
    if (!Fits(GetBuildBounds(), Piece) || Piece.Rotation > 3 || Piece.Kind > EICHousePiece::PetFence)
        return false;
    if (!Piece.OccupiesGround() && !AllCells(Piece, [this](FIntPoint Cell) { return HasFloor(Cell); }))
        return false;

    const auto Area = Piece.Footprint();
    return !Pieces.ContainsByPredicate([&Piece, &Area, Ignore](const FICHousePiece& Existing)
    {
        if (Ignore.IsValid() && Existing.ID == Ignore) return false;
        if (Piece.OccupiesGround()) return Existing.OccupiesGround() && Overlaps(Area, Existing.Footprint());
        if (Piece.IsFurniture()) return Existing.IsFurniture() && Overlaps(Area, Existing.Footprint());
        if (!Existing.IsWall()) return false;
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
            (Copy.Kind == EICHousePiece::Floor && !Piece.OccupiesGround() && Overlaps(Copy.Footprint(), Piece.Footprint()));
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
    TSet<FIntPoint> Floors;
    TSet<FIntPoint> Ground;
    for (const FICHousePiece& Piece : Pieces)
    {
        if (!Piece.ID.IsValid() || IDs.Contains(Piece.ID) || !Fits(Bounds, Piece) ||
            Piece.Kind > EICHousePiece::PetFence || Piece.Rotation > 3)
            return false;
        IDs.Add(Piece.ID);
        if (Piece.OccupiesGround() && !AllCells(Piece, [&](FIntPoint Cell)
        {
            if (Ground.Contains(Cell)) return false;
            Ground.Add(Cell);
            if (Piece.Kind == EICHousePiece::Floor) Floors.Add(Cell);
            return true;
        })) return false;
    }
    TSet<FIntPoint> Furniture;
    TSet<FIntVector> WallEdges;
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
            if (!Floors.Contains(Cell)) return false;
            if (Piece.IsFurniture())
            {
                if (Furniture.Contains(Cell)) return false;
                Furniture.Add(Cell);
            }
            return true;
        })) return false;
        if (Piece.Kind == EICHousePiece::Bed) BedIDs.Add(Piece.ID);
        if (Piece.IsWall())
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
