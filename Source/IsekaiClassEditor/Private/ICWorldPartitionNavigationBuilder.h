// 나뉘어 로드되는 월드 구역에 길찾기 데이터를 생성합니다.
// 실제로 이동 가능한 영역을 빌드 범위로 삼아 구역 단위로 길찾기 결과를 기록합니다.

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
    bool bTargetedCells = false;
    // IterativeCells2D uses one world-wide Z slice; selection is by XY only.
    TSet<FWorldBuilderCellCoord> PortalCells;
};
