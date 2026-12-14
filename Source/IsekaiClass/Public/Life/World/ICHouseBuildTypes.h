// 집의 건축 품목과 배치 요청에 사용하는 공통 형식입니다.
// 편집 화면과 저장 시스템이 구조물·가구·텃밭 등의 배치를 같은 정보로 읽습니다.

#pragma once

#include "CoreMinimal.h"
#include "ICHouseBuildTypes.generated.h"

struct FICRecipeRow;

UENUM(BlueprintType)
enum class EICHousePiece : uint8
{
    Floor, Wall, Doorway, Bed, Chair, Kitchen, FarmPlot, PetFence,
    Aquarium, Workbench1, Workbench2, Workbench3, Sewing1, Sewing2, Sewing3,
    Kitchen1, Kitchen2, Kitchen3, Carpentry1, Carpentry2, GemBench,
    Window, Roof, Stairs, Sofa, Dresser, Bookcase, Wardrobe, Desk, Curtain, Decor, Beam, Railing, Lamp, Doll, Bath, GardenTree,
    WallLamp, CeilingLamp, CornerPost, Foundation, StorageChest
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
    UPROPERTY(SaveGame) bool bLightOff = false;
    /** Continuous plot-local placement, relative to the legacy cell centre. */
    UPROPERTY(SaveGame) bool bFreePlacement = false;
    UPROPERTY(SaveGame) FVector PlacementOffset = FVector::ZeroVector;
    UPROPERTY(SaveGame) FGuid SupportPieceID;

    bool IsWall() const { return Kind == EICHousePiece::Wall || Kind == EICHousePiece::Doorway ||
        Kind == EICHousePiece::Window || Kind == EICHousePiece::Beam; }
    bool IsLight() const { return Kind == EICHousePiece::Lamp || Kind == EICHousePiece::WallLamp || Kind == EICHousePiece::CeilingLamp; }
    bool IsWallMounted() const { return Kind == EICHousePiece::WallLamp || (Kind == EICHousePiece::Curtain && !bFreePlacement); }
    bool AllowsFreePlacement() const { return !IsFloorSurface() && !IsWall() && Kind != EICHousePiece::WallLamp && Kind != EICHousePiece::Roof; }
    bool IsRoofSection() const { return Kind == EICHousePiece::Roof && Variant.ToString().StartsWith(TEXT("STARTER_Roof_")); }
    bool UsesFloorEdge() const { return IsWall() || IsWallMounted() || Kind == EICHousePiece::Railing; }
    bool IsWorkshopPiece() const { return Kind >= EICHousePiece::Aquarium && Kind <= EICHousePiece::GemBench; }
    static bool IsGardenConstruction(EICHousePiece Kind, FName Variant = NAME_None)
    {
        return Kind == EICHousePiece::FarmPlot || (Kind >= EICHousePiece::Workbench1 && Kind <= EICHousePiece::GemBench) ||
            (Kind == EICHousePiece::Desk && Variant == TEXT("ATLAS_PET_COMBINER"));
    }
    bool IsGardenPlacement() const { return IsGardenConstruction(Kind, Variant) || Kind == EICHousePiece::GardenTree; }
    static bool IsCottageFurnishing(EICHousePiece Kind, FName Variant = NAME_None)
    {
        return ((Kind == EICHousePiece::Bed || Kind == EICHousePiece::StorageChest) && Variant.IsNone()) ||
            (Kind == EICHousePiece::Desk && Variant == TEXT("ATLAS_GROWTH_DESK"));
    }
    bool IsCottageFurnishing() const { return IsCottageFurnishing(Kind, Variant); }
    bool IsPlayerPlacement() const { return IsGardenPlacement() || IsCottageFurnishing(); }
    bool IsFurniture() const { return (Kind >= EICHousePiece::Bed && Kind <= EICHousePiece::Kitchen) || IsWorkshopPiece() ||
        (Kind >= EICHousePiece::Stairs && Kind <= EICHousePiece::Desk) || Kind == EICHousePiece::Decor ||
        (Kind >= EICHousePiece::Lamp && Kind <= EICHousePiece::CeilingLamp) || Kind == EICHousePiece::StorageChest; }
    bool OccupiesFurnitureSpace() const { return IsFurniture() && !IsWallMounted() && Kind != EICHousePiece::CeilingLamp; }
    bool IsFloorSurface() const { return Kind == EICHousePiece::Floor || Kind == EICHousePiece::Foundation; }
    bool OccupiesGround() const { return IsFloorSurface() || Kind == EICHousePiece::FarmPlot ||
        Kind == EICHousePiece::PetFence || Kind == EICHousePiece::GardenTree; }
    int32 Span() const { return FMath::Max(1, int32(FootprintCells)); }
    FName GetStockID() const;
    void SetPlacementSize();
    FIntPoint FootprintSize() const;
    FIntRect Footprint() const { return FIntRect(Cell, Cell + FootprintSize()); }
    FIntVector WallSegment(int32 AlongEdge) const;
    FIntPoint Corner() const { return Cell + FIntPoint(Rotation == 0 || Rotation == 1, Rotation == 1 || Rotation == 2); }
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
    static constexpr double FoundationDepth = 100.0;
    static constexpr int32 MaxPlotTier = 3;
    static constexpr int32 CurrentLayoutVersion = 9;
    static constexpr int32 MaxFarmPlots = 30;

    UPROPERTY(SaveGame) int32 PlotTier = 1;
    UPROPERTY(SaveGame) TArray<FICHousePiece> Pieces;
    UPROPERTY(SaveGame) TMap<FName, FGuid> Beds;
    UPROPERTY(SaveGame) TMap<FGuid, FName> FarmWorkers;
    UPROPERTY(SaveGame) int32 LayoutVersion = 0;
    /** Construction stock never enters the bag, has no grade and cannot be sold or discarded. */
    UPROPERTY(SaveGame) TMap<FName,int32> ConstructionStock;
    UPROPERTY(SaveGame) TSet<FName> FirstPlacedVariants;
    UPROPERTY(SaveGame) TSet<FGuid> LegacyRanchFences;
    int32 OwnedCount(FName Variant) const;
    static bool IsFarmVariant(FName Variant);
    static bool IsGardenStock(FName Variant);
    static bool IsRetiredConstructionRecipe(const FICRecipeRow& Recipe);
    int32 PlacedFarmCount() const;
    int32 OwnedFarmCount() const;
    bool CanAddStock(FName Variant, int32 Count, int32 PendingCount = 0) const;
    bool ApplyStockDelta(const FICHouseBuildState& Previous);

    static bool InBounds(FIntPoint Cell);
    FIntRect GetBuildBounds() const;
    static FIntRect GetBuildBoundsForTier(int32 Tier);
    static bool ContainsBuildPositionForTier(int32 Tier, const FVector& PlotPosition);
    static FIntRect CottageBounds();
    bool SetStarterLayout();
    bool UpgradeLegacyCells();
    const FICHousePiece* Find(FGuid ID) const;
    bool HasFloor(FIntPoint Cell, uint8 Storey = 0) const;
    bool HasUpperFloorSupport(FIntPoint Cell, uint8 UpperStorey = 1) const;
    bool CanPlace(const FICHousePiece& Piece, FGuid Ignore = {}) const;
    void Remove(FGuid ID);
    bool IsValid() const;

private:
    bool HasSupport(const FICHousePiece& Piece) const;
};
