// 몬스터 공격 패턴을 행동 트리의 작업에 연결합니다.
// 패턴 실행이 시작되고 끝났는지 알려 다음 AI 판단이 진행되도록 합니다.

#include "Enemy/Patterns/ICPatternBT.h"

#include "AI/ICAIController.h"
#include "AI/ICMonsterBTNodes.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Character/Base/ICCharacterBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Combat/ICMonsterRows.h"
#include "Debug/ICLog.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Enemy/Patterns/ICPatternEnemy.h"
#include "Engine/GameInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"

void UBTService_ICPatternState::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    auto* AI = Cast<AICAIController>(OwnerComp.GetAIOwner());
    auto* Enemy = AI ? Cast<AICPatternEnemy>(AI->GetPawn()) : nullptr;
    auto* BB = OwnerComp.GetBlackboardComponent();
    if (Enemy && BB && Enemy->IsHeavyAttackCommitted())
    {
        auto* Committed = Enemy->GetCommittedTarget();
        if (IsValid(Committed) && Committed->GetICAbilitySystem() && Committed->GetICAbilitySystem()->IsAlive())
        {
            if (Enemy->IsOutsidePursuitArea(Committed->GetActorLocation())
                || Enemy->IsOutsidePursuitArea(Enemy->GetActorLocation()))
            {
                Enemy->BeginReturn();
            }
            else
            {
                UBTService::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
                BB->SetValueAsObject(TEXT("TargetActor"), Committed);
                BB->SetValueAsBool(TEXT("IsInAttackRange"), true);
                BB->SetValueAsBool(TEXT("IsReturning"), false);
                AI->SetMonsterBehaviorTarget(Committed);
                return;
            }
        }
    }
    // 공통 서비스가 패턴 몬스터의 가상 함수로 전투 중 확장된 추적 범위를 확인한다.
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
}

EBTNodeResult::Type UBTTask_ICPatternAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory)
{
 auto* AI=Cast<AICAIController>(OwnerComp.GetAIOwner());
 auto* Enemy=AI?Cast<AICPatternEnemy>(AI->GetPawn()):nullptr;
 auto* BB=OwnerComp.GetBlackboardComponent();
 auto* Target=BB?Cast<AICCharacterBase>(BB->GetValueAsObject(TEXT("TargetActor"))):nullptr;
 auto* ASC=Enemy?Enemy->GetICAbilitySystem():nullptr;
 if(Enemy&&ASC&&Target)
 {
  // 사망·복귀 중에는 일반 공격으로 넘어가지 않는다. 경직은 일시적인 대기이므로 공격 간격을 소비하지 않는다.
  const auto* TargetASC = Target->GetICAbilitySystem();
  if (!ASC->IsAlive() || !TargetASC || !TargetASC->IsAlive() || Enemy->IsReturning()
      || Enemy->IsOutsidePursuitArea(Target->GetActorLocation())
      || ASC->HasMatchingGameplayTag(ICTags::Returning)) return EBTNodeResult::Failed;
  if(!Enemy->IsHeavyAttackCommitted() && !AI->LineOfSightTo(Target)) return EBTNodeResult::Failed;
  if(ASC->PlaySecond()<AI->GetMonsterActionReadyAt()) return EBTNodeResult::InProgress;
  if(Enemy->TryAttackPattern(Target))
  {
   if(Enemy->IsPatternActive()||ASC->GetActionID().IsValid()||ASC->HasMatchingGameplayTag(ICTags::Staggered))
       return EBTNodeResult::InProgress;
   AI->SetMonsterActionReadyAt(ASC->PlaySecond()+FMath::Max(.25,Enemy->GetMonsterDefinition().AttackIntervalPlaySeconds));
   return EBTNodeResult::Succeeded;
  }
  if (ASC->HasMatchingGameplayTag(ICTags::Staggered)) return EBTNodeResult::InProgress;
 }
 return Super::ExecuteTask(OwnerComp,NodeMemory);
}
void UBTTask_ICPatternAttack::TickTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory,float DeltaSeconds)
{
 const auto Result=ExecuteTask(OwnerComp,NodeMemory);
 if(Result!=EBTNodeResult::InProgress) FinishLatentTask(OwnerComp,Result);
}

EBTNodeResult::Type UBTTask_ICPatternAttack::AbortTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory)
{
 if(auto* AI=OwnerComp.GetAIOwner()) if(auto* Enemy=Cast<AICPatternEnemy>(AI->GetPawn())) Enemy->CancelPatternWindup();
 return Super::AbortTask(OwnerComp,NodeMemory);
}

