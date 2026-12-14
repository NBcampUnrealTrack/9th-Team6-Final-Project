// 월드 지도에서 보이거나 가려지는 부분을 표현하는 마스크입니다.
// 맵 이미지에 탐색 상태나 지도 표시 범위를 합성하는 데 쓰입니다.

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
