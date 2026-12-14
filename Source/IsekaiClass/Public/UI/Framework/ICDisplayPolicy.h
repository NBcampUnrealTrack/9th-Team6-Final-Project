// 창 크기를 기준으로 게임 내용이 그려질 사각형 영역을 계산합니다.
// 화면 비율을 적용하고 나머지 영역은 여백이 되도록 실제 그릴 위치를 구합니다.

#pragma once
#include "CoreMinimal.h"

namespace ICDisplayPolicy
{
    inline constexpr float DesignWidth = 1920.f;
    inline constexpr float DesignHeight = 1080.f;
    inline constexpr float AspectRatio = DesignWidth / DesignHeight;
    ISEKAICLASS_API FIntRect ContentRect(FIntPoint ViewportSize);
}

