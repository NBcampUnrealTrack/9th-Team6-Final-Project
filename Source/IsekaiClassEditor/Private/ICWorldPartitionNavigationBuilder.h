#pragma once
#include "WorldPartition/WorldPartitionNavigationDataBuilder.h"
#include "ICWorldPartitionNavigationBuilder.generated.h"

/** Build all authored navigation bounds without visiting distant ocean/backdrop bounds. */
UCLASS()
class UICWorldPartitionNavigationBuilder : public UWorldPartitionNavigationDataBuilder
{
    GENERATED_BODY()
public:
    UICWorldPartitionNavigationBuilder(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer) {}
protected:
    virtual bool PreRun(UWorld* World,FPackageSourceControlHelper& PackageHelper) override;
    virtual bool ShouldSkipCell(const FWorldBuilderCellCoord& CellCoord) const override;

private:
    bool bPortalsOnly = false;
    // IterativeCells2D uses one world-wide Z slice; selection is by XY only.
    TSet<FWorldBuilderCellCoord> PortalCells;
};
