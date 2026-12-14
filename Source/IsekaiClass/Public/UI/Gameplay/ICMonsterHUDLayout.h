// 몬스터 이름과 체력처럼 표적 정보를 화면에 배치합니다.
// 전투 중 어떤 요소를 어디에 보여 줄지 결정하는 화면 구성 코드입니다.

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
