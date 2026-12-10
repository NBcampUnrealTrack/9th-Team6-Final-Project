#pragma once
#include "CoreMinimal.h"
class UWidgetTree;
class UButton;
class UCanvasPanel;

namespace ICGameplayLayout
{
    // Shared by the editor asset authoring tool and native widget fallbacks.
    bool Build(UWidgetTree* Tree, FName Kind);
    UButton* CreateGiftPageArrow(UWidgetTree* Tree,FName Name,bool bNext);
    bool EnsureGiftReceipt(UWidgetTree* Tree);
    bool EnsureGameClock(UWidgetTree* Tree);
    bool EnsureAdventureHUD(UWidgetTree* Tree);
    bool EnsureGameplayNotice(UWidgetTree* Tree);
    UButton* AddMenuClose(UWidgetTree& Tree, UCanvasPanel& Canvas, FName Name);
    bool StyleSharedMenu(UWidgetTree& Tree);
    bool UpdateSharedMenuLayout(UWidgetTree& Tree);
}
