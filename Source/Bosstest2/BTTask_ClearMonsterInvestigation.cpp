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


