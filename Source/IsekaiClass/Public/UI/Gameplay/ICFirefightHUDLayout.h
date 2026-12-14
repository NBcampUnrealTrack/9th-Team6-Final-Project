// 전투 HUD에 필요한 위젯 배치와 표시 영역을 구성합니다.
// 전투 정보가 화면에서 서로 겹치지 않도록 공통 배치값을 정합니다.

#pragma once
#include "CoreMinimal.h"
class UWidgetTree;
class UCanvasPanel;
struct FSlateBrush;
namespace ICFirefightHUDLayout
{
    inline const FVector2D PlayerStatusSize(544, 224);
    inline const FVector2D CompanionStatusSize(453, 152);
    FSlateBrush WatercolorBrush(const TCHAR* Asset, FBox2D Region = FBox2D(ForceInit));
    bool Status(UWidgetTree* Tree, bool Player, bool Alternate = false);
    bool PlaceStatusCards(UWidgetTree* Tree);
    bool ConfigureMenuHint(UWidgetTree* Tree);
    bool QuickSlot(UWidgetTree* Tree);
    bool QuickSlots(UWidgetTree* Tree);
    void Target(UWidgetTree* Tree, UCanvasPanel* HUD);
}
