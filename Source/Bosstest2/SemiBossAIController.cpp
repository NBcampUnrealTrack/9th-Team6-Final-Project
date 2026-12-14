// 중간 보스의 표적과 다음 행동을 선택하는 AI입니다.
// 사용 가능한 패턴과 전투 거리·재사용 상태를 살펴 공격을 정합니다.

#include "SemiBossAIController.h"
#include "SemiBossCharacter.h"
#include "FinalBossCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"

ASemiBossAIController::ASemiBossAIController()
{
    BehaviorTreeAsset=TSoftObjectPtr<UBehaviorTree>(FSoftObjectPath(TEXT("/Game/BossTest/AI/BT_SemiBoss.BT_SemiBoss")));
}
void ASemiBossAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    UBehaviorTree* Tree=BehaviorTreeAsset.LoadSynchronous();
    UBlackboardComponent* BB=nullptr;
    if (Tree && Tree->BlackboardAsset && UseBlackboard(Tree->BlackboardAsset,BB))
    {
        BB->SetValueAsVector(TEXT("HomeLocation"),InPawn->GetActorLocation());
        BB->SetValueAsBool(TEXT("ReturningHome"),false);
        RunBehaviorTree(Tree);
        if(auto* Boss=Cast<AFinalBossCharacter>(InPawn);Boss && Boss->IsWaitingForRoomReveal())
        {
            StopMovement();
            if(GetBrainComponent()) GetBrainComponent()->StopLogic(TEXT("Waiting for room entrance reveal"));
            Boss->GetCharacterMovement()->DisableMovement();
        }
    }
    else UE_LOG(LogTemp,Error,TEXT("Semi boss requires BT_SemiBoss and its blackboard asset"));
}
void ASemiBossAIController::OnUnPossess()
{
    if (ASemiBossCharacter* Boss=Cast<ASemiBossCharacter>(GetPawn())) Boss->CancelAttackPattern();
    if (GetBrainComponent()) GetBrainComponent()->StopLogic(TEXT("Unpossessed"));
    Super::OnUnPossess();
}
