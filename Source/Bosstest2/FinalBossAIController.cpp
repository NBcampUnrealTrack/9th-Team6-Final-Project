// 최종 보스의 대상 선택과 패턴 판단을 담당합니다.
// 보스의 전투 단계와 현재 상태에 맞는 행동을 선택해 실행시킵니다.

#include "FinalBossAIController.h"
#include "BehaviorTree/BehaviorTree.h"

AFinalBossAIController::AFinalBossAIController()
{
    BehaviorTreeAsset=TSoftObjectPtr<UBehaviorTree>(FSoftObjectPath(TEXT("/Game/BossTest/AI/BT_FinalBoss.BT_FinalBoss")));
}
