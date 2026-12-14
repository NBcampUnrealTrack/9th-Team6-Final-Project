// 전투 기능을 빠르게 확인할 수 있는 테스트용 적입니다.
// 실제 월드 몬스터 배치에 의존하지 않고 피격과 전투 조건을 확인할 대상이 됩니다.

#pragma once
#include "Enemy/Character/ICEnemyBase.h"
#include "ICCombatTestEnemy.generated.h"

/** Visible target for the test map; combat and detection use the normal enemy AI. */
UCLASS()
class ISEKAICLASS_API AICCombatTestEnemy : public AICEnemyBase
{
    GENERATED_BODY()
public:
    AICCombatTestEnemy();
};
