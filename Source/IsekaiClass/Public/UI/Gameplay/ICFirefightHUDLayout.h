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
