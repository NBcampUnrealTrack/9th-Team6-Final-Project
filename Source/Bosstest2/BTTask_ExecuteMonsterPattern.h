// 행동 트리가 선택한 몬스터 패턴을 실제로 실행합니다.
// 시작된 공격의 성공·실패 여부를 트리에 되돌려 다음 행동이 이어지도록 합니다.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_ExecuteMonsterPattern.generated.h"

UCLASS()
class BOSSTEST2_API UBTTask_ExecuteMonsterPattern : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UBTTask_ExecuteMonsterPattern();
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
    virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
    virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};


