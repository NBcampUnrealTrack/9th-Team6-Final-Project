// 몬스터 공격 패턴을 행동 트리의 작업에 연결합니다.
// 패턴 실행이 시작되고 끝났는지 알려 다음 AI 판단이 진행되도록 합니다.

#pragma once
#include "CoreMinimal.h"
#include "AI/ICMonsterBTNodes.h"
#include "ICPatternBT.generated.h"
UCLASS()
class UBTTask_ICPatternAttack : public UBTTask_ICMonsterAttack
{
 GENERATED_BODY()
public:
 virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory) override;
 virtual void TickTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory,float DeltaSeconds) override;
 virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory) override;
};
UCLASS()
class UBTService_ICPatternState : public UBTService_ICMonsterState
{
 GENERATED_BODY()
public:
 virtual void TickNode(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory,float DeltaSeconds) override;
};

