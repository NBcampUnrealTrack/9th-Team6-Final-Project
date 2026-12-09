#pragma once
#include "CoreMinimal.h"
class UWidgetTree;
class UButton;

namespace ICGameplayLayout
{
    // Shared by the editor asset authoring tool and native widget fallbacks.
    bool Build(UWidgetTree* Tree, FName Kind);
    UButton* CreateGiftPageArrow(UWidgetTree* Tree,FName Name,bool bNext);
    bool EnsureGiftReceipt(UWidgetTree* Tree);
    bool EnsureGameClock(UWidgetTree* Tree);
    bool EnsureAdventureHUD(UWidgetTree* Tree);
}
