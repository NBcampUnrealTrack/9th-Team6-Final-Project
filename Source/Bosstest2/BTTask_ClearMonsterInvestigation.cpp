// 몬스터가 대상 조사 상태를 끝내도록 행동 트리에서 호출합니다.
// 조사 중 기억한 대상이나 지점을 정리해 다른 행동으로 넘어갈 수 있게 합니다.

#include "BTTask_ClearMonsterInvestigation.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "OrdinaryMonsterAIController.h"

UBTTask_ClearMonsterInvestigation::UBTTask_ClearMonsterInvestigation()
{
    NodeName = TEXT("Clear Investigation Location");
}

EBTNodeResult::Type UBTTask_ClearMonsterInvestigation::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
    {
        Blackboard->SetValueAsBool(OrdinaryMonsterBB::HasLastKnownLocation(), false);
        Blackboard->ClearValue(OrdinaryMonsterBB::LastKnownLocation());
    }
    return EBTNodeResult::Succeeded;
}


