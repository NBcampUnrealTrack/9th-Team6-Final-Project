// 미니맵에서 이미지, 표식, 안내 경로를 그리는 보조 코드입니다.
// 월드 위치를 미니맵 안의 화면 좌표로 투영할 때 쓰입니다.

#pragma once

#include "CoreMinimal.h"

struct FGeometry;
class FSlateWindowElementList;
struct FSlateBrush;
class FWidgetStyle;
struct FICMinimapView;

namespace ICMinimapPaint
{
    int32 Draw(const FGeometry& Geometry, FSlateWindowElementList& Elements, int32 Layer,
        const FWidgetStyle& Style, const FSlateBrush& MapBrush, const FICMinimapView& View);
}
