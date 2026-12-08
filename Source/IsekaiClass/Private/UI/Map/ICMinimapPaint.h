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
