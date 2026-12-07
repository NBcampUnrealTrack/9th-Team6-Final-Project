#include "FinalBossAIController.h"
#include "BehaviorTree/BehaviorTree.h"

AFinalBossAIController::AFinalBossAIController()
{
    BehaviorTreeAsset=TSoftObjectPtr<UBehaviorTree>(FSoftObjectPath(TEXT("/Game/BossTest/AI/BT_FinalBoss.BT_FinalBoss")));
}
