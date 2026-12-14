// 일반 몬스터의 전투 대상을 정하고 패턴을 요청합니다.
// 대상 거리와 몬스터 상태에 맞춰 다음 행동을 선택합니다.

#include "OrdinaryMonsterAIController.h"
#include "OrdinaryMonsterCharacter.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"
#include "TimerManager.h"

AOrdinaryMonsterAIController::AOrdinaryMonsterAIController()
{
    PrimaryActorTick.bCanEverTick = true;

    MonsterPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerception"));
    SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
    SightConfig->SightRadius = 1400.0f;
    SightConfig->LoseSightRadius = 1800.0f;
    SightConfig->PeripheralVisionAngleDegrees = 65.0f;
    SightConfig->SetMaxAge(TargetMemorySeconds);
    SightConfig->DetectionByAffiliation.bDetectEnemies = true;
    SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
    SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

    HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
    HearingConfig->HearingRange = 1200.0f;
    HearingConfig->SetMaxAge(TargetMemorySeconds);
    HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
    HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
    HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;

    MonsterPerception->ConfigureSense(*SightConfig);
    MonsterPerception->ConfigureSense(*HearingConfig);
    MonsterPerception->SetDominantSense(SightConfig->GetSenseImplementation());
    MonsterPerception->OnTargetPerceptionUpdated.AddDynamic(this, &AOrdinaryMonsterAIController::OnTargetPerceptionUpdated);
}

void AOrdinaryMonsterAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    HomeLocation = InPawn ? InPawn->GetActorLocation() : FVector::ZeroVector;
    CurrentTarget.Reset();

    if (!BehaviorTreeAsset || !BehaviorTreeAsset->BlackboardAsset)
    {
        return;
    }

    UBlackboardComponent* BlackboardComponent = Blackboard.Get();
    if (UseBlackboard(BehaviorTreeAsset->BlackboardAsset, BlackboardComponent))
    {
        Blackboard = BlackboardComponent;
        BlackboardComponent->SetValueAsVector(OrdinaryMonsterBB::HomeLocation(), HomeLocation);
        BlackboardComponent->SetValueAsBool(OrdinaryMonsterBB::ShouldReturnHome(), false);
        BlackboardComponent->SetValueAsBool(OrdinaryMonsterBB::HasLastKnownLocation(), false);
        RunBehaviorTree(BehaviorTreeAsset);
    }
}

void AOrdinaryMonsterAIController::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    APawn* ControlledPawn = GetPawn();
    AOrdinaryMonsterCharacter* Monster = Cast<AOrdinaryMonsterCharacter>(ControlledPawn);
    if (!ControlledPawn || !Monster)
    {
        return;
    }

    const float DistanceFromHome = FVector::Dist2D(ControlledPawn->GetActorLocation(), HomeLocation);
    const float LeashRadius = Monster->HomeLeashRadius;
    const bool bPreviouslyReturning = Blackboard && Blackboard->GetValueAsBool(OrdinaryMonsterBB::ShouldReturnHome());
    const bool bShouldReturnHome = bPreviouslyReturning ? DistanceFromHome > LeashRadius * 0.85f : DistanceFromHome > LeashRadius;
    if (Blackboard)
    {
        Blackboard->SetValueAsBool(OrdinaryMonsterBB::ShouldReturnHome(), bShouldReturnHome);
    }

    if (bShouldReturnHome)
    {
        CurrentTarget.Reset();
        if (Blackboard)
        {
            Blackboard->ClearValue(OrdinaryMonsterBB::TargetActor());
            Blackboard->SetValueAsBool(OrdinaryMonsterBB::HasLastKnownLocation(), false);
        }
        GetWorldTimerManager().ClearTimer(MemoryTimerHandle);
    }

    AActor* Target = CurrentTarget.Get();
    if (!IsValid(Target) && Blackboard)
    {
        Target = Cast<AActor>(Blackboard->GetValueAsObject(OrdinaryMonsterBB::TargetActor()));
    }
    if (Blackboard && IsValid(Target))
    {
        Blackboard->SetValueAsObject(OrdinaryMonsterBB::TargetActor(), Target);
        Blackboard->SetValueAsVector(OrdinaryMonsterBB::LastKnownLocation(), Target->GetActorLocation());
        Blackboard->SetValueAsBool(OrdinaryMonsterBB::HasLastKnownLocation(), false);
    }

    const UBrainComponent* Brain = GetBrainComponent();
    if (Brain && Brain->IsRunning())
    {
        return;
    }

    if (bShouldReturnHome)
    {
        MoveToLocation(HomeLocation, 100.0f, true, true, true, false, nullptr, true);
        return;
    }

    if (IsValid(Target))
    {
        const float DistanceToTarget = FVector::Dist2D(ControlledPawn->GetActorLocation(), Target->GetActorLocation());
        const float AttackRange = Monster->GetAttackRange();
        const float StopDistance = FMath::Max(100.0f, AttackRange * 0.8f);
        if (DistanceToTarget > AttackRange)
        {
            // Acceptance already uses center distance; adding the monster capsule stops outside attack range.
            MoveToActor(Target, StopDistance, false, true, true, nullptr, true);
        }
        else
        {
            StopMovement();
            Monster->TryStartAttackPattern(Target);
        }
        return;
    }

    StopMovement();
}

void AOrdinaryMonsterAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
    if (!IsValid(Actor))
    {
        return;
    }

    if (Stimulus.Type == SightConfig->GetSenseID())
    {
        RefreshVisibleTarget(Actor, Stimulus.StimulusLocation);
        return;
    }

    if (Stimulus.Type == HearingConfig->GetSenseID() && Stimulus.WasSuccessfullySensed() &&
        !IsValid(CurrentTarget.Get()))
    {
        if (Blackboard)
        {
            Blackboard->SetValueAsVector(OrdinaryMonsterBB::LastKnownLocation(), Stimulus.StimulusLocation);
            Blackboard->SetValueAsBool(OrdinaryMonsterBB::HasLastKnownLocation(), true);
            GetWorldTimerManager().ClearTimer(MemoryTimerHandle);
            GetWorldTimerManager().SetTimer(MemoryTimerHandle, this, &AOrdinaryMonsterAIController::ForgetLastKnownLocation,
                TargetMemorySeconds, false);
        }
    }
}

void AOrdinaryMonsterAIController::RefreshVisibleTarget(AActor* LostActor, const FVector& LostLocation)
{
    TArray<AActor*> SeenActors;
    MonsterPerception->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), SeenActors);

    AActor* BestTarget = nullptr;
    float BestDistanceSquared = TNumericLimits<float>::Max();
    APawn* ControlledPawn = GetPawn();
    if (!ControlledPawn)
    {
        return;
    }

    for (AActor* Candidate : SeenActors)
    {
        const APawn* CandidatePawn = Cast<APawn>(Candidate);
        if (!CandidatePawn || !CandidatePawn->IsPlayerControlled())
        {
            continue;
        }

        const float DistanceSquared = FVector::DistSquared2D(ControlledPawn->GetActorLocation(), Candidate->GetActorLocation());
        if (DistanceSquared < BestDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            BestTarget = Candidate;
        }
    }

    if (BestTarget)
    {
        CurrentTarget = BestTarget;
        GetWorldTimerManager().ClearTimer(MemoryTimerHandle);
        if (Blackboard)
        {
            Blackboard->SetValueAsObject(OrdinaryMonsterBB::TargetActor(), BestTarget);
            Blackboard->SetValueAsVector(OrdinaryMonsterBB::LastKnownLocation(), BestTarget->GetActorLocation());
            Blackboard->SetValueAsBool(OrdinaryMonsterBB::HasLastKnownLocation(), false);
        }
        return;
    }

    if (CurrentTarget.Get() == LostActor)
    {
        CurrentTarget.Reset();
        if (Blackboard)
        {
            Blackboard->ClearValue(OrdinaryMonsterBB::TargetActor());
            Blackboard->SetValueAsVector(OrdinaryMonsterBB::LastKnownLocation(), LostLocation);
            Blackboard->SetValueAsBool(OrdinaryMonsterBB::HasLastKnownLocation(), true);
            GetWorldTimerManager().ClearTimer(MemoryTimerHandle);
            GetWorldTimerManager().SetTimer(MemoryTimerHandle, this, &AOrdinaryMonsterAIController::ForgetLastKnownLocation,
                TargetMemorySeconds, false);
        }
    }
}

void AOrdinaryMonsterAIController::ForgetLastKnownLocation()
{
    if (Blackboard && !Blackboard->GetValueAsObject(OrdinaryMonsterBB::TargetActor()))
    {
        Blackboard->SetValueAsBool(OrdinaryMonsterBB::HasLastKnownLocation(), false);
        Blackboard->ClearValue(OrdinaryMonsterBB::LastKnownLocation());
    }
}


