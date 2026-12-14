// 몬스터가 대상 조사 상태를 끝내도록 행동 트리에서 호출합니다.
// 조사 중 기억한 대상이나 지점을 정리해 다른 행동으로 넘어갈 수 있게 합니다.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_ClearMonsterInvestigation.generated.h"

UCLASS()
class BOSSTEST2_API UBTTask_ClearMonsterInvestigation : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UBTTask_ClearMonsterInvestigation();
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};


