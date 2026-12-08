#include "BTTask_ExecuteMonsterPattern.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "OrdinaryMonsterAIController.h"
#include "OrdinaryMonsterCharacter.h"

UBTTask_ExecuteMonsterPattern::UBTTask_ExecuteMonsterPattern()
{
    NodeName = TEXT("Choose and Execute Monster Pattern");
    bNotifyTick = true;
}

EBTNodeResult::Type UBTTask_ExecuteMonsterPattern::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AOrdinaryMonsterCharacter* Monster = Cast<AOrdinaryMonsterCharacter>(OwnerComp.GetAIOwner()->GetPawn());
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    AActor* Target = Blackboard ? Cast<AActor>(Blackboard->GetValueAsObject(OrdinaryMonsterBB::TargetActor())) : nullptr;
    if (!Monster || !Target || !Monster->TryStartAttackPattern(Target))
    {
        return EBTNodeResult::Failed;
    }
    return EBTNodeResult::InProgress;
}

void UBTTask_ExecuteMonsterPattern::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    const AOrdinaryMonsterCharacter* Monster = Cast<AOrdinaryMonsterCharacter>(OwnerComp.GetAIOwner()->GetPawn());
    if (!Monster || !Monster->IsAttackPatternActive())
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
    }
}

EBTNodeResult::Type UBTTask_ExecuteMonsterPattern::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    if (AOrdinaryMonsterCharacter* Monster = Cast<AOrdinaryMonsterCharacter>(OwnerComp.GetAIOwner()->GetPawn()))
    {
        Monster->CancelAttackPattern();
    }
    return EBTNodeResult::Aborted;
}



