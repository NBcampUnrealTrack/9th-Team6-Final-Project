#include "SemiBossAIController.h"
#include "SemiBossCharacter.h"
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
    }
    else UE_LOG(LogTemp,Error,TEXT("Semi boss requires BT_SemiBoss and its blackboard asset"));
}
void ASemiBossAIController::OnUnPossess()
{
    if (ASemiBossCharacter* Boss=Cast<ASemiBossCharacter>(GetPawn())) Boss->CancelAttackPattern();
    if (GetBrainComponent()) GetBrainComponent()->StopLogic(TEXT("Unpossessed"));
    Super::OnUnPossess();
}
