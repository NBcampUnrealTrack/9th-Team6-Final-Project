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


