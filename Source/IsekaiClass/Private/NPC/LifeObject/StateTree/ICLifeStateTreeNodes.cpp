// 주민 생활 스케줄을 실제 이동·사용 행동으로 연결하는 상태 트리 작업입니다.
// 진행 중인지, 끝났는지, 다른 상태로 넘어가야 하는지를 트리에 알려 줍니다.

#include "NPC/LifeObject/StateTree/ICLifeStateTreeNodes.h"

#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "StateTreeExecutionContext.h"
#include "AIController.h"
#include "AI/ICAIController.h"
#include "AITypes.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "NavigationData.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Debug/ICLog.h"

namespace ICLifeNodes
{
    static UICLifeObjectUserComponent* GetUser(const AAIController* AI)
    {
        const APawn* Pawn = AI ? AI->GetPawn() : nullptr;
        return Pawn ? Pawn->FindComponentByClass<UICLifeObjectUserComponent>() : nullptr;
    }

    static void SetOrientToMovement(const AAIController* AI, bool bOrient)
    {
        if (const ACharacter* Character = AI ? Cast<ACharacter>(AI->GetPawn()) : nullptr)
            if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement()) Movement->bOrientRotationToMovement = bOrient;
    }

    static void StopIfMoving(AAIController* AI)
    {
        if (AI && AI->GetMoveStatus() != EPathFollowingStatus::Idle) AI->StopMovement();
    }

    static void FaceRotation(AAIController* AI, const FRotator& Rotation)
    {
        APawn* Pawn = AI ? AI->GetPawn() : nullptr;
        if (!Pawn) return;
        const FRotator Yaw(0.0, Rotation.Yaw, 0.0);
        SetOrientToMovement(AI, false);
        AI->SetControlRotation(Yaw);
        Pawn->SetActorRotation(Yaw);
    }

    // 화면 밖이라도 마지막 복구 기회 전에는 다른 접근 방향을 먼저 시도한다.
    static bool ShouldWalkAgain(bool bVisible, int32 Failures, int32 Limit)
    {
        return bVisible || Failures < Limit;
    }

    static FVector ApproachPoint(const FVector& Origin, const FVector& Slot, double Radius, int32 Failures)
    {
        if (Failures <= 0) return Slot;
        const FVector Side = (Origin - Slot).GetSafeNormal2D();
        return Slot + Side.RotateAngleAxis(Failures % 2 ? 60. : -60., FVector::UpVector) * (Radius * .65);
    }

    static EPathFollowingRequestResult::Type MoveTo(AAIController* AI, const FVector& Goal, float AcceptanceRadius, bool bPrecise = false)
    {
        SetOrientToMovement(AI, true);
        FAIMoveRequest Request(Goal);
        Request.SetAcceptanceRadius(AcceptanceRadius);
        if (bPrecise) Request.SetReachTestIncludesAgentRadius(false);
        Request.SetUsePathfinding(true);
        // 가구 중심까지 길이 이어지지 않아도 사용 반경 안에 들어오면 작업할 수 있다.
        // 최종 성공 여부는 경로의 길이가 아니라 IsAtClaimedSlot에서 판정한다.
        Request.SetAllowPartialPath(true);
        Request.SetProjectGoalLocation(true);
        Request.SetCanStrafe(false);
        if (const AICAIController* ICController = Cast<AICAIController>(AI))
            Request.SetNavigationFilter(ICController->GetNonCompanionNavigationFilter());
        return AI->MoveTo(Request).Code;
    }
}

// ============================================================ 조건

bool FICSTCondition_LifeShouldHold::TestCondition(FStateTreeExecutionContext& Context) const
{
    const FInstanceDataType& Data = Context.GetInstanceData(*this);
    const UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    const bool bResult = !User || User->ShouldHoldLife();
    return bResult != bInvert;
}

bool FICSTCondition_LifeWantsObject::TestCondition(FStateTreeExecutionContext& Context) const
{
    const FInstanceDataType& Data = Context.GetInstanceData(*this);
    const UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    const bool bResult = User && User->GetRoutineRef().WantsObject();
    return bResult != bInvert;
}

bool FICSTCondition_LifeIsAtSlot::TestCondition(FStateTreeExecutionContext& Context) const
{
    const FInstanceDataType& Data = Context.GetInstanceData(*this);
    const UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    const bool bResult = User && User->IsAtClaimedSlot(ExtraToleranceCm);
    return bResult != bInvert;
}

// ============================================================ Hold

EStateTreeRunStatus FICSTTask_LifeHold::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User) return EStateTreeRunStatus::Failed;
    User->ReleaseAll(TEXT("Hold"));
    ICLifeNodes::StopIfMoving(Data.AIController);
    User->Say(FString::Printf(TEXT("[생활] %s 생활 행동 중단(대화/모드 변경)"), *User->GetUserID().ToString()), FColor::Orange);
    return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FICSTTask_LifeHold::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    const UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User) return EStateTreeRunStatus::Failed;
    return User->ShouldHoldLife() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
}

// ============================================================ Watch Routine

EStateTreeRunStatus FICSTTask_LifeWatchRoutine::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User) return EStateTreeRunStatus::Failed;
    // 이 상태로 새로 들어왔다는 것 자체가 재계산이므로 이전 요청은 소모한다.
    User->ConsumeRescheduleRequest();
    User->RefreshRoutine(true);
    const FICLifeRoutine& Routine = User->GetRoutineRef();
    Data.SegmentID = Routine.SegmentID;
    Data.ActivityTag = Routine.ActivityTag;
    User->Say(FString::Printf(TEXT("[생활] %s 일과: %s (%s, 앵커 %s)"), *User->GetUserID().ToString(),
        *Routine.SegmentID.ToString(), Routine.ActivityTag.IsValid() ? *Routine.ActivityTag.ToString() : TEXT("오브젝트 없음"),
        *Routine.DestinationAnchorID.ToString()), FColor::White);
    return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FICSTTask_LifeWatchRoutine::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User) return EStateTreeRunStatus::Failed;
    if (User->ShouldHoldLife()) return EStateTreeRunStatus::Succeeded;
    if (const FName Reason = User->ConsumeRescheduleRequest(); !Reason.IsNone())
    {
        UE_LOG(LogICLifeObject, Log, TEXT("[Life.Reschedule] NPC=%s Reason=%s"), *User->GetUserID().ToString(), *Reason.ToString());
        return EStateTreeRunStatus::Succeeded;
    }
    if (User->RefreshRoutine()) return EStateTreeRunStatus::Succeeded; // 시간표 구간 종료
    return EStateTreeRunStatus::Running;
}

// ============================================================ Find

FICSTTask_LifeFindObject::FICSTTask_LifeFindObject()
{
    bShouldCallTick = false;
}

EStateTreeRunStatus FICSTTask_LifeFindObject::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User) return EStateTreeRunStatus::Failed;
    Data.CandidateCount = User->FindCandidates();
    return Data.CandidateCount > 0 ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
}

// ============================================================ Reserve

FICSTTask_LifeReserveSlot::FICSTTask_LifeReserveSlot()
{
    // 같은 상태로 다시 선택돼도(Sustained) 예약을 풀었다 다시 잡지 않는다.
    bShouldStateChangeOnReselect = false;
}

EStateTreeRunStatus FICSTTask_LifeReserveSlot::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User) return EStateTreeRunStatus::Failed;
    if (User->GetCandidates().IsEmpty()) User->FindCandidates();
    // 후보를 점수순으로 시도한다. 다른 NPC가 먼저 잡은 슬롯은 건너뛰고 다음 후보를 잡는다.
    return User->ClaimBestCandidate() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

// NPC가 쓸 수 있는 생활 오브젝트 자리를 확인하고 예약하는 단계입니다.
// 다른 NPC가 사용하고 있는 경우를 점검해서 다음 이동이나 다시 시도할 흐름으로 이어집니다.
EStateTreeRunStatus FICSTTask_LifeReserveSlot::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    const UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    return User && User->HasClaim() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

void FICSTTask_LifeReserveSlot::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    if (!bReleaseOnExit) return;
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    if (UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController)) User->ReleaseAll(TEXT("StateExit"));
}

// ============================================================ Move

// 정적 내비게이션에는 통로가 있어도 침대나 책장이 캡슐을 가로막을 수 있다.
// 정체가 확인될 때만 양쪽 바닥을 검사한다. 충돌과 이동 필터는 그대로 유지한다.
static bool ICTryLifeSideStep(AAIController* AI, const FVector& Goal, int32 Attempt)
{
    auto* Walker=Cast<ACharacter>(AI->GetPawn());
    if (!Walker) return false;
    auto* World=Walker->GetWorld();
    auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
    const auto* Mesh=Nav ? Nav->GetNavDataForProps(Walker->GetNavAgentPropertiesRef()) : nullptr;
    if (!Mesh) return false;
    const auto* Controller=Cast<AICAIController>(AI);
    const FSharedConstNavQueryFilter Filter=Controller ?
        UNavigationQueryFilter::GetQueryFilter(*Mesh,Walker,Controller->GetNonCompanionNavigationFilter()) : nullptr;
    const FVector At=Walker->GetActorLocation();
    const FVector Forward=(Goal-At).GetSafeNormal2D();
    const auto* Capsule=Walker->GetCapsuleComponent();
    const float Radius=Capsule->GetScaledCapsuleRadius();
    const float HalfHeight=Capsule->GetScaledCapsuleHalfHeight();
    const auto Shape=FCollisionShape::MakeCapsule(FMath::Max(1.f,Radius-2.f),HalfHeight-4.f);
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(Walker);
    const auto Clear=[&](const FVector& A,const FVector& B)
    {
        return !World->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Shape,Params);
    };
    FHitResult Obstacle;
    const bool bObstructed=World->SweepSingleByChannel(Obstacle,At,At+Forward*150.,FQuat::Identity,ECC_Pawn,Shape,Params);
    // 경로가 꺾이는 지점은 슬롯을 향한 직선만 검사하면 실제 장애물을 놓친다.
    const FVector Away=Obstacle.Normal.GetSafeNormal2D();
    const FVector Feet=At-FVector(0.,0.,HalfHeight);
    FVector Best=At;
    double BestScore=-DBL_MAX;
    for (const double Angle : {45.,-45.,80.,-80.,115.,-115.,150.,-150.,180.})
    {
        const FVector Direction=Forward.RotateAngleAxis(Angle*(Attempt==1?1.:-1.), FVector::UpVector);
        FNavLocation Floor;
        FVector Hit;
        if (!Nav->ProjectPointToNavigation(Feet+Direction*165.,Floor,FVector(45.,45.,65.),Mesh,Filter)
            || Mesh->Raycast(Feet,Floor.Location,Hit,Filter,Walker)) continue;
        const FVector End=Floor.Location+FVector(0.,0.,HalfHeight);
        // 접촉 중인 첫 지점의 겹침은 바깥쪽으로만 빠져나갈 수 있다. 실제 캡슐 충돌은 항상 켜져 있다.
        if (!Clear(At,End))
        {
            if (!bObstructed || FVector::DotProduct(Direction,Away)<.15 ||
                !Clear(At+Direction*(Radius+10.),End)) continue;
        }
        const double Score=FVector::DotProduct(Forward,End-At)+(Clear(End,End+Forward*180.)?400.:0.);
        if (Score>BestScore) { BestScore=Score; Best=Floor.Location; }
    }
    if (BestScore==-DBL_MAX)
    {
        UE_LOG(LogICLifeObject,Verbose,TEXT("Life.NoDetour At=%s Obstacle=%s Away=%s"),*At.ToString(),*GetNameSafe(Obstacle.GetActor()),*Away.ToString());
        return false;
    }
    return AI->MoveToLocation(Best,15.f,false,false,false,false,nullptr,false)==EPathFollowingRequestResult::RequestSuccessful;
}

static EPathFollowingRequestResult::Type ICRequestLifeApproach(AAIController* AI,
    UICLifeObjectUserComponent* User, const FTransform& Slot, float AcceptanceRadiusCm, int32 Retry)
{
    FVector Goal = Slot.GetLocation();
    // 앉는 지점은 의자 안에 있어 기본 길찾기 투영 범위를 벗어날 수 있습니다.
    // 예약 좌표는 보존하고 실제로 설 수 있는 가장 가까운 바닥까지만 걷습니다.
    bool bProjected = false;
    float StopRadius = AcceptanceRadiusCm;
    APawn* Walker = AI->GetPawn();
    if (Walker && User->ArrivalRadiusCm > 5.f)
    {
        auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Walker->GetWorld());
        const auto* Mesh = Nav ? Nav->GetNavDataForProps(Walker->GetNavAgentPropertiesRef()) : nullptr;
        if (Mesh)
        {
            const auto* Controller = Cast<AICAIController>(AI);
            const FSharedConstNavQueryFilter Filter = Controller
                ? UNavigationQueryFilter::GetQueryFilter(*Mesh, Walker, Controller->GetNonCompanionNavigationFilter()) : nullptr;
            const double Radius = User->ArrivalRadiusCm;

            const FVector Aim = ICLifeNodes::ApproachPoint(Walker->GetActorLocation(), Goal, Radius, Retry);
            FNavLocation Point;
            if (Nav->ProjectPointToNavigation(Aim, Point, FVector(Radius,Radius,100.), Mesh, Filter))
            {
                const double Offset = FVector::Dist2D(Goal, Point.Location);
                if (Offset <= Radius - 5. && FMath::Abs(Goal.Z-Point.Location.Z) <= 100.)
                {
                    bProjected = true;
                    StopRadius = FMath::Min(AcceptanceRadiusCm, float(Radius - Offset - 2.));
                    Goal = Point.Location;
                    UE_LOG(LogICLifeObject, Verbose, TEXT("Life.Approach NPC=%s Object=%s Offset=%.1f Stop=%.1f"),
                        *User->GetUserID().ToString(), *GetNameSafe(User->GetClaimedObject()), Offset, StopRadius);
                }
            }
        }
    }
    // 대체점이 메시 바깥이면 원래의 슬롯에 무리하게 이동 요청하지 않는다.
    if (Retry && !bProjected) return EPathFollowingRequestResult::Failed;
    return ICLifeNodes::MoveTo(AI, Goal, StopRadius, bProjected);
}

EStateTreeRunStatus FICSTTask_LifeMoveToSlot::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    FTransform Slot;
    if (!User || !Data.AIController || !User->HasClaim() || !User->GetClaimTransform(Slot)) return EStateTreeRunStatus::Failed;
    if (User->IsAtClaimedSlot())
    {
        User->ResetMoveFailures();
        return EStateTreeRunStatus::Succeeded;
    }

    Data.StartPlaySecond = User->GetPlaySecond();
    APawn* Walker=Data.AIController->GetPawn();
    if (!Walker) return EStateTreeRunStatus::Failed;
    User->StartApproach(Walker->GetActorLocation(),Data.StartPlaySecond);
    const auto Result = ICRequestLifeApproach(Data.AIController,User,Slot,AcceptanceRadiusCm,User->GetMoveFailureCount());
    const FVector Goal = Slot.GetLocation();
    if (Result == EPathFollowingRequestResult::AlreadyAtGoal && User->IsAtClaimedSlot())
    {
        User->ResetMoveFailures();
        return EStateTreeRunStatus::Succeeded;
    }
    if (Result != EPathFollowingRequestResult::RequestSuccessful)
    {
        if (APawn* Pawn = Data.AIController->GetPawn())
        {
            if (auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Pawn->GetWorld()))
            {
                FNavLocation Start, End;
                const auto* Mesh = Nav->GetNavDataForProps(Pawn->GetNavAgentPropertiesRef());
                const bool bStart = Nav->ProjectPointToNavigation(Pawn->GetActorLocation(),Start,FVector(300,300,400),Mesh);
                const bool bEnd = Nav->ProjectPointToNavigation(Goal,End,FVector(300,300,400),Mesh);
                UE_LOG(LogICLifeObject, Verbose, TEXT("SeatDiagnosis NPC=%s at=%s slot=%s goal=%s startNav=%d %s endNav=%d %s"),
                    *User->GetUserID().ToString(),*Pawn->GetActorLocation().ToString(),*Slot.GetLocation().ToString(),*Goal.ToString(),
                    bStart,*Start.Location.ToString(),bEnd,*End.Location.ToString());
            }
        }
        const int32 Failures = User->NoteMoveFailure();
        UE_LOG(LogICLifeObject, Warning, TEXT("[Life.MoveFailed] NPC=%s Object=%s Reason=RequestFailed Failures=%d"),
            *User->GetUserID().ToString(), User->GetClaimedObject() ? *User->GetClaimedObject()->GetDebugID().ToString() : TEXT("?"), Failures);
        return EStateTreeRunStatus::Failed;
    }
    return EStateTreeRunStatus::Running;
}

// 예약한 위치로 NPC가 실제로 이동하는 상태를 추적합니다.
// 도착해야 그 자리에서 행동을 시작하며, 이동에 실패하면 이후 복구 동작으로 넘길 수 있습니다.
EStateTreeRunStatus FICSTTask_LifeMoveToSlot::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User || !Data.AIController || !User->HasClaim()) return EStateTreeRunStatus::Failed;

    if (User->IsAtClaimedSlot())
    {
        ICLifeNodes::StopIfMoving(Data.AIController);
        User->ResetMoveFailures();
        return EStateTreeRunStatus::Succeeded;
    }

    const bool bIdle = Data.AIController->GetMoveStatus() == EPathFollowingStatus::Idle;
    const double Now = User->GetPlaySecond();
    if (bIdle && User->bTakingSideStep && Now-Data.StartPlaySecond < TimeoutPlaySeconds)
    {
        User->bTakingSideStep=false;
        FTransform Destination;
        if (User->GetClaimTransform(Destination) &&
            ICRequestLifeApproach(Data.AIController,User,Destination,AcceptanceRadiusCm,0)==EPathFollowingRequestResult::RequestSuccessful)
            return EStateTreeRunStatus::Running;
    }
    if (bIdle && User->IsAtClaimedSlot(User->ArrivalRadiusCm * 0.5f))
    {
        User->ResetMoveFailures();
        return EStateTreeRunStatus::Succeeded;
    }
    if (APawn* Pawn = Data.AIController->GetPawn(); Pawn && Now-Data.StartPlaySecond < TimeoutPlaySeconds)
    {
        const int32 Attempt = User->NextApproachAttempt(Pawn->GetActorLocation(),Now,bIdle);
        FTransform Destination;
        if (Attempt && User->GetClaimTransform(Destination))
        {
            User->bTakingSideStep=ICTryLifeSideStep(Data.AIController,Destination.GetLocation(),Attempt);
            if (User->bTakingSideStep)
            {
                UE_LOG(LogICLifeObject,Log,TEXT("[Life.SideStep] NPC=%s Attempt=%d"),*User->GetUserID().ToString(),Attempt);
                return EStateTreeRunStatus::Running;
            }
            const auto Request = ICRequestLifeApproach(Data.AIController,User,Destination,AcceptanceRadiusCm,Attempt);
            UE_LOG(LogICLifeObject, Log, TEXT("[Life.LocalReplan] NPC=%s Attempt=%d Started=%d"),
                *User->GetUserID().ToString(),Attempt,Request==EPathFollowingRequestResult::RequestSuccessful);
            if (Request == EPathFollowingRequestResult::RequestSuccessful) return EStateTreeRunStatus::Running;
            if (Request == EPathFollowingRequestResult::AlreadyAtGoal && User->IsAtClaimedSlot())
            {
                User->ResetMoveFailures();
                return EStateTreeRunStatus::Succeeded;
            }
        }
    }
    const TCHAR* FailReason = nullptr;
    if (Data.AIController->GetMoveStatus() == EPathFollowingStatus::Idle)
    {
        FTransform Slot;
        if (User->GetClaimTransform(Slot) && Data.AIController->GetPawn())
        {
            const FVector At = Data.AIController->GetPawn()->GetActorLocation();
#if WITH_DEV_AUTOMATION_TESTS
            if (FParse::Param(FCommandLine::Get(),TEXT("ICLifeRouteQA")))
            {
                APawn* Agent = Data.AIController->GetPawn();
                FHitResult Hit;
                FCollisionQueryParams Params;
                Params.AddIgnoredActor(Agent);
                const FVector End(Slot.GetLocation().X,Slot.GetLocation().Y,At.Z);
                Agent->GetWorld()->SweepSingleByChannel(Hit, At, End, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(32.f, 60.f),Params);
                UE_LOG(LogICLifeObject,Display,TEXT("[Life.Probe] %s Hit=%s Comp=%s mesh=%s at=%s normal=%s"),
                    *User->GetUserID().ToString(),*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),
                    *GetNameSafe(Cast<UStaticMeshComponent>(Hit.GetComponent()) ? Cast<UStaticMeshComponent>(Hit.GetComponent())->GetStaticMesh() : nullptr),
                    *Hit.ImpactPoint.ToString(),*Hit.Normal.ToString());
            }
#endif
            UE_LOG(LogICLifeObject,Verbose,TEXT("[Life.PathStopped] NPC=%s at=%s goal=%s distance=%.1f"),
                *User->GetUserID().ToString(),*At.ToString(),*Slot.GetLocation().ToString(),FVector::Dist2D(At,Slot.GetLocation()));
        }
        FailReason = TEXT("PathEnded");
    }
    else if (User->GetPlaySecond() - Data.StartPlaySecond > TimeoutPlaySeconds)
    {
        FailReason = TEXT("Timeout");
    }

    if (FailReason)
    {
        const int32 Failures = User->NoteMoveFailure();
        UE_LOG(LogICLifeObject, Warning, TEXT("[Life.MoveFailed] NPC=%s Object=%s Reason=%s Failures=%d"),
            *User->GetUserID().ToString(), User->GetClaimedObject() ? *User->GetClaimedObject()->GetDebugID().ToString() : TEXT("?"), FailReason, Failures);
        return EStateTreeRunStatus::Failed;
    }
    return EStateTreeRunStatus::Running;
}

void FICSTTask_LifeMoveToSlot::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    ICLifeNodes::StopIfMoving(Data.AIController);
}

// ============================================================ Occupy

FICSTTask_LifeOccupySlot::FICSTTask_LifeOccupySlot()
{
    bShouldStateChangeOnReselect = false;
}

EStateTreeRunStatus FICSTTask_LifeOccupySlot::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User) return EStateTreeRunStatus::Failed;
    ICLifeNodes::StopIfMoving(Data.AIController);
    return User->BeginUse() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FICSTTask_LifeOccupySlot::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    const UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    return User && User->HasClaim() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

void FICSTTask_LifeOccupySlot::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    if (UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController)) User->EndUse();
}

// ============================================================ Animation

FICSTTask_LifePlayAnimation::FICSTTask_LifePlayAnimation()
{
    bShouldCallTick = false;
}

EStateTreeRunStatus FICSTTask_LifePlayAnimation::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User) return EStateTreeRunStatus::Failed;
    User->PlayPresentation(); // 애니메이션이 없어도 생활 행동은 계속 유지한다.
    return EStateTreeRunStatus::Running;
}

void FICSTTask_LifePlayAnimation::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    if (UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController)) User->StopPresentation();
}

// ============================================================ Release

FICSTTask_LifeReleaseSlot::FICSTTask_LifeReleaseSlot()
{
    bShouldCallTick = false;
}

EStateTreeRunStatus FICSTTask_LifeReleaseSlot::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    if (UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController)) User->ReleaseAll(Reason);
    return EStateTreeRunStatus::Succeeded;
}

// ============================================================ Recover

EStateTreeRunStatus FICSTTask_LifeRecoverPath::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User || !User->HasClaim()) return EStateTreeRunStatus::Failed;
    if (User->GetMoveFailureCount() > User->MaxMoveFailures)
    {
        UE_LOG(LogICLifeObject, Warning, TEXT("[Life.MoveGiveUp] NPC=%s Object=%s Failures=%d → 대체 행동"),
            *User->GetUserID().ToString(), User->GetClaimedObject() ? *User->GetClaimedObject()->GetDebugID().ToString() : TEXT("?"), User->GetMoveFailureCount());
        User->ReleaseAll(TEXT("MoveFailed"));
        return EStateTreeRunStatus::Failed;
    }
    Data.StartPlaySecond = User->GetPlaySecond();
    return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FICSTTask_LifeRecoverPath::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    APawn* Pawn = Data.AIController ? Data.AIController->GetPawn() : nullptr;
    if (!User || !Pawn || !User->HasClaim()) return EStateTreeRunStatus::Failed;

    const double Elapsed = User->GetPlaySecond() - Data.StartPlaySecond;
    const bool bVisible = Pawn->WasRecentlyRendered(0.25f);
    const FName ObjectID = User->GetClaimedObject() ? User->GetClaimedObject()->GetDebugID() : NAME_None;

    if (ICLifeNodes::ShouldWalkAgain(bVisible, User->GetMoveFailureCount(), User->MaxMoveFailures))
    {
        // 보이지 않는 주민은 셀이 내려가는 중일 수 있으므로 원래의 복구 대기 시간을 지킨다.
        const float Delay = bVisible ? RepathDelayPlaySeconds : OffscreenRecoveryPlaySeconds;
        if (Elapsed < Delay) return EStateTreeRunStatus::Running;
        UE_LOG(LogICLifeObject, Log, TEXT("[Life.PathRetry] NPC=%s Object=%s Anchor=%s Failures=%d"),
            *User->GetUserID().ToString(), *ObjectID.ToString(), *User->GetRoutineRef().DestinationAnchorID.ToString(), User->GetMoveFailureCount());
        return EStateTreeRunStatus::Succeeded; // → Move To Slot 재시도
    }

    if (Elapsed < OffscreenRecoveryPlaySeconds) return EStateTreeRunStatus::Running;
    // 대기 중 카메라가 돌아오면 위의 재탐색 분기로 간다. 이미 도착했다면 이동시킬 필요가 없다.
    if (User->IsAtClaimedSlot())
    {
        User->ResetMoveFailures();
        return EStateTreeRunStatus::Succeeded;
    }

    // 화면 밖: 안전한 목적지 앵커(없으면 슬롯)로 옮긴 뒤 다시 걸어가게 한다.
    FTransform Target;
    const bool bAnchor = User->ResolveAnchor(User->GetRoutineRef().DestinationAnchorID, Target);
    if (!bAnchor && !User->GetClaimTransform(Target)) return EStateTreeRunStatus::Failed;
    FVector Location = Target.GetLocation();
    if (!bAnchor)
        if (const ACharacter* Character = Cast<ACharacter>(Pawn))
            Location.Z += Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const bool bTeleported = Pawn->TeleportTo(Location, FRotator(0.0, Target.Rotator().Yaw, 0.0));
    UE_LOG(LogICLifeObject, Warning, TEXT("[Life.PathRecovered] NPC=%s Object=%s Target=%s Teleported=%d"),
        *User->GetUserID().ToString(), *ObjectID.ToString(), bAnchor ? *User->GetRoutineRef().DestinationAnchorID.ToString() : TEXT("Slot"), bTeleported ? 1 : 0);
    if (!bTeleported) User->ReleaseAll(TEXT("RecoveryFailed"));
    return bTeleported ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
}

// ============================================================ Wait At Anchor

EStateTreeRunStatus FICSTTask_LifeWaitAtAnchor::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User || !Data.AIController) return EStateTreeRunStatus::Failed;

    Data.bArrived = false;
    Data.NextRetryPlaySecond = User->GetPlaySecond() + User->RetryIntervalPlaySeconds;

    const FICLifeRoutine& Routine = User->GetRoutineRef();
    FTransform Anchor;
    if (User->ResolveAnchor(Routine.DestinationAnchorID, Anchor))
    {
        const EPathFollowingRequestResult::Type Result = ICLifeNodes::MoveTo(Data.AIController, Anchor.GetLocation(), 50.f);
        if (Result == EPathFollowingRequestResult::Failed)
            UE_LOG(LogICLifeObject, Warning, TEXT("[Life.AnchorMoveFailed] NPC=%s Anchor=%s"), *User->GetUserID().ToString(), *Routine.DestinationAnchorID.ToString());
    }
    else
    {
        Data.bArrived = true; // 앵커가 로드되지 않았으면 제자리에서 기다린다.
    }

    if (Routine.WantsObject())
    {
        User->Say(FString::Printf(TEXT("[생활] %s 빈 오브젝트 없음 → %s (%s)"), *User->GetUserID().ToString(),
            User->GetFallback() == EICLifeFallback::SleepOnFloor ? TEXT("바닥에서 수면") : TEXT("앵커에서 대기"),
            *Routine.ActivityTag.ToString()), FColor::Orange);
    }
    return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FICSTTask_LifeWaitAtAnchor::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController);
    if (!User || !Data.AIController) return EStateTreeRunStatus::Failed;
    const FICLifeRoutine& Routine = User->GetRoutineRef();

    if (!Data.bArrived)
    {
        FTransform Anchor;
        const bool bHasAnchor = User->ResolveAnchor(Routine.DestinationAnchorID, Anchor);
        const bool bClose = bHasAnchor && FVector::DistSquared2D(User->GetOwner()->GetActorLocation(), Anchor.GetLocation()) <= FMath::Square(User->ArrivalRadiusCm);
        if (!bHasAnchor || bClose || Data.AIController->GetMoveStatus() == EPathFollowingStatus::Idle)
        {
            Data.bArrived = true;
            ICLifeNodes::StopIfMoving(Data.AIController);
            if (bHasAnchor) ICLifeNodes::FaceRotation(Data.AIController, Anchor.Rotator());
            if (Routine.WantsObject() && User->GetFallback() == EICLifeFallback::SleepOnFloor)
            {
                User->SetFloorSleeping(true);
                User->Say(FString::Printf(TEXT("[생활] %s 바닥에서 잠듦"), *User->GetUserID().ToString()), FColor::Orange);
            }
        }
    }

    if (bRetryObjects && Routine.WantsObject() && User->GetPlaySecond() >= Data.NextRetryPlaySecond)
    {
        Data.NextRetryPlaySecond = User->GetPlaySecond() + User->RetryIntervalPlaySeconds;
        if (User->FindCandidates() > 0) return EStateTreeRunStatus::Succeeded; // → Find Object부터 다시
    }
    return EStateTreeRunStatus::Running;
}

void FICSTTask_LifeWaitAtAnchor::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    FInstanceDataType& Data = Context.GetInstanceData(*this);
    ICLifeNodes::StopIfMoving(Data.AIController);
    ICLifeNodes::SetOrientToMovement(Data.AIController, true);
    if (UICLifeObjectUserComponent* User = ICLifeNodes::GetUser(Data.AIController)) User->SetFloorSleeping(false);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICLifeApproachCheck, "IC.Interview.LifeApproach",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICLifeApproachCheck::RunTest(const FString&)
{
    const FVector Start(1000.,0.,100.), Slot(0.,0.,15.);
    const FVector Left = ICLifeNodes::ApproachPoint(Start,Slot,120.,1);
    const FVector Right = ICLifeNodes::ApproachPoint(Start,Slot,120.,2);
    TestTrue(TEXT("First request keeps slot"), ICLifeNodes::ApproachPoint(Start,Slot,120.,0).Equals(Slot));
    TestTrue(TEXT("Different sides"), Left.Y * Right.Y < 0.);
    TestTrue(TEXT("Inside arrival radius"), FVector::Dist(Left,Slot)<120. && FVector::Dist(Right,Slot)<120.);
    TestTrue(TEXT("First offscreen retry"), ICLifeNodes::ShouldWalkAgain(false,1,3));
    TestTrue(TEXT("Second offscreen retry"), ICLifeNodes::ShouldWalkAgain(false,2,3));
    TestFalse(TEXT("Final offscreen recovery"), ICLifeNodes::ShouldWalkAgain(false,3,3));
    TestTrue(TEXT("Never teleport while visible"), ICLifeNodes::ShouldWalkAgain(true,3,3));
    return true;
}
#endif
