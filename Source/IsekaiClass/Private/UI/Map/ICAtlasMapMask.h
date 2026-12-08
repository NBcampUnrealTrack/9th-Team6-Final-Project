#pragma once

#include "CoreMinimal.h"
#include "World/ICAtlasCatalog.h"

namespace ICAtlasMapMask
{
    inline const FVector2D ArtSize(1536, 1024);
    constexpr int32 Step = 8;
    constexpr int32 Width = 193;
    constexpr int32 Height = 129;

    FBox2D Bounds(const TArray<FVector2D>& Points);
    double SignedDistance(FVector2D Point, const TArray<FVector2D>& Polygon);
    TArray<uint8> Fog(const TArray<FICAtlasRegionRow>& Regions, const TSet<FName>& Known);
    TArray<uint8> Hover(const FICAtlasRegionRow& Region);
}
