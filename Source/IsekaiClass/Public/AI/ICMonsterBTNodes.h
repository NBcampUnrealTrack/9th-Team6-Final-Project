// 몬스터의 행동 트리에서 부르는 조건과 행동을 구현합니다.
// 행동 트리는 몬스터가 지금 이동할지, 대상을 조사할지, 스킬을 쓸지 차례로 판단하는 흐름입니다.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "ICMonsterBTNodes.generated.h"

UCLASS()
class ISEKAICLASS_API UBTService_ICMonsterState : public UBTService
{
    GENERATED_BODY()
public:
    UBTService_ICMonsterState();
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};

UCLASS()
class ISEKAICLASS_API UBTTask_ICMonsterPickWanderLocation : public UBTTaskNode
{
    GENERATED_BODY()
public:
    UBTTask_ICMonsterPickWanderLocation();
    virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector HomeLocationKey;

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector WanderLocationKey;

    UPROPERTY(EditAnywhere, Category = "Wander", meta = (ClampMin = "0.0"))
    float WanderRadius = 800.0f;

    UPROPERTY(EditAnywhere, Category = "Wander", meta = (ClampMin = "0.0", Units = "cm"))
    float WanderRadiusVariationCm = 300.0f;
};

UCLASS()
class ISEKAICLASS_API UBTTask_ICMonsterBeginReturn : public UBTTaskNode
{
    GENERATED_BODY()
public:
    UBTTask_ICMonsterBeginReturn();
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};

UCLASS()
class ISEKAICLASS_API UBTTask_ICMonsterFinishReturn : public UBTTaskNode
{
    GENERATED_BODY()
public:
    UBTTask_ICMonsterFinishReturn();
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};

UCLASS()
class ISEKAICLASS_API UBTTask_ICMonsterFinishInvestigation : public UBTTaskNode
{
    GENERATED_BODY()
public:
    UBTTask_ICMonsterFinishInvestigation();
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
    virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};

UCLASS()
class ISEKAICLASS_API UBTTask_ICMonsterAttack : public UBTTaskNode
{
    GENERATED_BODY()
public:
    UBTTask_ICMonsterAttack();
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
    virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
private:
    EBTNodeResult::Type PerformAttack(UBehaviorTreeComponent& OwnerComp) const;
};
