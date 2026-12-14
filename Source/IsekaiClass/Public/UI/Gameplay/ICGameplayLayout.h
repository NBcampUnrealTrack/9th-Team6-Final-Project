// 플레이 화면에서 HUD 요소를 배치합니다.
// 퀘스트, 대상 정보 등 실제 수치가 표시될 공간을 구성하고 공통 화면 정책을 적용합니다.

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
