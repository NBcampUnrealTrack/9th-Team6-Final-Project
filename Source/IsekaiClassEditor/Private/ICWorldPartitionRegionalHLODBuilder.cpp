#include "ICWorldPartitionRegionalHLODBuilder.h"

#include "Engine/World.h"
#include "WorldPartition/HLOD/HLODCreationFilter.h"

bool UICWorldPartitionRegionalHLODBuilder::PreWorldInitialization(UWorld* InWorld, FPackageSourceControlHelper& PackageHelper)
{
    double MinX = 0., MinY = 0., MaxX = 0., MaxY = 0.;
    if (!InWorld || !InWorld->IsPartitionedWorld() || HasParam(TEXT("DeleteHLODs")) ||
        !GetParamValue(TEXT("MinX="), MinX) || !GetParamValue(TEXT("MinY="), MinY) ||
        !GetParamValue(TEXT("MaxX="), MaxX) || !GetParamValue(TEXT("MaxY="), MaxY) ||
        !(MinX < MaxX && MinY < MaxY))
    {
        UE_LOG(LogTemp, Error, TEXT("Regional HLOD requires a World Partition map and MinX/MinY/MaxX/MaxY in cm."));
        return false;
    }
    // 원경 대체 모델 생성 범위만 제한합니다. 필드 액터나 퀘스트·포탈 배치는 옮기지 않습니다.
    const FBox Region(FVector(MinX, MinY, -WORLD_MAX), FVector(MaxX, MaxY, WORLD_MAX));
    TArray<TSharedPtr<IHLODCreationFilter>> RegionFilters;
    RegionFilters.Add(MakeShared<FHLODCreationVolumeFilter>(TArray<FBox>{Region}));
    SetFilters(RegionFilters);
    UE_LOG(LogTemp, Display, TEXT("IC regional HLOD bounds: %s"), *Region.ToString());
    return Super::PreWorldInitialization(InWorld, PackageHelper);
}
