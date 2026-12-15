// 공격할 대상을 찾고 몬스터에게 이동과 공격을 요청하는 AI 조종기입니다.
// 대상이 멀어지거나 이동 요청이 실패하면 현재 행동을 정리하고 다시 판단합니다.

#include "AI/ICAIController.h"
#include "AI/ICMonsterBTNodes.h"
#include "StateTree.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/Schedule/ICNPCScheduleLibrary.h"
#include "NPC/Behavior/ICNPCHomeBehaviorComponent.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Enemy/Patterns/ICPatternEnemy.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Components/StateTreeAIComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BTCompositeNode.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Tasks/BTTask_Wait.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Data/Rows/Combat/ICMonsterRows.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "Debug/ICLog.h"

namespace
{
    constexpr float MonsterWanderWaitDeviationSeconds = 1.0f;

    bool HasActivePathTo(const AAIController& Controller, const FVector& Goal)
    {
        const auto* Following = Controller.GetPathFollowingComponent();
        if (!Following || Following->GetStatus() != EPathFollowingStatus::Moving) return false;
        const auto Path = Following->GetPath();
        // 부분 경로나 로드가 풀린 경로는 재사용하지 않아 새로 열린 길을 다시 찾을 수 있습니다.
        return Path.IsValid() && Path->IsValid() && !Path->IsPartial() && Path->GetGoalLocation().Equals(Goal, 50.);
    }

    bool ContainsWanderPicker(const UBTCompositeNode* Composite)
    {
        if (!Composite) return false;
        for (const FBTCompositeChild& Child : Composite->Children)
        {
            if (Cast<UBTTask_ICMonsterPickWanderLocation>(Child.ChildTask)
                || ContainsWanderPicker(Child.ChildComposite))
                return true;
        }
        return false;
    }

    void ConfigureWanderWaitVariation(UBTCompositeNode* Composite, bool bInsideWanderBranch = false)
    {
        if (!Composite) return;
        for (FBTCompositeChild& Child : Composite->Children)
        {
            const bool bWanderBranch = bInsideWanderBranch
                || (Child.ChildComposite && ContainsWanderPicker(Child.ChildComposite));
            if (bWanderBranch)
                if (auto* WaitTask = Cast<UBTTask_Wait>(Child.ChildTask))
                    WaitTask->RandomDeviation = FValueOrBBKey_Float(MonsterWanderWaitDeviationSeconds);
            ConfigureWanderWaitVariation(Child.ChildComposite, bWanderBranch);
        }
    }

    FVector ClampGoalToMonsterLeash(const AICEnemyBase* Enemy, FVector Goal)
    {
        if (!Enemy) return Goal;
        Goal.Z = Enemy->GetActorLocation().Z;
        for (int32 Step = 0; Step < 16 && Enemy->IsOutsideAILeash(Goal); ++Step)
            Goal = FMath::Lerp(Enemy->GetActorLocation(), Goal, 0.5);
        return Enemy->IsOutsideAILeash(Goal) ? Enemy->GetActorLocation() : Goal;
    }
}
AICAIController::AICAIController()
{
    IC_TRACE_FUNCTION();PrimaryActorTick.bCanEverTick=true;ScheduleRunner=CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("ScheduleRunner"));ScheduleRunner->SetStartLogicAutomatically(false);bStartAILogicOnPossess=false;
}
UICNonCompanionNavigationFilter::UICNonCompanionNavigationFilter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    AddExcludedArea(UICCompanionOnlyNavArea::StaticClass());
}
TSubclassOf<UNavigationQueryFilter> AICAIController::GetNonCompanionNavigationFilter() const
{
    return UICNonCompanionNavigationFilter::StaticClass();
}
bool AICAIController::StartExecution(UStateTree* Tree,UBehaviorTree* Behavior)
{
    IC_TRACE_FUNCTION();if(!GetPawn())return false;StopExecution();bExecutionReady=true;NextMonsterActionAt=0;
    if(Behavior)
    {
        UBehaviorTree* BehaviorToRun = Behavior;
        auto* Enemy = Cast<AICEnemyBase>(GetPawn());
        if (Enemy)
        {
            RuntimeMonsterBehaviorTree = DuplicateObject<UBehaviorTree>(Behavior, this);
            if (RuntimeMonsterBehaviorTree)
            {
                ConfigureWanderWaitVariation(RuntimeMonsterBehaviorTree->RootNode);
                BehaviorToRun = RuntimeMonsterBehaviorTree;
            }
        }
        UBlackboardComponent* MonsterBlackboard = nullptr;
        const bool bBlackboardReady = !Enemy || !BehaviorToRun->BlackboardAsset
            || UseBlackboard(BehaviorToRun->BlackboardAsset, MonsterBlackboard);
        if (MonsterBlackboard)
        {
            // The first wander task can run before the state service ticks.
            MonsterBlackboard->SetValueAsVector(TEXT("HomeLocation"), Enemy->GetOrigin());
            MonsterBlackboard->SetValueAsObject(TEXT("SelfActor"), Enemy);
        }
        bUsesAuthoredTree = bBlackboardReady && RunBehaviorTree(BehaviorToRun);
        if (!bUsesAuthoredTree) UE_LOG(LogICCore, Warning, TEXT("[AI.BehaviorFailed] %s"), *GetPathNameSafe(BehaviorToRun));
    }
    else if(Tree){ScheduleRunner->SetStateTree(Tree);ScheduleRunner->StartLogic();bUsesAuthoredTree=ScheduleRunner->IsRunning();if(!bUsesAuthoredTree)UE_LOG(LogICCore,Warning,TEXT("[AI.StateTreeFailed] %s"),*GetPathNameSafe(Tree));}
    if (bInteractionHold && ScheduleRunner->IsRunning()) ScheduleRunner->PauseLogic(TEXT("Dialogue"));
    NextDecisionAt=0;return true;
}
void AICAIController::StopExecution()
{
    IC_TRACE_FUNCTION();bExecutionReady=false;bUsesAuthoredTree=false;RuntimeMonsterBehaviorTree=nullptr;ResetCompanionFollow();StopMovement();
    OrderedTarget.Reset();
    ClearMonsterAggro();
    ScheduleRunner->StopLogic(TEXT("상태 전환"));if(ScheduleRunner->IsPaused())ScheduleRunner->ResumeLogic(TEXT("상태 전환"));if(BrainComponent&&BrainComponent!=ScheduleRunner)BrainComponent->StopLogic(TEXT("상태 전환"));
}

void AICAIController::ClearMonsterAggro()
{
    Target.Reset();
    LastSeenMonsterTarget.Reset();
    HitAggroTarget.Reset();
    AggroTrackedTarget.Reset();
    CachedAggroPathTarget.Reset();
    LastMonsterSightAt = HitAggroExpiresAt = AggroLastSeenAt = NextAggroPathCheckAt = -1.;
    AggroLastSeenLocation = HitInvestigationDestination = FVector::ZeroVector;
    bPendingHitInvestigation = bHitInvestigationMemory = bCachedAggroPathAvailable = false;
    MonsterAggroDebugText.Reset();
}

void AICAIController::SetMonsterBehaviorTarget(AICCharacterBase* NewTarget)
{
    Target = NewTarget;
    if (NewTarget)
        if (auto* Enemy = Cast<AICEnemyBase>(GetPawn())) Enemy->SetReducedIdleUpdate(false);
}

void AICAIController::NotifyMonsterAttacked(AICCharacterBase* Attacker, const bool bWithinDamageRange)
{
    auto* Enemy = Cast<AICEnemyBase>(GetPawn());
    UICAbilitySystemComponent* ASC = Enemy ? Enemy->GetICAbilitySystem() : nullptr;
    if (!Enemy || !ASC || Enemy->IsReturning() || !IsValid(Attacker)
        || !Enemy->IsHostileTo(Attacker) || !Attacker->GetICAbilitySystem()
        || !Attacker->GetICAbilitySystem()->IsAlive() || Enemy->IsOutsidePursuitArea(Attacker->GetActorLocation())) return;

    Enemy->SetReducedIdleUpdate(false);
    const FICMonsterRow& Definition = Enemy->GetMonsterDefinition();
    const auto* PatternEnemy = Cast<AICPatternEnemy>(Enemy);
    const bool bPreserveCommittedPattern = PatternEnemy && PatternEnemy->IsHeavyAttackCommitted();
    NextDecisionAt = 0.0;
    const double Now = ASC->PlaySecond();
    const double Distance = FVector::Distance(Enemy->GetActorLocation(), Attacker->GetActorLocation());
    const double InitialChaseRange = FMath::Min(Definition.GetMaximumHitDistanceCm(),
        Definition.GetHitChaseDistanceCm() * FMath::Max(1.0, Definition.HitAggroRangeMultiplier));
    ASC->MarkCombat();
    HitAggroExpiresAt = Now + FMath::Max(0.0, Definition.HitAggroMemorySeconds);

    if (bWithinDamageRange && Distance <= InitialChaseRange)
    {
        HitAggroTarget = Attacker;
        AggroTrackedTarget = Attacker;
        AggroLastSeenAt = Now;
        AggroLastSeenLocation = Attacker->GetActorLocation();
        bHitInvestigationMemory = false;
        bPendingHitInvestigation = false;
        Target = Attacker;
    }
    else if (!Target.IsValid())
    {
        FVector Direction = (Attacker->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
        if (Direction.IsNearlyZero()) Direction = Enemy->GetActorForwardVector().GetSafeNormal2D();
        const double Advance = FMath::Min(FMath::Max(0.0, Definition.InvestigationAdvanceDistanceCm),
            FMath::Max(0.0, Definition.ChaseLimitCm));
        FVector Goal = Enemy->GetActorLocation() + Direction * Advance;
        FVector FromOrigin = Goal - Enemy->GetOrigin();
        FromOrigin.Z = 0.0;
        const double ChaseLimit = FMath::Max(50.0, Definition.ChaseLimitCm);
        if (FromOrigin.SizeSquared() > FMath::Square(ChaseLimit))
            Goal = Enemy->GetOrigin() + FromOrigin.GetClampedToMaxSize(ChaseLimit);
        Goal.Z = Enemy->GetActorLocation().Z;
        Goal = ClampGoalToMonsterLeash(Enemy, Goal);
        HitInvestigationDestination = Goal;
        AggroLastSeenLocation = Goal;
        AggroLastSeenAt = Now;
        bHitInvestigationMemory = true;
        bPendingHitInvestigation = !Enemy->IsOutsideAILeash(Goal);
    }

    const bool bChasingHitTarget = HitAggroTarget.Get() == Attacker;
    const AICCharacterBase* ExistingTarget = Target.Get();
    const bool bKeepExistingTarget = !bChasingHitTarget && IsValid(ExistingTarget);
    if (!bPreserveCommittedPattern && !bKeepExistingTarget)
    {
        if (UBlackboardComponent* MonsterBlackboard = GetBlackboardComponent())
        {
            // Publish all related blackboard keys together to avoid partial branch changes.
            MonsterBlackboard->PauseObserverNotifications();
            MonsterBlackboard->SetValueAsObject(TEXT("TargetActor"), bChasingHitTarget ? Attacker : nullptr);
            MonsterBlackboard->SetValueAsBool(TEXT("IsInvestigating"), !bChasingHitTarget && bHitInvestigationMemory);
            MonsterBlackboard->SetValueAsBool(TEXT("IsInAttackRange"), bChasingHitTarget
                && FVector::DistSquared(Enemy->GetActorLocation(), Attacker->GetActorLocation())
                    <= FMath::Square(Enemy->GetAttackRangeCm()));
            MonsterBlackboard->SetValueAsBool(TEXT("IsReturning"), false);
            if (!bChasingHitTarget && bHitInvestigationMemory)
                MonsterBlackboard->SetValueAsVector(TEXT("LastKnownTargetLocation"), HitInvestigationDestination);
            MonsterBlackboard->ResumeObserverNotifications(true);
        }
    }
    if (bPreserveCommittedPattern)
        SetMonsterBehaviorTarget(PatternEnemy->GetCommittedTarget());
    else if (bChasingHitTarget) SetMonsterBehaviorTarget(Attacker);
    else if (!bKeepExistingTarget && bHitInvestigationMemory) SetMonsterBehaviorTarget(nullptr);
    UE_LOG(LogICCore, Log,
        TEXT("[AI.HitAggro.ImmediateUpdate] Monster=%s Target=%s DetectionDistanceCm=%.1f DamageDistanceCm=%.1f"),
        *GetNameSafe(Enemy), *GetNameSafe(Target.Get()), GetMonsterDetectionRangeCm(), Definition.GetMaximumHitDistanceCm());
    UE_LOG(LogICCore, Log,
        TEXT("[AI.HitAggro] Monster=%s Attacker=%s Response=%s DistanceCm=%.1f ChaseDistanceCm=%.1f Goal=%s"),
        *GetNameSafe(Enemy), *GetNameSafe(Attacker), bChasingHitTarget ? TEXT("Chase") : bKeepExistingTarget ? TEXT("KeepTarget") : TEXT("Investigate"),
        Distance, InitialChaseRange, bHitInvestigationMemory ? *HitInvestigationDestination.ToCompactString() : TEXT("None"));
}

AICCharacterBase* AICAIController::SelectMonsterAggroTarget(AICCharacterBase* PreviousTarget, bool& bCanSeeTarget, bool bPlayersOnly)
{
    bCanSeeTarget = false;
    auto* Enemy = Cast<AICEnemyBase>(GetPawn());
    UICAbilitySystemComponent* ASC = Enemy ? Enemy->GetICAbilitySystem() : nullptr;
    if (!Enemy || !ASC || Enemy->IsReturning() || !ASC->IsAlive()) return nullptr;

    // 탐색에서 대상이 사라지기 전에 확인한다. 경계를 넘은 대상의 마지막 위치는 수색하지 않는다.
    const AICCharacterBase* Tracked = IsValid(PreviousTarget) ? PreviousTarget
        : (HasMonsterAggroMemory() ? AggroTrackedTarget.Get() : nullptr);
    if (Tracked && Enemy->IsOutsidePursuitArea(Tracked->GetActorLocation()))
    {
        Enemy->BeginReturn();
        return nullptr;
    }

    // 대상 탐색(거리·시야각·시야 유예)은 공용 FindMonsterTarget을 그대로 쓰고,
    // 여기서는 피격 기억·수색·경로 확인만 그 위에 덧붙인다.
    const FICMonsterRow& Definition = Enemy->GetMonsterDefinition();
    const double Now = ASC->PlaySecond();
    bool bMemoryActive = HitAggroExpiresAt > Now;
    if (!bMemoryActive)
    {
        HitAggroTarget.Reset();
        AggroTrackedTarget.Reset();
        bHitInvestigationMemory = false;
        bPendingHitInvestigation = false;
    }

    // 경로 확인 결과는 잠깐 캐시해서 매 틱 길찾기를 반복하지 않는다.
    auto HasReachablePath = [this, Enemy, &Definition, Now](AICCharacterBase* Candidate)
    {
        if (!Definition.bAggroRequireReachablePath) return true;
        if (CachedAggroPathTarget.Get() == Candidate && Now < NextAggroPathCheckAt)
            return bCachedAggroPathAvailable;
        const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
            GetWorld(), Enemy->GetActorLocation(), Candidate->GetActorLocation(), Enemy);
        bCachedAggroPathAvailable = Path && Path->IsValid() && !Path->IsPartial() && Path->PathPoints.Num() >= 2;
        CachedAggroPathTarget = Candidate;
        NextAggroPathCheckAt = Now + FMath::Max(0.25, Definition.PathFailurePlaySeconds);
        MonsterAggroDebugText = bCachedAggroPathAvailable ? TEXT("PathAvailable") : TEXT("PathUnavailable");
        return bCachedAggroPathAvailable;
    };
    auto Acquire = [&](AICCharacterBase* Found)
    {
        AggroTrackedTarget = Found;
        AggroLastSeenLocation = Found->GetActorLocation();
        AggroLastSeenAt = Now;
        if (bMemoryActive)
        {
            HitAggroTarget = Found;
            HitAggroExpiresAt = Now + FMath::Max(0.0, Definition.HitAggroMemorySeconds);
        }
        bHitInvestigationMemory = false;
        bPendingHitInvestigation = false;
        return Found;
    };
    auto InvestigateHere = [&]()
    {
        HitAggroExpiresAt = Now + FMath::Max(0.0, Definition.HitAggroMemorySeconds);
        bHitInvestigationMemory = true;
        HitInvestigationDestination = Enemy->GetActorLocation();
        AggroLastSeenLocation = HitInvestigationDestination;
        MonsterAggroDebugText = TEXT("PathUnavailable");
    };
    auto InvestigateLastSeen = [&]()
    {
        bHitInvestigationMemory = true;
        HitInvestigationDestination = ClampGoalToMonsterLeash(Enemy, AggroLastSeenLocation);
        AggroLastSeenLocation = HitInvestigationDestination;
    };

    // 0) 세미보스(지역 보스)는 플레이어를 우선 노린다.
    //    감지 거리 안에 보이는(또는 시야 유예 중인) 플레이어가 있고 길이 닿으면 동료·펫보다 먼저 고른다.
    //    플레이어가 없거나 길이 막혀 있으면 아래 기존 규칙(피격 기억 → 가까운 대상)으로 넘어간다.
    if (Definition.Kind == EICMonsterKind::RegionalBoss)
    {
        bool bSeenPlayer = false;
        const double PlayerRangeCm = FMath::Max(GetMonsterDetectionRangeCm(),
            bMemoryActive ? Definition.GetMaximumHitDistanceCm() : 0.0);
        if (AICCharacterBase* Player = FindMonsterTarget(*Enemy, PreviousTarget, bSeenPlayer, true, PlayerRangeCm);
            Player && HasReachablePath(Player))
        {
            bCanSeeTarget = bSeenPlayer;
            return Acquire(Player);
        }
    }

    // 1) 피격 기억: 때린 상대는 평소 감지 거리 밖·시야각 밖이어도 피격 허용 거리 안이면 계속 노린다.
    if (AICCharacterBase* HitTarget = HitAggroTarget.Get(); bMemoryActive && HitTarget)
    {
        bool bSeen = false;
        AICCharacterBase* Found = FindMonsterTarget(*Enemy, HitTarget, bSeen, bPlayersOnly, Definition.GetMaximumHitDistanceCm());
        if (Found == HitTarget)
        {
            if (!HasReachablePath(Found)) { InvestigateHere(); return nullptr; }
            bCanSeeTarget = bSeen;
            return Acquire(Found);
        }
        // 놓쳤으면 마지막으로 본 위치를 수색한다.
        HitAggroTarget.Reset();
        InvestigateLastSeen();
    }

    // 2) 일반 탐색: 공용 탐색에 감지 거리만 피격 후 확대·감소 값을 넘긴다.
    bool bSeen = false;
    AICCharacterBase* Found = FindMonsterTarget(*Enemy, PreviousTarget, bSeen, bPlayersOnly, GetMonsterDetectionRangeCm());
    if (Found)
    {
        if (!HasReachablePath(Found)) { InvestigateHere(); return nullptr; }
        bCanSeeTarget = bSeen;
        return Acquire(Found);
    }

    // 3) 쫓던 대상을 잃었고 기억이 남아 있으면 마지막 위치를 수색한다.
    if (bMemoryActive && PreviousTarget && PreviousTarget == AggroTrackedTarget.Get())
        InvestigateLastSeen();
    return nullptr;
}

bool AICAIController::HasMonsterAggroMemory() const
{
    const auto* Enemy = Cast<AICEnemyBase>(GetPawn());
    return Enemy && Enemy->GetICAbilitySystem() && HitAggroExpiresAt > Enemy->GetICAbilitySystem()->PlaySecond()
        && (HitAggroTarget.IsValid() || bHitInvestigationMemory);
}

bool AICAIController::ConsumeHitInvestigation(FVector& Destination)
{
    if (!bPendingHitInvestigation) return false;
    bPendingHitInvestigation = false;
    Destination = HitInvestigationDestination;
    return true;
}

bool AICAIController::GetMonsterInvestigationGoal(FVector& Destination) const
{
    if (!HasMonsterAggroMemory() || !bHitInvestigationMemory) return false;
    Destination = HitInvestigationDestination;
    return true;
}

double AICAIController::GetMonsterDetectionRangeCm() const
{
    const auto* Enemy = Cast<AICEnemyBase>(GetPawn());
    if (!Enemy) return 0.0;
    const FICMonsterRow& Definition = Enemy->GetMonsterDefinition();
    const double NormalRange = Definition.GetNormalDetectionRangeCm();
    const double ExpandedRange = FMath::Min(Definition.GetMaximumHitDistanceCm(),
        NormalRange * FMath::Max(1.0, Definition.HitAggroRangeMultiplier));
    const auto* ASC = Enemy->GetICAbilitySystem();
    if (!ASC) return NormalRange;
    if (ASC->HasRecentCombat() || ASC->PlaySecond() < HitAggroExpiresAt)
        return ExpandedRange;

    const double DecayStartsAt = FMath::Max(HitAggroExpiresAt, ASC->GetCombatMemoryEndPlaySecond());
    const double DecaySeconds = FMath::Max(0.0, ASC->PlaySecond() - DecayStartsAt);
    const double DecayAlpha = FMath::Clamp(DecaySeconds * Definition.HitAggroRangeDecayFractionPerSecond, 0.0, 1.0);
    return FMath::Lerp(ExpandedRange, NormalRange, DecayAlpha);
}

double AICAIController::GetMonsterPursuitRangeCm() const
{
    const auto* Enemy = Cast<AICEnemyBase>(GetPawn());
    if (!Enemy) return 0.0;
    const FICMonsterRow& Definition = Enemy->GetMonsterDefinition();
    return FMath::Min(Definition.GetMaximumHitDistanceCm(), Definition.GetHitChaseDistanceCm()
        * FMath::Max(1.0, Definition.HitAggroRangeMultiplier));
}

FString AICAIController::GetMonsterAggroDebugText() const
{
    const auto* Tracked = AggroTrackedTarget.Get();
    const auto* Enemy = Cast<AICEnemyBase>(GetPawn());
    const double Now = Enemy && Enemy->GetICAbilitySystem() ? Enemy->GetICAbilitySystem()->PlaySecond() : 0.0;
    return FString::Printf(TEXT("%s Target=%s Memory=%.1fs Investigating=%s"), *MonsterAggroDebugText,
        *GetNameSafe(Tracked), FMath::Max(0.0, HitAggroExpiresAt - Now), bHitInvestigationMemory ? TEXT("true") : TEXT("false"));
}

FPathFollowingRequestResult AICAIController::MoveTo(const FAIMoveRequest& MoveRequest, FNavPathSharedPtr* OutPath)
{
    const auto* Enemy = Cast<AICEnemyBase>(GetPawn());
    if (!Enemy) return Super::MoveTo(MoveRequest, OutPath);

    FAIMoveRequest Route = MoveRequest;
    Route.SetUsePathfinding(true);
    if (!Route.GetNavigationFilter()) Route.SetNavigationFilter(GetNonCompanionNavigationFilter());
    // The attack branch, not an overlap with the target capsule, ends the chase.
    if (const auto* Goal = Cast<AICCharacterBase>(Route.GetGoalActor()); Goal && Enemy->IsHostileTo(Goal))
    {
        Route.SetAcceptanceRadius(20.f);
        Route.SetReachTestIncludesAgentRadius(false);
        Route.SetReachTestIncludesGoalRadius(false);
    }
    return Super::MoveTo(Route, OutPath);
}

AICCharacterBase* AICAIController::FindMonsterTarget(AICEnemyBase& Enemy, AICCharacterBase* PreviousTarget,
    bool& bCanSeeTarget, bool bPlayersOnly, double RangeOverrideCm)
{
    const auto& Definition = Enemy.GetMonsterDefinition();
    const double RangeSquared = FMath::Square(RangeOverrideCm > 0.0 ? RangeOverrideCm : Definition.DetectionRangeCm);
    const double Now = Enemy.GetICAbilitySystem()->PlaySecond();
    constexpr double SightGracePlaySeconds = 3.0;
    bCanSeeTarget = false;

    const auto IsCandidate = [&](AICCharacterBase* Candidate)
    {
        if (!IsValid(Candidate) || Candidate == &Enemy || !Enemy.IsHostileTo(Candidate)) return false;
        const auto* CandidateASC = Candidate->GetICAbilitySystem();
        return CandidateASC && CandidateASC->IsAlive()
            && (!bPlayersOnly || Candidate->IsPlayerControlled())
            && FVector::DistSquared(Candidate->GetActorLocation(), Enemy.GetActorLocation()) <= RangeSquared
            && !Enemy.IsOutsidePursuitArea(Candidate->GetActorLocation());
    };
    const auto Remember = [&](AICCharacterBase* Candidate, bool bSeen)
    {
        bCanSeeTarget = bSeen;
        if (bSeen)
        {
            LastSeenMonsterTarget = Candidate;
            LastMonsterSightAt = Now;
        }
        return Candidate;
    };

    if (IsCandidate(PreviousTarget))
    {
        if (LineOfSightTo(PreviousTarget)) return Remember(PreviousTarget, true);
        if (!Definition.bRequiresLineOfSight || (LastSeenMonsterTarget == PreviousTarget && LastMonsterSightAt >= 0.0
            && Now >= LastMonsterSightAt && Now - LastMonsterSightAt < SightGracePlaySeconds)) return PreviousTarget;
    }

    AICCharacterBase* Closest = nullptr;
    bool bClosestVisible = false;
    double ClosestDistanceSquared = RangeSquared;
    const double MinSightDot = FMath::Cos(FMath::DegreesToRadians(Definition.SightAngleDegrees * 0.5));
    for (TActorIterator<AICCharacterBase> It(GetWorld()); It; ++It)
    {
        if (!IsCandidate(*It)) continue;
        const FVector Delta = It->GetActorLocation() - Enemy.GetActorLocation();
        const double DistanceSquared = Delta.SizeSquared();
        if (DistanceSquared >= ClosestDistanceSquared || (Definition.SightAngleDegrees < 360.0
            && FVector::DotProduct(Enemy.GetActorForwardVector(), Delta.GetSafeNormal()) < MinSightDot)) continue;
        const bool bVisible = LineOfSightTo(*It);
        if (Definition.bRequiresLineOfSight && !bVisible) continue;
        Closest = *It;
        ClosestDistanceSquared = DistanceSquared;
        bClosestVisible = bVisible;
    }
    return Remember(Closest, bClosestVisible);
}
void AICAIController::OrderAttack(AICCharacterBase* Enemy)
{
    auto* NPC=Cast<AICNPCBase>(GetPawn());auto* State=GetGameInstance()?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    if(!NPC||!State||State->GetSnapshot(NPC->GetCharacterID()).Mode!=EICCharacterMode::Companion||!IsValid(Enemy)||!NPC->IsHostileTo(Enemy)||!Enemy->GetICAbilitySystem()||!Enemy->GetICAbilitySystem()->IsAlive())return;
    OrderedTarget=Enemy;NextDecisionAt=0;
}
bool AICAIController::DecideCompanionCombat(AICNPCBase* NPC)
{
    auto* ASC=NPC?NPC->GetICAbilitySystem():nullptr;auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if(!NPC||!ASC||!ASC->IsAlive()||State->GetSnapshot(NPC->GetCharacterID()).Mode!=EICCharacterMode::Companion)return false;
    auto Valid=[NPC](AICCharacterBase* Enemy){return IsValid(Enemy)&&NPC->IsHostileTo(Enemy)&&Enemy->GetICAbilitySystem()&&Enemy->GetICAbilitySystem()->IsAlive();};
    if(!Valid(Target.Get()))Target.Reset();if(!Valid(OrderedTarget.Get()))OrderedTarget.Reset();
    if(!Target.IsValid()&&OrderedTarget.IsValid()){Target=OrderedTarget;OrderedTarget.Reset();}
    if(!Target.IsValid())
    {
        FICDefinitionResult Lookup;
        const auto* Rules=ASC->Definitions()->Find<FICPartySettingsRow>(TEXT("CFG_PARTY_001"),Lookup);
        double Nearest=FMath::Square(Rules?Rules->SearchDistanceCm:800.);
        for(TActorIterator<AICCharacterBase> It(GetWorld());It;++It)if(Valid(*It)&&LineOfSightTo(*It)&&(ASC->HasRecentCombat()||It->GetICAbilitySystem()->HasRecentCombat()))
        {const double Distance=FVector::DistSquared(NPC->GetActorLocation(),It->GetActorLocation());if(Distance<Nearest){Nearest=Distance;Target=*It;}}
    }
    if(!Target.IsValid()){ClearFocus(EAIFocusPriority::Gameplay);return false;}
    if(auto* Player=UGameplayStatics::GetPlayerPawn(GetWorld(),0);!Player||FVector::DistSquared(Player->GetActorLocation(),Target->GetActorLocation())>FMath::Square(4500.f))
    {Target.Reset();return false;}
    SetFocus(Target.Get());const float Distance=FVector::Distance(NPC->GetActorLocation(),Target->GetActorLocation());
    const float Range=FMath::Max(120.f,ASC->GetNormalAttackRangeCm());
    if(Distance>Range*.9f||!LineOfSightTo(Target.Get())){NPC->GetCharacterMovement()->bOrientRotationToMovement=true;MoveToActor(Target.Get(),FMath::Max(50.f,Range*.7f),false);return true;}
    StopMovement();NPC->GetCharacterMovement()->StopMovementImmediately();NPC->GetCharacterMovement()->bOrientRotationToMovement=false;
    const FRotator Facing=(Target->GetActorLocation()-NPC->GetActorLocation()).GetSafeNormal2D().Rotation();SetControlRotation(Facing);NPC->SetActorRotation(Facing);
    const auto Snapshot=State->GetSnapshot(NPC->GetCharacterID());FICDefinitionResult R;
    const auto* Base=ASC->Definitions()->Find<FICRecruitCombatRow>(NPC->GetNPCDefinition().RecruitCombatID,R);
    if(Base&&Snapshot.bAutoSkillsEnabled){const auto Result=ASC->RequestAction(TEXT("Skill"),Base->UniqueSkillID,Target.Get());if(Result.bSuccess)return true;}
    ASC->RequestAction(TEXT("Attack"),NAME_None,Target.Get());return true;
}
void AICAIController::SetInteractionHold(bool bHold,AActor* FaceTarget)
{
    IC_TRACE_FUNCTION();
    if (bInteractionHold == bHold) return;
    bInteractionHold = bHold;
    auto* Path = GetPathFollowingComponent();
    if (bHold)
    {
        if (ScheduleRunner->IsRunning()) ScheduleRunner->PauseLogic(TEXT("Dialogue"));
        if (Path && (Path->GetStatus() == EPathFollowingStatus::Moving || Path->GetStatus() == EPathFollowingStatus::Waiting))
        {
            DialogueMoveRequest = Path->GetCurrentRequestId();
            Path->PauseMove(DialogueMoveRequest);
        }
        if (FaceTarget) SetFocus(FaceTarget);
        else ClearFocus(EAIFocusPriority::Gameplay);
        return;
    }

    ClearFocus(EAIFocusPriority::Gameplay);
    if (Path && DialogueMoveRequest.IsValid() && Path->GetCurrentRequestId() == DialogueMoveRequest)
        Path->ResumeMove(DialogueMoveRequest);
    DialogueMoveRequest = FAIRequestID::InvalidRequest;
    if (ScheduleRunner->IsPaused()) ScheduleRunner->ResumeLogic(TEXT("Dialogue"));
}
void AICAIController::RestoreScheduleFacing()
{
    IC_TRACE_FUNCTION();
    auto* NPC=Cast<AICNPCBase>(GetPawn());
    auto* D=GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    auto* T=GetGameInstance()?GetGameInstance()->GetSubsystem<UICTimeSubsystem>():nullptr;
    auto* Spawns=GetWorld()?GetWorld()->GetSubsystem<UICSpawnSubsystem>():nullptr;
    if(!NPC||!D||!T||!Spawns)return;
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State || State->GetSnapshot(NPC->GetCharacterID()).Mode != EICCharacterMode::Scheduled) return;

    FICDefinitionResult R;
    const auto* Schedule=D->Find<FICScheduleRow>(NPC->GetNPCDefinition().ScheduleID,R);
    const auto* Segment = Schedule ? UICNPCScheduleLibrary::FindActiveSegment(*Schedule, T->GetClock().GameMinute) : nullptr;
    FTransform Anchor;
    if (!Segment || !Spawns->ResolveLoadedAnchor(Segment->DestinationAnchorID, Anchor)) return;
    NPC->GetCharacterMovement()->StopMovementImmediately();
    NPC->GetCharacterMovement()->bOrientRotationToMovement=false;
    SetControlRotation(Anchor.Rotator());
    NPC->SetActorRotation(Anchor.Rotator());
}
bool AICAIController::RequestHomeBehaviorMove(const FVector& Goal, float AcceptanceRadiusCm)
{
    if (!GetPawn() || bInteractionHold) return false;
    if (AICCharacterBase* ControlledCharacter = Cast<AICCharacterBase>(GetPawn()))
        ControlledCharacter->GetCharacterMovement()->bOrientRotationToMovement = true;
    return HasActivePathTo(*this, Goal) || MoveToLocation(Goal, FMath::Max(10.f, AcceptanceRadiusCm), true, true, true, false, GetNonCompanionNavigationFilter()) != EPathFollowingRequestResult::Failed;
}
void AICAIController::StopHomeBehaviorMove()
{
    StopMovement();
    if (AICCharacterBase* ControlledCharacter = Cast<AICCharacterBase>(GetPawn())) ControlledCharacter->GetCharacterMovement()->StopMovementImmediately();
}
void AICAIController::FaceHomeBehavior(const FRotator& Facing)
{
    if (AICCharacterBase* ControlledCharacter = Cast<AICCharacterBase>(GetPawn()))
    {
        ControlledCharacter->GetCharacterMovement()->bOrientRotationToMovement = false;
        SetControlRotation(Facing);
        ControlledCharacter->SetActorRotation(Facing);
    }
}
void AICAIController::OnUnPossess() { IC_TRACE_FUNCTION();StopExecution();Super::OnUnPossess(); }
bool AICAIController::TryRecoverCompanion(bool bPathFailure)
{
    auto* NPC = Cast<AICNPCBase>(GetPawn());
    auto* GI = GetGameInstance();
    auto* State = GI ? GI->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    auto* Definitions = GI ? GI->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    auto* Player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    const auto* Member = State && NPC ? State->GetStoredCharacter(NPC->GetCharacterID()) : nullptr;
    if (!Member || !Player || bInteractionHold || Member->Kind != EICCharacterKind::Recruitable
        || Member->Mode != EICCharacterMode::Companion || Member->PartySlot < 0 || Member->IsDowned()) return false;
    if (auto* ASC = NPC->GetICAbilitySystem(); ASC && !ASC->IsAlive()) return false;
    FICDefinitionResult Result;
    const auto* Rules = Definitions ? Definitions->Find<FICPartySettingsRow>(TEXT("CFG_PARTY_001"), Result) : nullptr;
    const double Distance = Rules ? Rules->RecoveryDistanceCm : 2000.;
    const double Separation=FVector::DistSquared(NPC->GetActorLocation(),Player->GetActorLocation());
    if (Distance<=0 || Separation<=FMath::Square(bPathFailure?350.:Distance))return false;
    auto* Spawns = GetWorld()->GetSubsystem<UICSpawnSubsystem>();
    FTransform Placement;
    if (!Spawns || !Spawns->FindSafePartyPlacement(NPC->GetCharacterID(), Placement)) return false;
    if(auto* ASC=NPC->GetICAbilitySystem())ASC->CancelAction();
    Target.Reset();OrderedTarget.Reset();ClearFocus(EAIFocusPriority::Gameplay);
    StopMovement();
    NPC->GetCharacterMovement()->StopMovementImmediately();
    if (!NPC->TeleportTo(Placement.GetLocation(), Placement.Rotator())) return false;
    ResetCompanionFollow();bRegrouping=true;
    IICStateParticipant::Execute_FlushToWorldState(NPC, State);
    UE_LOG(LogICCore, Log, TEXT("[Party.Recovered] NPC=%s PathFailure=%d Position=%s"), *NPC->GetCharacterID().ToString(),bPathFailure,*Placement.GetLocation().ToString());
    return true;
}

// 매 프레임 호출될 수 있는 AI 진입점이지만 여기서 항상 같은 판단을 반복하지는 않습니다.
// 몹의 활동 여부와 다음 판단 시각을 확인하고 이동과 전투를 필요한 때에만 갱신합니다.
void AICAIController::Tick(float DeltaSeconds)
{
    IC_TRACE_FUNCTION();Super::Tick(DeltaSeconds);if(!bExecutionReady)return;auto* T=GetGameInstance()?GetGameInstance()->GetSubsystem<UICTimeSubsystem>():nullptr;
    if(!T||!T->IsRunning())return;
    if(!bUsesAuthoredTree&&T->GetClock().PlaySecond>=NextDecisionAt)
    {
        auto* NPC=Cast<AICNPCBase>(GetPawn());auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
        const auto* Member=State&&NPC?State->GetStoredCharacter(NPC->GetCharacterID()):nullptr;
        const auto* Enemy = Cast<AICEnemyBase>(GetPawn());
        const double DecisionInterval = Enemy && Enemy->UsesReducedIdleUpdate()
            ? AICEnemyBase::DistantIdleAIInterval
            : (Member && Member->Mode == EICCharacterMode::Companion ? .1 : .25);
        NextDecisionAt = T->GetClock().PlaySecond + DecisionInterval;
        Decide();
    }
    if(T->IsRunning())
        if(auto* Enemy=Cast<AICEnemyBase>(GetPawn());Enemy&&!Enemy->IsReturning()&&Enemy->GetICAbilitySystem()&&Enemy->GetICAbilitySystem()->IsAlive()&&Target.IsValid()&&Enemy->IsHostileTo(Target.Get()))
            if(auto* TargetASC=Target->GetICAbilitySystem();TargetASC&&TargetASC->IsAlive())
            {Enemy->GetICAbilitySystem()->MarkCombat();TargetASC->MarkCombat();}
}
void AICAIController::Decide()
{
    IC_TRACE_FUNCTION();auto* C=Cast<AICCharacterBase>(GetPawn());if(!C)return;auto* ASC=C->GetICAbilitySystem();auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();auto* S=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();auto* T=GetGameInstance()->GetSubsystem<UICTimeSubsystem>();FICDefinitionResult R;
    if(auto* NPC=Cast<AICNPCBase>(C))
    {
        if (!NPC->IsRoutineUnlocked()) { StopMovement(); return; }
        if(bInteractionHold){StopMovement();return;}
        const auto State=S->GetSnapshot(C->GetCharacterID());if(State.IsDowned()){StopExecution();return;}
        if(State.Mode==EICCharacterMode::Companion){DecideCompanionFollow(NPC);return;}
        if (UICNPCHomeBehaviorComponent* HomeBehavior = NPC->GetHomeBehavior(); HomeBehavior && HomeBehavior->TickBehavior(*this)) return;
        constexpr float ArrivalDistanceCm=150.f;
        FVector Goal;FRotator GoalRotation=FRotator::ZeroRotator;bool HasGoal=false;
        {
            const auto* Schedule = D->Find<FICScheduleRow>(NPC->GetNPCDefinition().ScheduleID, R);
            const auto* Segment = Schedule ? UICNPCScheduleLibrary::FindActiveSegment(*Schedule, T->GetClock().GameMinute) : nullptr;
            FTransform Anchor;
            HasGoal = Segment && GetWorld()->GetSubsystem<UICSpawnSubsystem>()->ResolveLoadedAnchor(Segment->DestinationAnchorID, Anchor);
            if (HasGoal)
            {
                Goal = Anchor.GetLocation();
                GoalRotation = Anchor.Rotator();
                if (State.CurrentAnchorID != Segment->DestinationAnchorID &&
                    FVector::DistSquared(C->GetActorLocation(), Goal) <= FMath::Square(ArrivalDistanceCm))
                {
                    auto Updated = State;
                    Updated.CurrentAnchorID = Segment->DestinationAnchorID;
                    S->SetCharacterState(Updated);
                }
            }
        }
        if(HasGoal&&FVector::DistSquared(C->GetActorLocation(),Goal)>FMath::Square(ArrivalDistanceCm))
        {

            C->GetCharacterMovement()->bOrientRotationToMovement=true;
            if (!HasActivePathTo(*this, Goal))
                MoveToLocation(Goal, 100.f, true, true, true, false, GetNonCompanionNavigationFilter());
        }
        else
        {
            StopMovement();
            if(HasGoal)
            {
                C->GetCharacterMovement()->StopMovementImmediately();
                C->GetCharacterMovement()->bOrientRotationToMovement=false;
                SetControlRotation(GoalRotation);
                C->SetActorRotation(GoalRotation);
            }
        }
        return;
    }
    auto* Enemy=Cast<AICEnemyBase>(C);if(!Enemy||!ASC||!ASC->IsAlive())return;const auto& M=Enemy->GetMonsterDefinition();
    const bool bOutsideReturnBoundary = Enemy->IsOutsidePursuitArea(C->GetActorLocation());
    if(Enemy->ShouldBeginReturnAfterGrace(bOutsideReturnBoundary))Enemy->BeginReturn();
    bool bCanSeeTarget = false;
    SetMonsterBehaviorTarget(SelectMonsterAggroTarget(Target.Get(), bCanSeeTarget, true));
    if(Enemy->IsReturning())
    {Target.Reset();ClearFocus(EAIFocusPriority::Gameplay);if(FVector::DistSquared(C->GetActorLocation(),Enemy->GetOrigin())<=FMath::Square(FMath::Max(50.,M.ReturnAcceptanceRadiusCm))){StopMovement();Enemy->FinishReturn();}else MoveToLocation(Enemy->GetOrigin(),FMath::Max(20.,M.ReturnAcceptanceRadiusCm*.6),false,true,true,false,GetNonCompanionNavigationFilter());return;}
    if(!Target.IsValid())
    {
        StopMovement();ClearFocus(EAIFocusPriority::Gameplay);
        FVector InvestigationGoal;
        if (HasMonsterAggroMemory() && GetMonsterInvestigationGoal(InvestigationGoal))
        {
            if (FVector::DistSquared(C->GetActorLocation(), InvestigationGoal) > FMath::Square(75.0))
                MoveToLocation(InvestigationGoal, 50.f, false, true, true, false, GetNonCompanionNavigationFilter());
            return;
        }
        const bool bOutsideReturnAcceptance = FVector::DistSquared(C->GetActorLocation(), Enemy->GetOrigin())
            > FMath::Square(FMath::Max(50.0, M.ReturnAcceptanceRadiusCm));
        if(Enemy->ShouldBeginReturnAfterGrace(bOutsideReturnAcceptance, true))Enemy->BeginReturn();
        return;
    }
    Enemy->ShouldBeginReturnAfterGrace(false, true);
    const double Distance = FVector::Distance(C->GetActorLocation(), Target->GetActorLocation());
    if (!bCanSeeTarget || Distance > Enemy->GetAttackRangeCm())
    {
        ClearFocus(EAIFocusPriority::Gameplay);
        if (GetMoveStatus() == EPathFollowingStatus::Idle || GetPathFollowingComponent()->GetMoveGoal() != Target.Get())
            MoveToActor(Target.Get(), 20.f, false, true, false, GetNonCompanionNavigationFilter());
        return;
    }
    SetFocus(Target.Get());
    StopMovement();
    C->GetCharacterMovement()->StopMovementImmediately();
    const FVector Facing=(Target->GetActorLocation()-C->GetActorLocation()).GetSafeNormal2D();
    if(!Facing.IsNearlyZero())
    {
        const FRotator Rotation(0,Facing.Rotation().Yaw,0);
        SetControlRotation(Rotation);C->SetActorRotation(Rotation);
    }
    TArray<const FICMonsterSkillChoice*> Choices;double Weight=0;for(const auto& Choice:M.Skills)if(Choice.Weight>0&&ASC->Conditions(Choice.Conditions,Target->GetICAbilitySystem())){const auto* Skill=D->Find<FICSkillRow>(Choice.SkillID,R);if(Skill&&ASC->Capture().MP>=Skill->MPCost&&T->GetClock().PlaySecond>=ASC->Capture().Combat.SkillReadyAtPlaySecond.FindRef(Choice.SkillID)){Choices.Add(&Choice);Weight+=Choice.Weight;}}
    if(Weight>0){double Roll=FMath::FRand()*Weight;for(const auto* Choice:Choices){Roll-=Choice->Weight;if(Roll<=0){ASC->RequestAction(TEXT("Skill"),Choice->SkillID,Target.Get());return;}}}
    ASC->RequestAction(TEXT("Attack"),NAME_None,Target.Get());NextDecisionAt=T->GetClock().PlaySecond+FMath::Max(.25,M.AttackIntervalPlaySeconds);
}

