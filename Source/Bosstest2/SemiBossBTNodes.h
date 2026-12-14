// 중간 보스 행동 트리의 조건과 실행 작업을 정의합니다.
// 행동 트리가 맡은 판단과 실제 캐릭터의 공격 실행을 이어 줍니다.

#pragma once
#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BehaviorTree/BTDecorator.h"
#include "BehaviorTree/Decorators/BTDecorator_Blackboard.h"
#include "BehaviorTree/Tasks/BTTask_MoveTo.h"
#include "SemiBossBTNodes.generated.h"

UCLASS()
class BOSSTEST2_API UBTDecorator_FinalBossAttackReady : public UBTDecorator
{
    GENERATED_BODY()
public:
    UBTDecorator_FinalBossAttackReady();
protected:
    virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory) const override;
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory,float DeltaSeconds) override;
};

UCLASS()
class BOSSTEST2_API UBTService_SemiBossTarget : public UBTService
{
    GENERATED_BODY()
public:
    UBTService_SemiBossTarget();
protected:
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory,float DeltaSeconds) override;
private:
    double LastSeenAt = -100.0;
    double ReturningSince = -1.0;
};

UCLASS()
class BOSSTEST2_API UBTDecorator_SemiBossBlackboard : public UBTDecorator_Blackboard
{
    GENERATED_BODY()
public:
    void Configure(FName KeyName);
};

UCLASS()
class BOSSTEST2_API UBTTask_SemiBossMoveTo : public UBTTask_MoveTo
{
    GENERATED_BODY()
public:
    void Configure(FName KeyName,float Radius);
};

UCLASS()
class BOSSTEST2_API UBTTask_SemiBossAttack : public UBTTaskNode
{
    GENERATED_BODY()
public:
    UBTTask_SemiBossAttack();
protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory) override;
    virtual void TickTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory,float DeltaSeconds) override;
    virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory) override;
private:
    bool bTriedCombatStep=false;
};

UCLASS()
class BOSSTEST2_API UBTTask_SemiBossReturnComplete : public UBTTaskNode
{
    GENERATED_BODY()
public:
    UBTTask_SemiBossReturnComplete();
protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory) override;
};
