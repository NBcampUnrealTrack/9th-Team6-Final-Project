// 화면들이 함께 쓰는 색상과 스타일을 관리합니다.
// 가방, 대화, 설정 등에 같은 시각 규칙을 적용하는 데 쓰입니다.

#pragma once
#include "CoreMinimal.h"
class UWidget;
class UWidgetTree;
class UButton;
class UTexture2D;
struct FSlateBrush;
struct FButtonStyle;
namespace ICUITheme
{
    ISEKAICLASS_API void Apply(UWidgetTree* Tree);
    ISEKAICLASS_API void SetSelected(UButton* Button,bool Selected);
    ISEKAICLASS_API FSlateBrush PanelBrush();
    FSlateBrush MenuPaperBrush();
    void PaintWatercolorButton(UButton& Button, bool bPrimary = false);
    FSlateBrush WatercolorWash(bool bDeep = false);
    FButtonStyle WashButtonStyle(bool bPrimary = false);
    void PaintWashButton(UButton& Button, bool bPrimary = false);
    void UpdateFocus(UWidget* Root);
}
