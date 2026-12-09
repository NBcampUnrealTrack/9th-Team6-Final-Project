#pragma once

#include "CoreMinimal.h"

class AICEnemyBase;
class UWidgetTree;

namespace ICMonsterHUDLayout
{
    constexpr int32 OverheadWidth = 180;
    constexpr int32 OverheadHeight = 78;

    void BuildOverhead(UWidgetTree& Tree);
    bool BuildBoss(UWidgetTree& Tree);
    void BuildStatusRow(UWidgetTree& Tree);
    FText ResolveName(const AICEnemyBase& Enemy);
}
