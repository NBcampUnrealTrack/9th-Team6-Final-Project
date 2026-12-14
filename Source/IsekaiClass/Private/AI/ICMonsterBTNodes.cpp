// 몬스터의 행동 트리에서 부르는 조건과 행동을 구현합니다.
// 행동 트리는 몬스터가 지금 이동할지, 대상을 조사할지, 스킬을 쓸지 차례로 판단하는 흐름입니다.

#include "AI/ICMonsterBTNodes.h"

#include "AI/ICAIController.h"
#include "AITypes.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Character/Base/ICCharacterBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Combat/ICMonsterRows.h"
#include "Debug/ICLog.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Engine/GameInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "NavigationData.h"

namespace
{
    const FName SelfActorKey(TEXT("SelfActor"));
    const FName TargetActorKey(TEXT("TargetActor"));
    const FName HomeLocationKey(TEXT("HomeLocation"));
    const FName IsReturningKey(TEXT("IsReturning"));
    const FName IsInAttackRangeKey(TEXT("IsInAttackRange"));
    const FName LastKnownTargetLocationKey(TEXT("LastKnownTargetLocation"));
    const FName IsInvestigatingKey(TEXT("IsInvestigating"));

    void WriteObject(UBlackboardComponent* Blackboard, const FName Key, UObject* Value)
    {
        if (Blackboard && Blackboard->GetKeyID(Key) != FBlackboard::InvalidKey)
            Blackboard->SetValueAsObject(Key, Value);
    }

    void WriteVector(UBlackboardComponent* Blackboard, const FName Key, const FVector& Value)
    {
        if (Blackboard && Blackboard->GetKeyID(Key) != FBlackboard::InvalidKey)
            Blackboard->SetValueAsVector(Key, Value);
    }

    void WriteBool(UBlackboardComponent* Blackboard, const FName Key, const bool Value)
    {
        if (Blackboard && Blackboard->GetKeyID(Key) != FBlackboard::InvalidKey)
            Blackboard->SetValueAsBool(Key, Value);
    }
}

UBTTask_ICMonsterPickWanderLocation::UBTTask_ICMonsterPickWanderLocation()
{
    NodeName = TEXT("Pick Wander Location");
    HomeLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_ICMonsterPickWanderLocation, HomeLocationKey));
    WanderLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_ICMonsterPickWanderLocation, WanderLocationKey));
}

void UBTTask_ICMonsterPickWanderLocation::InitializeFromAsset(UBehaviorTree& Asset)
{
    Super::InitializeFromAsset(Asset);

    if (UBlackboardData* BlackboardAsset = GetBlackboardAsset())
    {
        HomeLocationKey.ResolveSelectedKey(*BlackboardAsset);
        WanderLocationKey.ResolveSelectedKey(*BlackboardAsset);
    }
}

EBTNodeResult::Type UBTTask_ICMonsterPickWanderLocation::ExecuteTask(
    UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    UWorld* World = OwnerComp.GetWorld();
    const AAIController* Controller = OwnerComp.GetAIOwner();
    const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;

    if (!Blackboard || !World)
    {
        UE_LOG(LogICCore, Warning,
            TEXT("[AI.Wander.Failed] Pawn=%s Reason=MissingContext Blackboard=%s World=%s"),
            *GetNameSafe(Pawn), Blackboard ? TEXT("Valid") : TEXT("Null"), World ? TEXT("Valid") : TEXT("Null"));
        return EBTNodeResult::Failed;
    }

    if (!HomeLocationKey.IsSet() || !WanderLocationKey.IsSet())
    {
        UE_LOG(LogICCore, Warning,
            TEXT("[AI.Wander.Failed] Pawn=%s Reason=KeyNotSelected HomeKey=%s WanderKey=%s"),
            *GetNameSafe(Pawn), *HomeLocationKey.SelectedKeyName.ToString(),
            *WanderLocationKey.SelectedKeyName.ToString());
        return EBTNodeResult::Failed;
    }

    if (Blackboard->GetKeyID(HomeLocationKey.SelectedKeyName) == FBlackboard::InvalidKey
        || Blackboard->GetKeyID(WanderLocationKey.SelectedKeyName) == FBlackboard::InvalidKey)
    {
        UE_LOG(LogICCore, Warning,
            TEXT("[AI.Wander.Failed] Pawn=%s Reason=BlackboardKeyMissing HomeKey=%s HomeKeyID=%d WanderKey=%s WanderKeyID=%d"),
            *GetNameSafe(Pawn), *HomeLocationKey.SelectedKeyName.ToString(),
            static_cast<int32>(Blackboard->GetKeyID(HomeLocationKey.SelectedKeyName)),
            *WanderLocationKey.SelectedKeyName.ToString(),
            static_cast<int32>(Blackboard->GetKeyID(WanderLocationKey.SelectedKeyName)));
        return EBTNodeResult::Failed;
    }

    const auto* Enemy = Cast<AICEnemyBase>(Pawn);
    FVector Center = Blackboard->GetValueAsVector(HomeLocationKey.SelectedKeyName);
    if (!FAISystem::IsValidLocation(Center) && Enemy && Enemy->HasInitializedEnemy())
    {
        Center = Enemy->GetOrigin();
        if (FAISystem::IsValidLocation(Center))
            Blackboard->SetValueAsVector(HomeLocationKey.SelectedKeyName, Center);
    }
    if (!Pawn || !FAISystem::IsValidLocation(Center)) return EBTNodeResult::Failed;

    const float RadiusVariation = FMath::Max(0.0f, WanderRadiusVariationCm);
    const float MinRadius = FMath::Max(0.0f, WanderRadius - RadiusVariation);
    const float MaxRadius = FMath::Max(MinRadius, WanderRadius + RadiusVariation);
    const float Radius = FMath::FRandRange(MinRadius, MaxRadius);
    if (Radius <= 0.0f)
    {
        UE_LOG(LogICCore, Warning,
            TEXT("[AI.Wander.Failed] Pawn=%s Reason=InvalidRadius Radius=%.1f"),
            *GetNameSafe(Pawn), WanderRadius);
        return EBTNodeResult::Failed;
    }

    UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
    if (!Navigation)
    {
        UE_LOG(LogICCore, Warning,
            TEXT("[AI.Wander.Failed] Pawn=%s Reason=NavigationSystemUnavailable Center=%s Radius=%.1f"),
            *GetNameSafe(Pawn), *Center.ToCompactString(), Radius);
        return EBTNodeResult::Failed;
    }

    ANavigationData* NavData = Navigation->GetNavDataForProps(Pawn->GetNavAgentPropertiesRef());
    if (!NavData) return EBTNodeResult::Failed;
    const auto* MonsterController = Cast<AICAIController>(Controller);
    const FSharedConstNavQueryFilter Filter = MonsterController
        ? UNavigationQueryFilter::GetQueryFilter(*NavData, Pawn, MonsterController->GetNonCompanionNavigationFilter())
        : nullptr;
    FNavLocation NavCenter;
    if (!Navigation->ProjectPointToNavigation(Center, NavCenter, INVALID_NAVEXTENT, NavData, Filter))
        return EBTNodeResult::Failed;

    constexpr int32 CandidateCount = 8;
    TArray<FNavLocation, TInlineAllocator<CandidateCount>> Candidates;
    for (int32 Index = 0; Index < CandidateCount; ++Index)
    {
        // 먼 곳에서 배회할 때만 두 곳을 찾으면 종료합니다. 막힌 곳에서는 여덟 번까지 시도합니다.
        if (Enemy && Enemy->UsesReducedIdleUpdate() && Candidates.Num() >= 2) break;
        FNavLocation Candidate;
        // 반경 안에서 보기 좋은 점보다 실제로 걸어서 갈 수 있는 점을 찾습니다.
        // 길찾기 영역과 경로 필터를 반영해 막힌 목적지를 선택할 가능성을 줄입니다.
        if (Navigation->GetRandomReachablePointInRadius(NavCenter.Location, Radius, Candidate, NavData, Filter))
            Candidates.Add(Candidate);
    }

    if (Candidates.IsEmpty())
    {
        UE_LOG(LogICCore, Warning,
            TEXT("[AI.Wander.Failed] Pawn=%s Reason=NoReachablePoint Center=%s Radius=%.1f"),
            *GetNameSafe(Pawn), *Center.ToCompactString(), Radius);
        return EBTNodeResult::Failed;
    }

    int32 BestIndex = INDEX_NONE;
    double TotalWeight = 0.0;
    for (int32 Index = 0; Index < Candidates.Num(); ++Index)
    {
        FVector Offset = Candidates[Index].Location - Center;
        Offset.Z = 0.0;
        const double Distance = Offset.Size();
        const double Weight = FMath::Max(0.0, 1.0 - Distance / FMath::Max(1.0, Radius));
        TotalWeight += Weight;
    }

    FVector Destination = Candidates[0].Location;
    if (TotalWeight > UE_SMALL_NUMBER)
    {
        double Roll = FMath::FRand() * TotalWeight;
        for (int32 Index = 0; Index < Candidates.Num(); ++Index)
        {
            FVector Offset = Candidates[Index].Location - Center;
            Offset.Z = 0.0;
            Roll -= FMath::Max(0.0, 1.0 - Offset.Size() / FMath::Max(1.0, Radius));
            if (Roll <= 0.0)
            {
                BestIndex = Index;
                break;
            }
        }
    }
    else
    {
        double NearestDistanceSquared = TNumericLimits<double>::Max();
        for (int32 Index = 0; Index < Candidates.Num(); ++Index)
        {
            FVector Offset = Candidates[Index].Location - Center;
            Offset.Z = 0.0;
            if (Offset.SizeSquared() < NearestDistanceSquared)
            {
                NearestDistanceSquared = Offset.SizeSquared();
                BestIndex = Index;
            }
        }
    }
    if (BestIndex != INDEX_NONE) Destination = Candidates[BestIndex].Location;

    Blackboard->SetValueAsVector(WanderLocationKey.SelectedKeyName, Destination);
    UE_LOG(LogICCore, VeryVerbose,
        TEXT("[AI.Wander.Selected] Pawn=%s Center=%s Radius=%.1f Candidates=%d Destination=%s"),
        *GetNameSafe(Pawn), *Center.ToCompactString(), Radius, Candidates.Num(), *Destination.ToCompactString());
    return EBTNodeResult::Succeeded;
}

UBTService_ICMonsterState::UBTService_ICMonsterState()
{
    NodeName = TEXT("Update Monster State");
    Interval = 0.25f;
    RandomDeviation = 0.0f;
}

void UBTService_ICMonsterState::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    auto* Controller = Cast<AICAIController>(OwnerComp.GetAIOwner());
    auto* Enemy = Controller ? Cast<AICEnemyBase>(Controller->GetPawn()) : nullptr;
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!Enemy || !Blackboard || !Enemy->GetICAbilitySystem() || !Enemy->GetICAbilitySystem()->IsAlive()) return;

    const FICMonsterRow& Definition = Enemy->GetMonsterDefinition();
    WriteObject(Blackboard, SelfActorKey, Enemy);
    WriteVector(Blackboard, HomeLocationKey, Enemy->GetOrigin());

    AICCharacterBase* PreviousTarget = Cast<AICCharacterBase>(Blackboard->GetValueAsObject(TargetActorKey));
    const bool bWasReturning = Blackboard->GetValueAsBool(IsReturningKey);
    const bool bWasInvestigating = Blackboard->GetValueAsBool(IsInvestigatingKey);
    bool bInvestigating = bWasInvestigating;
    bool bCanSeeTarget = false;
    AICCharacterBase* Target = nullptr;
    if (!Enemy->IsReturning())
    {
        Target = Controller->SelectMonsterAggroTarget(PreviousTarget, bCanSeeTarget);
        if (Target) Enemy->ShouldBeginReturnAfterGrace(false, true);
        FVector HitSearchDestination;
        if (Controller->ConsumeHitInvestigation(HitSearchDestination) && !Target)
        {
            WriteVector(Blackboard, LastKnownTargetLocationKey, HitSearchDestination);
            bInvestigating = true;
        }
        if (!Target && Controller->HasMonsterAggroMemory())
        {
            bInvestigating = true;
            FVector KnownGoal;
            if (Controller->GetMonsterInvestigationGoal(KnownGoal))
                WriteVector(Blackboard, LastKnownTargetLocationKey, KnownGoal);
        }

        const double HomeDistanceSquared = FVector::DistSquared(Enemy->GetActorLocation(), Enemy->GetOrigin());
        const double ChaseLimitSquared = FMath::Square(FMath::Max(50.0, Definition.ChaseLimitCm));
        const bool bEnemyOutsideChaseLimit = HomeDistanceSquared > ChaseLimitSquared;
        const bool bTargetOutsideChaseLimit = Target
            && FVector::DistSquared(Target->GetActorLocation(), Enemy->GetOrigin()) > ChaseLimitSquared;
        const bool bTargetOutsideLeash = Target && Enemy->IsOutsideLeash(Target->GetActorLocation());

        if (Target && bCanSeeTarget && !bTargetOutsideChaseLimit && !bTargetOutsideLeash)
        {
            FVector PursuitDirection = Target->GetVelocity().GetSafeNormal2D();
            if (PursuitDirection.IsNearlyZero())
                PursuitDirection = (Target->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();

            FVector InvestigationDestination = Target->GetActorLocation()
                + PursuitDirection * Definition.InvestigationAdvanceDistanceCm;
            FVector OriginToDestination = InvestigationDestination - Enemy->GetOrigin();
            OriginToDestination.Z = 0.0;
            const double ChaseLimit = FMath::Max(50.0, Definition.ChaseLimitCm);
            if (OriginToDestination.SizeSquared() > FMath::Square(ChaseLimit))
            {
                const FVector ClampedDirection = OriginToDestination.GetSafeNormal();
                InvestigationDestination.X = Enemy->GetOrigin().X + ClampedDirection.X * ChaseLimit;
                InvestigationDestination.Y = Enemy->GetOrigin().Y + ClampedDirection.Y * ChaseLimit;
            }
            if (Enemy->IsOutsideLeash(InvestigationDestination))
                InvestigationDestination = Target->GetActorLocation();

            WriteVector(Blackboard, LastKnownTargetLocationKey, InvestigationDestination);
            bInvestigating = false;
        }

        const bool bLostTarget = PreviousTarget && !Target;
        const bool bShouldInvestigate = PreviousTarget
            && (bTargetOutsideChaseLimit || bTargetOutsideLeash || bLostTarget);
        if (bTargetOutsideChaseLimit || bTargetOutsideLeash)
            Target = nullptr;
        if (bShouldInvestigate)
        {
            bInvestigating = true;
        }

        const bool bOutsideReturnBoundary = Enemy->OutsideLeash() || bEnemyOutsideChaseLimit;
        if (Enemy->ShouldBeginReturnAfterGrace(bOutsideReturnBoundary))
        {
            Enemy->BeginReturn();
            Target = nullptr;
            bInvestigating = false;
        }
    }

    const bool bReturning = Enemy->IsReturning();
    if (bReturning) bInvestigating = false;
    const bool bInAttackRange = !bReturning && Target && bCanSeeTarget
        && FVector::DistSquared(Enemy->GetActorLocation(), Target->GetActorLocation()) <= FMath::Square(Enemy->GetAttackRangeCm());

    WriteObject(Blackboard, TargetActorKey, bReturning ? nullptr : Target);
    WriteBool(Blackboard, IsReturningKey, bReturning);
    WriteBool(Blackboard, IsInAttackRangeKey, bInAttackRange);
    WriteBool(Blackboard, IsInvestigatingKey, bInvestigating);
    Controller->SetMonsterBehaviorTarget(bReturning ? nullptr : Target);
    if (Enemy->UsesReducedIdleUpdate() && NodeMemory)
    {
        // 같은 지역 몬스터가 먼 거리로 전환할 때 탐색 프레임을 분산합니다.
        const float Phase = static_cast<float>(GetTypeHash(Enemy->GetFName()) % 8) * .015f;
        SetNextTickTime(NodeMemory, FMath::Max(Interval, AICEnemyBase::DistantIdleAIInterval) + Phase);
    }

    AICCharacterBase* CurrentTarget = bReturning ? nullptr : Target;
    if (PreviousTarget != CurrentTarget || bWasReturning != bReturning
        || bWasInvestigating != bInvestigating)
    {
        const double EnemyHomeDistance = FVector::Distance(Enemy->GetActorLocation(), Enemy->GetOrigin());
        const double TargetHomeDistance = CurrentTarget
            ? FVector::Distance(CurrentTarget->GetActorLocation(), Enemy->GetOrigin())
            : -1.0;
        UE_LOG(LogICCore, Log,
            TEXT("[AI.StateChanged] State=%s HitAggro=%s Pawn=%s Target=%s->%s Returning=%s->%s Investigating=%s->%s EnemyHomeDistance=%.1f TargetHomeDistance=%.1f ChaseLimit=%.1f"),
            bReturning ? TEXT("Returning") : Target ? (bInAttackRange ? TEXT("Attack") : TEXT("Chase")) : bInvestigating ? TEXT("Investigate") : TEXT("Idle"),
            Controller->HasMonsterAggroMemory() ? TEXT("true") : TEXT("false"),
            *GetNameSafe(Enemy), *GetNameSafe(PreviousTarget), *GetNameSafe(CurrentTarget),
            bWasReturning ? TEXT("true") : TEXT("false"), bReturning ? TEXT("true") : TEXT("false"),
            bWasInvestigating ? TEXT("true") : TEXT("false"), bInvestigating ? TEXT("true") : TEXT("false"),
            EnemyHomeDistance, TargetHomeDistance, Definition.ChaseLimitCm);
    }
}

UBTTask_ICMonsterBeginReturn::UBTTask_ICMonsterBeginReturn()
{
    NodeName = TEXT("Begin Return");
}

EBTNodeResult::Type UBTTask_ICMonsterBeginReturn::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    auto* Controller = Cast<AICAIController>(OwnerComp.GetAIOwner());
    auto* Enemy = Controller ? Cast<AICEnemyBase>(Controller->GetPawn()) : nullptr;
    if (!Enemy || !Enemy->GetICAbilitySystem() || !Enemy->GetICAbilitySystem()->IsAlive()) return EBTNodeResult::Failed;
    Enemy->BeginReturn();
    return EBTNodeResult::Succeeded;
}

UBTTask_ICMonsterFinishReturn::UBTTask_ICMonsterFinishReturn()
{
    NodeName = TEXT("Finish Return");
}

EBTNodeResult::Type UBTTask_ICMonsterFinishReturn::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    auto* Controller = Cast<AICAIController>(OwnerComp.GetAIOwner());
    auto* Enemy = Controller ? Cast<AICEnemyBase>(Controller->GetPawn()) : nullptr;
    if (!Enemy || !Enemy->IsReturning()) return EBTNodeResult::Failed;

    const double AcceptanceRadius = FMath::Max(50.0, Enemy->GetMonsterDefinition().ReturnAcceptanceRadiusCm);
    if (FVector::DistSquared(Enemy->GetActorLocation(), Enemy->GetOrigin()) > FMath::Square(AcceptanceRadius))
        return EBTNodeResult::Failed;

    Enemy->FinishReturn();
    if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
    {
        WriteBool(Blackboard, IsReturningKey, false);
        WriteObject(Blackboard, TargetActorKey, nullptr);
    }
    Controller->SetMonsterBehaviorTarget(nullptr);
    return EBTNodeResult::Succeeded;
}

UBTTask_ICMonsterFinishInvestigation::UBTTask_ICMonsterFinishInvestigation()
{
    NodeName = TEXT("Finish Investigation");
    bNotifyTick = true;
    bCreateNodeInstance = true;
}

EBTNodeResult::Type UBTTask_ICMonsterFinishInvestigation::ExecuteTask(
    UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    auto* Controller = Cast<AICAIController>(OwnerComp.GetAIOwner());
    auto* Enemy = Controller ? Cast<AICEnemyBase>(Controller->GetPawn()) : nullptr;
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!Enemy || !Blackboard || Enemy->IsReturning()) return EBTNodeResult::Failed;
    if (Controller->HasMonsterAggroMemory())
    {
        Controller->StopMovement();
        return EBTNodeResult::InProgress;
    }

    const double AcceptanceRadius = FMath::Max(50.0, Enemy->GetMonsterDefinition().ReturnAcceptanceRadiusCm);
    const bool bOutsideAcceptance = FVector::DistSquared(Enemy->GetActorLocation(), Enemy->GetOrigin())
        > FMath::Square(AcceptanceRadius);
    const bool bReturnGraceElapsed = Enemy->ShouldBeginReturnAfterGrace(bOutsideAcceptance, true);
    if (bOutsideAcceptance && !bReturnGraceElapsed)
        return EBTNodeResult::InProgress;

    WriteBool(Blackboard, IsInvestigatingKey, false);
    if (Blackboard->GetKeyID(LastKnownTargetLocationKey) != FBlackboard::InvalidKey)
        Blackboard->ClearValue(LastKnownTargetLocationKey);

    if (bOutsideAcceptance)
    {
        Enemy->BeginReturn();
        WriteBool(Blackboard, IsReturningKey, true);
    }

    WriteObject(Blackboard, TargetActorKey, nullptr);
    Controller->SetMonsterBehaviorTarget(nullptr);
    return EBTNodeResult::Succeeded;
}

void UBTTask_ICMonsterFinishInvestigation::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    const EBTNodeResult::Type Result = ExecuteTask(OwnerComp, NodeMemory);
    if (Result != EBTNodeResult::InProgress)
        FinishLatentTask(OwnerComp, Result);
}

UBTTask_ICMonsterAttack::UBTTask_ICMonsterAttack()
{
    NodeName = TEXT("Request Attack or Skill");
    bNotifyTick = true;
    bCreateNodeInstance = true;
}

EBTNodeResult::Type UBTTask_ICMonsterAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    auto* Controller = Cast<AICAIController>(OwnerComp.GetAIOwner());
    auto* Enemy = Controller ? Cast<AICEnemyBase>(Controller->GetPawn()) : nullptr;
    UICAbilitySystemComponent* ASC = Enemy ? Enemy->GetICAbilitySystem() : nullptr;
    if (!Enemy || !ASC || !ASC->IsAlive()) return EBTNodeResult::Failed;

    return ASC->PlaySecond() < Controller->GetMonsterActionReadyAt()
        ? EBTNodeResult::InProgress
        : PerformAttack(OwnerComp);
}

void UBTTask_ICMonsterAttack::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    auto* Controller = Cast<AICAIController>(OwnerComp.GetAIOwner());
    auto* Enemy = Controller ? Cast<AICEnemyBase>(Controller->GetPawn()) : nullptr;
    UICAbilitySystemComponent* ASC = Enemy ? Enemy->GetICAbilitySystem() : nullptr;
    if (!Enemy || !ASC || !ASC->IsAlive())
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
        return;
    }

    if (ASC->PlaySecond() >= Controller->GetMonsterActionReadyAt())
        FinishLatentTask(OwnerComp, PerformAttack(OwnerComp));
}

EBTNodeResult::Type UBTTask_ICMonsterAttack::PerformAttack(UBehaviorTreeComponent& OwnerComp) const
{
    auto* Controller = Cast<AICAIController>(OwnerComp.GetAIOwner());
    auto* Enemy = Controller ? Cast<AICEnemyBase>(Controller->GetPawn()) : nullptr;
    auto* Blackboard = OwnerComp.GetBlackboardComponent();
    auto* Target = Blackboard ? Cast<AICCharacterBase>(Blackboard->GetValueAsObject(TargetActorKey)) : nullptr;
    UICAbilitySystemComponent* ASC = Enemy ? Enemy->GetICAbilitySystem() : nullptr;
    if (!Enemy || !Target || !ASC || Enemy->IsReturning() || !Enemy->IsHostileTo(Target)
        || !Target->GetICAbilitySystem() || !Target->GetICAbilitySystem()->IsAlive()) return EBTNodeResult::Failed;

    const FICMonsterRow& Definition = Enemy->GetMonsterDefinition();
    const double DistanceSquared = FVector::DistSquared(Enemy->GetActorLocation(), Target->GetActorLocation());
    if (DistanceSquared > FMath::Square(Enemy->GetAttackRangeCm()) || !Controller->LineOfSightTo(Target))
        return EBTNodeResult::Failed;

    Controller->StopMovement();
    Enemy->GetCharacterMovement()->StopMovementImmediately();
    const FVector Facing = (Target->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
    if (!Facing.IsNearlyZero())
    {
        const FRotator Rotation(0.0, Facing.Rotation().Yaw, 0.0);
        Controller->SetControlRotation(Rotation);
        Enemy->SetActorRotation(Rotation);
    }

    UICDefinitionSubsystem* Definitions = ASC->Definitions();
    FICDefinitionResult Result;
    TArray<const FICMonsterSkillChoice*> Choices;
    double TotalWeight = 0.0;
    for (const FICMonsterSkillChoice& Choice : Definition.Skills)
    {
        if (Choice.Weight <= 0.0 || !ASC->Conditions(Choice.Conditions, Target->GetICAbilitySystem())) continue;
        const FICSkillRow* Skill = Definitions ? Definitions->Find<FICSkillRow>(Choice.SkillID, Result) : nullptr;
        if (!Skill) continue;
        const FICCharacterState Snapshot = ASC->Capture();
        if (Snapshot.MP < Skill->MPCost || ASC->PlaySecond() < Snapshot.Combat.SkillReadyAtPlaySecond.FindRef(Choice.SkillID)) continue;
        Choices.Add(&Choice);
        TotalWeight += Choice.Weight;
    }

    FICCombatResult ActionResult;
    if (TotalWeight > 0.0)
    {
        double Roll = FMath::FRand() * TotalWeight;
        for (const FICMonsterSkillChoice* Choice : Choices)
        {
            Roll -= Choice->Weight;
            if (Roll <= 0.0)
            {
                ActionResult = ASC->RequestAction(TEXT("Skill"), Choice->SkillID, Target);
                break;
            }
        }
    }
    if (!ActionResult.bSuccess)
        ActionResult = ASC->RequestAction(TEXT("Attack"), NAME_None, Target);

    if (!ActionResult.bSuccess) return EBTNodeResult::Failed;
    Controller->SetMonsterActionReadyAt(ASC->PlaySecond() + FMath::Max(0.25, Definition.AttackIntervalPlaySeconds));
    return EBTNodeResult::Succeeded;
}

