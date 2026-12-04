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
    const bool bWideRoof = Piece.Kind == EICHousePiece::Roof && Piece.FootprintCells == 6 && Piece.LengthCells == 4;
    return (Piece.FootprintCells <= 2 || bWideRoof) && Piece.Storey < 2 &&
        (Piece.Storey == 0 || !Piece.OccupiesGround() || Piece.Kind == EICHousePiece::Floor) &&
        (Piece.Kind != EICHousePiece::GardenTree || Piece.FootprintCells == 2) &&
        (Piece.LengthCells == 0 || bLongFurniture || bStairs || bWideRoof) &&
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

const FIntPoint StarterCorner(20, -9);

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
    // The access road meets the far end of the plot on its west side.
    return FIntRect(Tier >= 3 ? 0 : GridWidth / 2, FirstRow, GridWidth, Tier >= 2 ? LastRow : 0);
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
    Add(EICHousePiece::Stairs, TEXT("STARTER_CottageStairs"), Corner+FIntPoint(1,2), 0);
    for (int32 X = 0; X < 6; ++X)
        for (int32 Y = 0; Y < 4; ++Y)
            if (Y != 2 || X < 1 || X > 3)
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
        for (const FIntPoint Offset : {FIntPoint(1,0), FIntPoint(4,0), FIntPoint(1,3), FIntPoint(4,3)})
            Add(EICHousePiece::CeilingLamp, TEXT("STARTER_CeilingLantern"), Corner+Offset, Storey);
    // Leave a full grid cell between the cottage and the two rows of seed beds.
    for (const FIntPoint Offset : {FIntPoint(7,3), FIntPoint(8,3), FIntPoint(7,4), FIntPoint(8,4)})
        Add(EICHousePiece::FarmPlot, NAME_None, Corner+Offset, 0);
    Starter.LayoutVersion = CurrentLayoutVersion;
    if (!bComplete || !Starter.IsValid()) return false;
    *this = MoveTemp(Starter);
    return true;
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
    if (LayoutVersion >= CurrentLayoutVersion) return true;
    // Split the old starter roof in place. Keep custom structures and their part IDs.
    const auto* Table = FICHouseStyleRow::GetTable();
    if (!Pieces.IsEmpty() && !Table) return true;
    const int32 OldRoof = LayoutVersion < 1 ? Pieces.IndexOfByPredicate([](const FICHousePiece& Piece)
    {
        return Piece.Variant == TEXT("STARTER_CottageRoof") && Piece.Cell == StarterCorner &&
            Piece.Storey == 1 && Piece.Rotation == 1 && Piece.Span() == 6 && Piece.LengthCells == 4;
    }) : INDEX_NONE;
    if (OldRoof != INDEX_NONE && Table->GetRowMap().Contains(TEXT("STARTER_Roof_11")))
    {
        const FGuid RoofID = Pieces[OldRoof].ID;
        Pieces.RemoveAt(OldRoof);
        AddRoofSections(Pieces, StarterCorner, RoofID);
        if (!IsValid())
        {
            Pieces.SetNum(Pieces.Num()-6);
            auto& Roof = Pieces.AddDefaulted_GetRef();
            Roof.ID = RoofID;
            Roof.Cell = StarterCorner;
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
                Piece.Rotation == 0 && Piece.Cell == StarterCorner+FIntPoint(1,1);
        });
        if (Stair)
        {
            TArray<FICHousePiece*> Tiles;
            for (int32 X = 1; X <= 3; ++X)
                if (auto* Tile = MovedStair.Pieces.FindByPredicate([X](const FICHousePiece& Piece)
                {
                    return Piece.Variant == TEXT("STARTER_CottageFloorTile") && Piece.Storey == 1 &&
                        Piece.Cell == StarterCorner+FIntPoint(X,2);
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
                    Post.Cell = StarterCorner + FIntPoint(X*5, Y*3);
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

bool FICHouseBuildState::HasUpperFloorSupport(FIntPoint Cell) const
{
    const auto HasWallAt = [this](const FIntVector& Edge)
    {
        return Pieces.ContainsByPredicate([&Edge](const FICHousePiece& Wall)
        {
            if (Wall.Storey != 0 || !Wall.IsWall()) return false;
            for (int32 Index = 0; Index < Wall.Span(); ++Index)
                if (Wall.WallSegment(Index) == Edge) return true;
            return false;
        });
    };
    for (int32 Axis = 0; Axis < 2; ++Axis)
    {
        const auto Edge = [Cell, Axis](int32 Offset)
        {
            return FIntVector(Cell.X + (Axis == 0 ? Offset : 0), Cell.Y + (Axis == 1 ? Offset : 0), Axis);
        };
        if (HasWallAt(Edge(0)) || HasWallAt(Edge(1)) || (HasWallAt(Edge(-1)) && HasWallAt(Edge(2))) ||
            (HasWallAt(Edge(-2)) && HasWallAt(Edge(2))) || (HasWallAt(Edge(-1)) && HasWallAt(Edge(3))))
            return true;
    }
    return false;
}

bool FICHouseBuildState::HasSupport(const FICHousePiece& Piece) const
{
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
    return AllCells(Piece, [this,&Piece](FIntPoint Cell)
    {
        return !NeedsFloorAt(Piece, Cell) || HasFloor(Cell, Piece.Storey);
    });
}

bool FICHouseBuildState::CanPlace(const FICHousePiece& Piece, FGuid Ignore) const
{
    if (Piece.Rotation > 3 || Piece.Kind > EICHousePiece::StorageChest || !Fits(GetBuildBounds(), Piece) || !HasSupport(Piece))
        return false;
    if (Piece.Kind == EICHousePiece::PetFence && PlotTier < 2 && !Ignore.IsValid()) return false;
    if (Piece.Kind == EICHousePiece::StorageChest && Pieces.FilterByPredicate([Ignore](const FICHousePiece& Existing)
        { return Existing.Kind == EICHousePiece::StorageChest && Existing.ID != Ignore; }).Num() >= 10) return false;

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
        if (Piece.OccupiesGround() && !AllCells(Piece, [&](FIntPoint Cell)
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
