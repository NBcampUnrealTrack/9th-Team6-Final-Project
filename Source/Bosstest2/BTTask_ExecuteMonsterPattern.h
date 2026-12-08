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


