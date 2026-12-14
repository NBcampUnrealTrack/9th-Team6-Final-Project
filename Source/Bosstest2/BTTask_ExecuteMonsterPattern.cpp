// 행동 트리가 선택한 몬스터 패턴을 실제로 실행합니다.
// 시작된 공격의 성공·실패 여부를 트리에 되돌려 다음 행동이 이어지도록 합니다.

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



