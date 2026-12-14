// 나뉘어 로드되는 월드 구역에 길찾기 데이터를 생성합니다.
// 실제로 이동 가능한 영역을 빌드 범위로 삼아 구역 단위로 길찾기 결과를 기록합니다.

#include "ICWorldPartitionNavigationBuilder.h"
#include "AI/NavigationSystemBase.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "World/Warp/ICWarpStone.h"

bool UICWorldPartitionNavigationBuilder::PreRun(UWorld* World,FPackageSourceControlHelper& PackageHelper)
{
    bPortalsOnly = HasParam(TEXT("PortalsOnly"));
    PortalCells.Empty();
    FString BoundsTag;
    const bool bTaggedBounds = GetParamValue(TEXT("NavBoundsTag="), BoundsTag);
    double TargetX = 0., TargetY = 0.;
    const bool bHasTargetX = GetParamValue(TEXT("TargetX="), TargetX);
    const bool bHasTargetY = GetParamValue(TEXT("TargetY="), TargetY);
    bTargetedCells = bHasTargetX && bHasTargetY;
    if (bHasTargetX != bHasTargetY || (bTargetedCells && (bTaggedBounds || bPortalsOnly || HasParam(TEXT("CleanPackages")))))
    {
        UE_LOG(LogTemp,Error,TEXT("TargetX and TargetY must be supplied together and cannot be combined with NavBoundsTag, PortalsOnly or CleanPackages."));
        return false;
    }
    if (bTaggedBounds && (BoundsTag.IsEmpty() || bPortalsOnly || HasParam(TEXT("CleanPackages"))))
    {
        UE_LOG(LogTemp,Error,TEXT("NavBoundsTag requires a volume tag and cannot be combined with PortalsOnly or CleanPackages."));
        return false;
    }
    if (bPortalsOnly && HasParam(TEXT("CleanPackages")))
    {
        UE_LOG(LogTemp,Error,TEXT("PortalsOnly is a navigation rebuild, and cannot be combined with CleanPackages."));
        return false;
    }
    if(!World || !World->IsPartitionedWorld() || !Super::PreRun(World,PackageHelper))return false;
    if (bTaggedBounds)
    {
        const FName Tag(*BoundsTag);
        FBox TaggedBounds(ForceInit);
        int32 VolumeCount = 0;
        for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
        {
            if (It->ActorHasTag(Tag))
            {
                TaggedBounds += It->GetComponentsBoundingBox(true);
                ++VolumeCount;
            }
        }
        if (VolumeCount != 1 || !TaggedBounds.IsValid)
        {
            UE_LOG(LogTemp,Error,TEXT("NavBoundsTag %s requires exactly one loaded navigation volume with valid bounds, found %d."),*BoundsTag,VolumeCount);
            return false;
        }
        IterativeWorldBounds = TaggedBounds.ExpandBy(IterativeCellOverlapSize);
        UE_LOG(LogTemp,Display,TEXT("IC navigation bounds for %s: %s"),*BoundsTag,*IterativeWorldBounds.ToString());
        return true;
    }
    const auto* Navigation=World->GetNavigationSystem();
    const FBox Bounds=Navigation?Navigation->GetNavigableWorldBounds():FBox(ForceInit);
    if(!Bounds.IsValid)
    {
        UE_LOG(LogTemp,Error,TEXT("IC navigation build requires loaded authored NavMeshBoundsVolumes."));
        return false;
    }
    // All authored NavMeshBoundsVolumes are non-spatial in the converted map.
    // Keep the normal engine overlap/build/save logic, including every region.
    IterativeWorldBounds=Bounds.ExpandBy(IterativeCellOverlapSize);
    UE_LOG(LogTemp,Display,TEXT("IC navigation bounds: %s"),*IterativeWorldBounds.ToString());

    if (bTargetedCells)
    {
        const FVector Target(TargetX, TargetY, 0.);
        if (!Bounds.IsInsideXY(Target))
        {
            UE_LOG(LogTemp, Error, TEXT("The requested navigation rebuild lies outside the authored bounds."));
            return false;
        }
        const double Halo = FMath::Max(1000., static_cast<double>(IterativeCellOverlapSize));
        const FWorldBuilderCellCoord Min = FCellInfo::GetCellCoord(Target - FVector(Halo, Halo, 0.), IterativeCellSize);
        const FWorldBuilderCellCoord Max = FCellInfo::GetCellCoord(Target + FVector(Halo, Halo, 0.), IterativeCellSize);
        for (int64 Y = Min.Y; Y <= Max.Y; ++Y)
            for (int64 X = Min.X; X <= Max.X; ++X)
                PortalCells.Add(FWorldBuilderCellCoord(X,Y,0));
        UE_LOG(LogTemp, Display, TEXT("IC navigation rebuild around point %s selects %d build cells."), *Target.ToString(), PortalCells.Num());
        return true;
    }

    if (bPortalsOnly)
    {
        // Keep the normal 102400 cm loading cells and the engine's build overlap.
        // The extra halo includes neighboring cell cores whose nav tiles could
        // contain the portal collision, even when the portal is near a boundary.
        const double Padding = FMath::Max(1000., static_cast<double>(IterativeCellOverlapSize));
        const FWorldBuilderCellCoord First = FCellInfo::GetCellCoord(IterativeWorldBounds.Min, IterativeCellSize);
        const FWorldBuilderCellCoord Count = FCellInfo::GetCellCount(IterativeWorldBounds, IterativeCellSize);
        const FWorldBuilderCellCoord End = First + Count;
        TSet<FName> Regions;

        for (TActorIterator<AICWarpStone> It(World); It; ++It)
        {
            const AICWarpStone* Stone = *It;
            if (Stone->AtlasRegionID.IsNone()) continue;
            if (Regions.Contains(Stone->AtlasRegionID) || Stone->GetEffectiveWarpID().IsNone())
            {
                UE_LOG(LogTemp,Error,TEXT("PortalsOnly requires unique, valid region portals: %s"),*Stone->AtlasRegionID.ToString());
                return false;
            }
            Regions.Add(Stone->AtlasRegionID);
            FBox PortalBounds = Stone->GetComponentsBoundingBox(true);
            if (!PortalBounds.IsValid) PortalBounds = FBox(Stone->GetActorLocation(),Stone->GetActorLocation());
            PortalBounds = PortalBounds.ExpandBy(FVector(Padding,Padding,0.));
            const FWorldBuilderCellCoord Min = FCellInfo::GetCellCoord(PortalBounds.Min,IterativeCellSize);
            // Inclusive max is conservative when the halo ends exactly at a cell edge.
            const FWorldBuilderCellCoord Max = FCellInfo::GetCellCoord(PortalBounds.Max,IterativeCellSize);
            int32 OverlappingCells = 0;
            for (int64 Y=Min.Y;Y<=Max.Y;++Y)
                for (int64 X=Min.X;X<=Max.X;++X)
                    if (X>=First.X && X<End.X && Y>=First.Y && Y<End.Y)
                    {
                        PortalCells.Add(FWorldBuilderCellCoord(X,Y,0));
                        ++OverlappingCells;
                    }
            if (OverlappingCells==0)
            {
                UE_LOG(LogTemp,Error,TEXT("Portal %s is outside the navigation build bounds."),*Stone->AtlasRegionID.ToString());
                return false;
            }
        }
        if (Regions.Num()!=17 || PortalCells.IsEmpty())
        {
            UE_LOG(LogTemp,Error,TEXT("PortalsOnly requires all 17 loaded atlas portals; found %d."),Regions.Num());
            return false;
        }
        const int64 TotalCells=Count.X*Count.Y;
        UE_LOG(LogTemp,Display,TEXT("IC PortalsOnly navigation: %d portals, %d selected cells, %lld skipped cells, %.0f cm collision halo."),
            Regions.Num(),PortalCells.Num(),TotalCells-static_cast<int64>(PortalCells.Num()),Padding);
    }
    return true;
}

bool UICWorldPartitionNavigationBuilder::ShouldSkipCell(const FWorldBuilderCellCoord& CellCoord) const
{
    // Called by the engine before loading. Parent RunInternal/PostRun continue
    // unchanged and only replace nav chunks within the selected cell cores.
    return (bPortalsOnly || bTargetedCells) && !PortalCells.Contains(FWorldBuilderCellCoord(CellCoord.X,CellCoord.Y,0));
}
