#pragma once

#include "CoreMinimal.h"
#include "ICHouseBuildTypes.generated.h"

UENUM(BlueprintType)
enum class EICHousePiece : uint8
{
    Floor, Wall, Doorway, Bed, Chair, Kitchen, FarmPlot, PetFence,
    Aquarium, Workbench1, Workbench2, Workbench3, Sewing1, Sewing2, Sewing3,
    Kitchen1, Kitchen2, Kitchen3, Carpentry1, Carpentry2, GemBench,
    Window, Roof, Stairs, Sofa, Dresser, Bookcase, Wardrobe, Desk, Curtain, Decor, Beam, Railing, Lamp, Doll, Bath
};

USTRUCT()
struct FICHousePiece
{
    GENERATED_BODY()

    UPROPERTY(SaveGame) FGuid ID;
    UPROPERTY(SaveGame) FIntPoint Cell = FIntPoint::ZeroValue;
    UPROPERTY(SaveGame) EICHousePiece Kind = EICHousePiece::Floor;
    UPROPERTY(SaveGame) uint8 Rotation = 0;
    // Zero is the missing field in saves written before the 2 m grid.
    UPROPERTY(SaveGame) uint8 FootprintCells = 0;
    // Zero preserves the square footprint in existing saves.
    UPROPERTY(SaveGame) uint8 LengthCells = 0;
    UPROPERTY(SaveGame) uint8 Storey = 0;
    UPROPERTY(SaveGame) FName Variant;
    UPROPERTY(SaveGame) FName WallFinish;

    bool IsWall() const { return Kind == EICHousePiece::Wall || Kind == EICHousePiece::Doorway ||
        Kind == EICHousePiece::Window || Kind == EICHousePiece::Beam; }
    bool IsWallMounted() const { return Kind == EICHousePiece::Curtain; }
    bool UsesFloorEdge() const { return IsWall() || IsWallMounted() || Kind == EICHousePiece::Railing; }
    bool IsWorkshopPiece() const { return Kind >= EICHousePiece::Aquarium && Kind <= EICHousePiece::GemBench; }
    bool IsFurniture() const { return (Kind >= EICHousePiece::Bed && Kind <= EICHousePiece::Kitchen) || IsWorkshopPiece() ||
        (Kind >= EICHousePiece::Stairs && Kind <= EICHousePiece::Desk) || Kind == EICHousePiece::Decor ||
        Kind >= EICHousePiece::Lamp; }
    bool OccupiesGround() const { return Kind == EICHousePiece::Floor || Kind == EICHousePiece::FarmPlot || Kind == EICHousePiece::PetFence; }
    int32 Span() const { return FMath::Max(1, int32(FootprintCells)); }
    void SetPlacementSize();
    FIntPoint FootprintSize() const;
    FIntRect Footprint() const { return FIntRect(Cell, Cell + FootprintSize()); }
    FIntVector WallSegment(int32 AlongEdge) const;
};

USTRUCT()
struct FICHouseBuildState
{
    GENERATED_BODY()

    static constexpr int32 GridWidth = 36;
    static constexpr int32 GridDepth = 24;
    static constexpr int32 FirstRow = -12;
    static constexpr int32 LastRow = FirstRow + GridDepth;
    static constexpr double CellSize = 200.0;
    static constexpr double WallHeight = 300.0;
    static constexpr double StoreyHeight = 320.0;
    static constexpr int32 MaxPlotTier = 3;

    UPROPERTY(SaveGame) int32 PlotTier = 1;
    UPROPERTY(SaveGame) TArray<FICHousePiece> Pieces;
    UPROPERTY(SaveGame) TMap<FName, FGuid> Beds;
    UPROPERTY(SaveGame) TMap<FGuid, FName> FarmWorkers;

    static bool InBounds(FIntPoint Cell);
    FIntRect GetBuildBounds() const;
    static FIntRect GetBuildBoundsForTier(int32 Tier);
    bool UpgradeLegacyCells();
    const FICHousePiece* Find(FGuid ID) const;
    bool HasFloor(FIntPoint Cell, uint8 Storey = 0) const;
    bool HasUpperFloorSupport(FIntPoint Cell) const;
    bool HasWindow(const FICHousePiece& Piece) const;
    bool CanPlace(const FICHousePiece& Piece, FGuid Ignore = {}) const;
    void Remove(FGuid ID);
    bool IsValid() const;
};
