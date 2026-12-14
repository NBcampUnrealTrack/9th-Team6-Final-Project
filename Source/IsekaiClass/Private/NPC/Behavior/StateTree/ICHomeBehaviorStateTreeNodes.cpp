// NPC가 집에서 하는 행동을 상태 트리에서 실행하는 작업입니다.
// 집 위치와 NPC 상태에 따라 필요한 행동을 시작하고 성공·실패를 트리에 돌려줍니다.

#include "NPC/Behavior/StateTree/ICHomeBehaviorStateTreeNodes.h"

#include "AI/ICAIController.h"
#include "NPC/Behavior/ICNPCHomeBehaviorComponent.h"
#include "NPC/Character/ICNPCBase.h"
#include "StateTreeExecutionContext.h"
#include "AIController.h"

namespace ICHomeBehaviorNodes
{
    static UICNPCHomeBehaviorComponent* GetBehavior(const AAIController* AI)
    {
        const AICNPCBase* NPC = AI ? Cast<AICNPCBase>(AI->GetPawn()) : nullptr;
        return NPC ? NPC->GetHomeBehavior() : nullptr;
    }

    static AICAIController* GetICController(AAIController* AI)
    {
        return Cast<AICAIController>(AI);
    }
}

bool FICSTCondition_HomeBehaviorCanRun::TestCondition(FStateTreeExecutionContext& Context) const
{
    const FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICNPCHomeBehaviorComponent* Behavior = ICHomeBehaviorNodes::GetBehavior(Data.AIController);
    const bool bResult = Behavior && Behavior->CanRunHomeBehavior();
    return bResult != bInvert;
}

FICSTTask_HomeBehavior::FICSTTask_HomeBehavior()
{
    bShouldStateChangeOnReselect = false;
}

EStateTreeRunStatus FICSTTask_HomeBehavior::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICNPCHomeBehaviorComponent* Behavior = ICHomeBehaviorNodes::GetBehavior(Data.AIController);
    AICAIController* Controller = ICHomeBehaviorNodes::GetICController(Data.AIController);
    return Behavior && Controller && Behavior->TickBehavior(*Controller)
        ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FICSTTask_HomeBehavior::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICNPCHomeBehaviorComponent* Behavior = ICHomeBehaviorNodes::GetBehavior(Data.AIController);
    AICAIController* Controller = ICHomeBehaviorNodes::GetICController(Data.AIController);
    if (Behavior && Behavior->ConsumeHomeObjectRetryRequest()) return EStateTreeRunStatus::Succeeded;
    return Behavior && Controller && Behavior->TickBehavior(*Controller)
        ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

void FICSTTask_HomeBehavior::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    if (UICNPCHomeBehaviorComponent* Behavior = ICHomeBehaviorNodes::GetBehavior(Data.AIController))
        Behavior->StopBehavior(ICHomeBehaviorNodes::GetICController(Data.AIController));
}

FICSTTask_HomeObjectUseTimer::FICSTTask_HomeObjectUseTimer()
{
    bShouldStateChangeOnReselect = false;
}

EStateTreeRunStatus FICSTTask_HomeObjectUseTimer::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    if (UICNPCHomeBehaviorComponent* Behavior = ICHomeBehaviorNodes::GetBehavior(Data.AIController))
        Behavior->BeginHomeObjectUse();
    return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FICSTTask_HomeObjectUseTimer::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    if (UICNPCHomeBehaviorComponent* Behavior = ICHomeBehaviorNodes::GetBehavior(Data.AIController))
        if (Behavior->IsHomeObjectUseActive() && Behavior->IsHomeObjectUseFinished()) return EStateTreeRunStatus::Succeeded;
    return EStateTreeRunStatus::Running;
}

void FICSTTask_HomeObjectUseTimer::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    if (UICNPCHomeBehaviorComponent* Behavior = ICHomeBehaviorNodes::GetBehavior(Data.AIController))
        Behavior->EndHomeObjectUse();
}
