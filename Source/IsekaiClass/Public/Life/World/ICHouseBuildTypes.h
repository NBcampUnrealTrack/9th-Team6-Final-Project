#pragma once

#include "CoreMinimal.h"
#include "ICHouseBuildTypes.generated.h"

UENUM(BlueprintType)
enum class EICHousePiece : uint8
{
    Floor, Wall, Doorway, Bed, Chair, Kitchen, FarmPlot, PetFence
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

    bool IsWall() const { return Kind == EICHousePiece::Wall || Kind == EICHousePiece::Doorway; }
    bool IsFurniture() const { return Kind >= EICHousePiece::Bed && Kind <= EICHousePiece::Kitchen; }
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
    bool HasFloor(FIntPoint Cell) const;
    bool CanPlace(const FICHousePiece& Piece, FGuid Ignore = {}) const;
    void Remove(FGuid ID);
    bool IsValid() const;
};
