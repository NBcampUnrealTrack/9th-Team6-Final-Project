// 중간 보스 행동 트리의 조건과 실행 작업을 정의합니다.
// 행동 트리가 맡은 판단과 실제 캐릭터의 공격 실행을 이어 줍니다.

#include "SemiBossBTNodes.h"
#include "SemiBossCharacter.h"
#include "FinalBossCharacter.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Character/Base/ICCharacterBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"

UBTDecorator_FinalBossAttackReady::UBTDecorator_FinalBossAttackReady()
{
    NodeName=TEXT("Attack ready? Reconsider while approaching");
    FlowAbortMode=EBTFlowAbortMode::LowerPriority;
    bNotifyTick=true;
}
bool UBTDecorator_FinalBossAttackReady::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory) const
{
    const AFinalBossCharacter* Boss=OwnerComp.GetAIOwner() ? Cast<AFinalBossCharacter>(OwnerComp.GetAIOwner()->GetPawn()) : nullptr;
    const UBlackboardComponent* BB=OwnerComp.GetBlackboardComponent();
    return Boss && BB && Boss->HasReadyAttackPattern(Cast<AActor>(BB->GetValueAsObject(TEXT("TargetActor"))));
}
void UBTDecorator_FinalBossAttackReady::TickNode(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory,float DeltaSeconds)
{
    if(CalculateRawConditionValue(OwnerComp,NodeMemory)) OwnerComp.RequestBranchEvaluation(*this);
}

UBTService_SemiBossTarget::UBTService_SemiBossTarget()
{
    NodeName=TEXT("Sense player and enforce home leash");
    Interval=0.2f;RandomDeviation=0.02f;bCreateNodeInstance=true;
    bNotifyTick=true;
}
void UBTService_SemiBossTarget::TickNode(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory,float DeltaSeconds)
{
    Super::TickNode(OwnerComp,NodeMemory,DeltaSeconds);
    AAIController* AI=OwnerComp.GetAIOwner();
    ASemiBossCharacter* Boss=AI ? Cast<ASemiBossCharacter>(AI->GetPawn()) : nullptr;
    UBlackboardComponent* BB=OwnerComp.GetBlackboardComponent();
    if (!Boss || Boss->IsDead() || !BB) return;
    const FVector Home=BB->GetValueAsVector(TEXT("HomeLocation"));
    const float HomeDistance=FVector::Dist2D(Boss->GetActorLocation(),Home);
    AActor* Target=Cast<AActor>(BB->GetValueAsObject(TEXT("TargetActor")));
    const bool bTargetOutsideLeash=IsValid(Target) && FVector::Dist2D(Target->GetActorLocation(),Home)>Boss->HomeLeashRadius;
    if (HomeDistance>Boss->HomeLeashRadius || bTargetOutsideLeash)
    {
        BB->ClearValue(TEXT("TargetActor"));BB->SetValueAsBool(TEXT("ReturningHome"),true);
        LastSeenAt=-100;
    }
    APawn* Player=UGameplayStatics::GetPlayerPawn(Boss,0);
    // Team6 GAS: a downed/dead player is not a valid boss target.
    if(const auto* ICPlayer=Cast<AICCharacterBase>(Player); ICPlayer && ICPlayer->GetICAbilitySystem() && !ICPlayer->GetICAbilitySystem()->IsAlive()) Player=nullptr;
    const double Now=Boss->GetWorld()->GetTimeSeconds();
    if (BB->GetValueAsBool(TEXT("ReturningHome")))
    {
        // 귀환 MoveTo가 실패하면(내비메시 없음 등) 귀환 완료 태스크가 실행되지 않아 플래그가 영원히 남는다.
        // 도착, 플레이어 재감지, 시간 초과 중 하나로 귀환 상태를 직접 정리한다.
        if (ReturningSince<0) ReturningSince=Now;
        const bool bArrived=HomeDistance<=200;
        const bool bPlayerBack=HomeDistance<=Boss->HomeLeashRadius && IsValid(Player) && FVector::Dist2D(Player->GetActorLocation(),Home)<=Boss->HomeLeashRadius &&
            FVector::Dist2D(Player->GetActorLocation(),Boss->GetActorLocation())<=Boss->AggroRadius && AI->LineOfSightTo(Player);
        const bool bTimedOut=Now-ReturningSince>8.0;
        if (!bArrived && !bPlayerBack && !bTimedOut) return;
        if (bTimedOut && !bArrived)
        {
            AI->StopMovement();
            Boss->TeleportTo(Home,Boss->GetActorRotation(),false,true);
            UE_LOG(LogTemp,Warning,TEXT("Boss return-home path failed; snapped to home %s"),*Home.ToString());
        }
        BB->SetValueAsBool(TEXT("ReturningHome"),false);ReturningSince=-1.0;
        if (!bPlayerBack) { BB->ClearValue(TEXT("TargetActor"));return; }
    }
    else ReturningSince=-1.0;
    if (IsValid(Player) && FVector::Dist2D(Player->GetActorLocation(),Home)<=Boss->HomeLeashRadius &&
        FVector::Dist2D(Player->GetActorLocation(),Boss->GetActorLocation())<=Boss->AggroRadius && AI->LineOfSightTo(Player))
    {
        BB->SetValueAsObject(TEXT("TargetActor"),Player);LastSeenAt=Now;
    }
    else if (!IsValid(Target) || Now-LastSeenAt>3.0)
    {
        BB->ClearValue(TEXT("TargetActor"));
        if (HomeDistance>150) BB->SetValueAsBool(TEXT("ReturningHome"),true);
    }
}

void UBTDecorator_SemiBossBlackboard::Configure(FName KeyName)
{
    BlackboardKey.SelectedKeyName=KeyName;
    OperationType=static_cast<uint8>(EBasicKeyOperation::Set);
#if WITH_EDITORONLY_DATA
    BasicOperation=EBasicKeyOperation::Set;
#endif
    NotifyObserver=EBTBlackboardRestart::ResultChange;
    FlowAbortMode=EBTFlowAbortMode::Both;
    NodeName=KeyName==TEXT("ReturningHome") ? TEXT("Returning home?") : TEXT("Has target?");
}
void UBTTask_SemiBossMoveTo::Configure(FName KeyName,float Radius)
{
    BlackboardKey.SelectedKeyName=KeyName;
    AcceptableRadius=Radius;
    bReachTestIncludesAgentRadius=false;bReachTestIncludesGoalRadius=false;
    bTrackMovingGoal=true;bObserveBlackboardValue=true;
    NodeName=KeyName==TEXT("HomeLocation") ? TEXT("Return to arena home") : TEXT("Approach player");
}

UBTTask_SemiBossAttack::UBTTask_SemiBossAttack()
{
    NodeName=TEXT("Select and execute ready attack pattern");
    bNotifyTick=true;bCreateNodeInstance=true;
}
EBTNodeResult::Type UBTTask_SemiBossAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory)
{
    bTriedCombatStep=false;
    ASemiBossCharacter* Boss=OwnerComp.GetAIOwner() ? Cast<ASemiBossCharacter>(OwnerComp.GetAIOwner()->GetPawn()) : nullptr;
    UBlackboardComponent* BB=OwnerComp.GetBlackboardComponent();
    AActor* Target=BB ? Cast<AActor>(BB->GetValueAsObject(TEXT("TargetActor"))) : nullptr;
    return Boss && Boss->TryStartAttackPattern(Target) ? EBTNodeResult::InProgress : EBTNodeResult::Failed;
}
void UBTTask_SemiBossAttack::TickTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory,float DeltaSeconds)
{
    ASemiBossCharacter* Boss=OwnerComp.GetAIOwner() ? Cast<ASemiBossCharacter>(OwnerComp.GetAIOwner()->GetPawn()) : nullptr;
    if (!Boss || Boss->IsDead()) FinishLatentTask(OwnerComp,EBTNodeResult::Failed);
    else if (!Boss->IsAttackPatternActive())
    {
        AFinalBossCharacter* FinalBoss=Cast<AFinalBossCharacter>(Boss);
        if(FinalBoss)
        {
            if(FinalBoss->IsCombatRepositioning()) return;
            if(!bTriedCombatStep)
            {
                bTriedCombatStep=true;
                UBlackboardComponent* BB=OwnerComp.GetBlackboardComponent();
                if(FinalBoss->TryStartCombatReposition(BB ? Cast<AActor>(BB->GetValueAsObject(TEXT("TargetActor"))) : nullptr)) return;
            }
        }
        FinishLatentTask(OwnerComp,EBTNodeResult::Succeeded);
    }
}
EBTNodeResult::Type UBTTask_SemiBossAttack::AbortTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory)
{
    if (ASemiBossCharacter* Boss=OwnerComp.GetAIOwner() ? Cast<ASemiBossCharacter>(OwnerComp.GetAIOwner()->GetPawn()) : nullptr) Boss->CancelAttackPattern();
    return EBTNodeResult::Aborted;
}
UBTTask_SemiBossReturnComplete::UBTTask_SemiBossReturnComplete()
{
    NodeName=TEXT("Clear combat target after returning home");
}
EBTNodeResult::Type UBTTask_SemiBossReturnComplete::ExecuteTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory)
{
    UBlackboardComponent* BB=OwnerComp.GetBlackboardComponent();
    if (!BB) return EBTNodeResult::Failed;
    BB->ClearValue(TEXT("TargetActor"));BB->SetValueAsBool(TEXT("ReturningHome"),false);
    return EBTNodeResult::Succeeded;
}
