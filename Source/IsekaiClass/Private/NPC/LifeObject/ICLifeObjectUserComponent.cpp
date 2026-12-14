// NPC가 생활 오브젝트를 찾아가 실제로 사용하는 과정을 맡습니다.
// 사용 위치에 도착하면 자세나 애니메이션을 맞추고, 사용이 끝나면 예약을 정리합니다.

#include "NPC/LifeObject/ICLifeObjectUserComponent.h"

#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NPC/LifeObject/ICLifeObjectSubsystem.h"
#include "NPC/LifeObject/ICLifeObjectBehaviorDefinition.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/Behavior/ICNPCHomeBehaviorComponent.h"
#include "NPC/Schedule/ICNPCScheduleLibrary.h"
#include "AI/ICAIController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/NPC/ICScheduleRow.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "SmartObjectSubsystem.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "AIController.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Debug/ICLog.h"

UICLifeObjectUserComponent::UICLifeObjectUserComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UICLifeObjectUserComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // NPC 파괴·언로드·레벨 이동 등 어떤 이유로 사라져도 예약을 남기지 않는다.
    ReleaseAll(TEXT("EndPlay"));
    Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------- 정보

AICNPCBase* UICLifeObjectUserComponent::GetNPC() const
{
    return Cast<AICNPCBase>(GetOwner());
}

AAIController* UICLifeObjectUserComponent::GetAIController() const
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    return Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
}

FName UICLifeObjectUserComponent::GetUserID() const
{
    if (const AICNPCBase* NPC = GetNPC())
    {
        const FName ID = NPC->GetCharacterID();
        return ID.IsNone() ? NPC->NPCDefinitionID : ID;
    }
    return GetOwner() ? FName(*GetOwner()->GetName()) : NAME_None;
}

FGameplayTag UICLifeObjectUserComponent::GetOccupationTag() const
{
    const AICNPCBase* NPC = GetNPC();
    return NPC ? NPC->GetNPCDefinition().OccupationTag : FGameplayTag();
}

FName UICLifeObjectUserComponent::GetRegionID() const
{
    const AICNPCBase* NPC = GetNPC();
    return NPC ? NPC->GetNPCDefinition().RegionID : NAME_None;
}

EICLifeFallback UICLifeObjectUserComponent::GetFallback() const
{
    const bool bSleep = Routine.Activity == EICScheduleActivity::Sleep
        || (Routine.ActivityTag.IsValid() && Routine.ActivityTag.MatchesTag(ICLifeTags::Sleep));
    return bSleep ? EICLifeFallback::SleepOnFloor : EICLifeFallback::WaitAtAnchor;
}

bool UICLifeObjectUserComponent::ResolveAnchor(FName AnchorID, FTransform& OutTransform) const
{
    const UICSpawnSubsystem* Spawns = GetWorld() ? GetWorld()->GetSubsystem<UICSpawnSubsystem>() : nullptr;
    return Spawns && !AnchorID.IsNone() && Spawns->ResolveLoadedAnchor(AnchorID, OutTransform);
}

double UICLifeObjectUserComponent::GetClockPlaySecond() const
{
    const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    if (const UICTimeSubsystem* Time = GI ? GI->GetSubsystem<UICTimeSubsystem>() : nullptr) return Time->GetClock().PlaySecond;
    return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

double UICLifeObjectUserComponent::GetPlaySecond() const
{
    return (DialogueStartedAt >= 0.0 ? DialogueStartedAt : GetClockPlaySecond()) - DialogueSeconds;
}

void UICLifeObjectUserComponent::SetDialoguePaused(bool bPaused)
{
    if (bPaused == (DialogueStartedAt >= 0.0)) return;
    if (bPaused) DialogueStartedAt = GetClockPlaySecond();
    else
    {
        DialogueSeconds += FMath::Max(0.0, GetClockPlaySecond() - DialogueStartedAt);
        DialogueStartedAt = -1.0;
    }

    const ACharacter* Character = Cast<ACharacter>(GetOwner());
    UAnimInstance* Anim = Character ? Character->GetMesh()->GetAnimInstance() : nullptr;
    UAnimMontage* Montage = PlayingMontage.Get();
    if (!Anim || !Montage) return;
    if (bPaused) Anim->Montage_Pause(Montage);
    else Anim->Montage_Resume(Montage);
}

void UICLifeObjectUserComponent::Say(const FString& Message, const FColor& /*Color*/) const
{
    UE_LOG(LogICLifeObject, Log, TEXT("%s"), *Message);
}

// ---------------------------------------------------------------- 일과

bool UICLifeObjectUserComponent::RefreshRoutine(bool bForce)
{
    // 시간표는 게임 분 단위라 같은 분 안에서는 다시 계산할 필요가 없다(매 틱 DT 조회 방지).
    {
        const UGameInstance* ClockGI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
        const UICTimeSubsystem* Clock = ClockGI ? ClockGI->GetSubsystem<UICTimeSubsystem>() : nullptr;
        const int32 Minute = Clock ? FMath::FloorToInt(Clock->GetClock().GameMinute) : INDEX_NONE;
        if (!bForce && Minute != INDEX_NONE && Minute == LastRoutineGameMinute) return false;
        LastRoutineGameMinute = Minute;
    }
    FICLifeRoutine Next;
    const AICNPCBase* NPC = GetNPC();
    const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UICDefinitionSubsystem* Definitions = GI ? GI->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    const UICTimeSubsystem* Time = GI ? GI->GetSubsystem<UICTimeSubsystem>() : nullptr;
    if (NPC && Definitions && Time && NPC->IsRoutineUnlocked())
    {
        FICDefinitionResult Result;
        if (const FICScheduleRow* Schedule = Definitions->Find<FICScheduleRow>(NPC->GetNPCDefinition().ScheduleID, Result))
        {
            const FICNPCScheduleResolution Resolved = UICNPCScheduleLibrary::ResolveSchedule(*Schedule, Time->GetClock().GameMinute);
            if (Resolved.bFound)
            {
                Next.bValid = true;
                Next.SegmentID = Resolved.SegmentID;
                Next.Activity = Resolved.Activity;
                Next.ActivityTag = ICLife::ResolveActivityTag(Resolved.Activity, Resolved.ActivityTag);
                Next.DestinationAnchorID = Resolved.DestinationAnchorID;
                Next.StartGameMinute = Resolved.StartGameMinute;
                Next.EndGameMinute = Resolved.EndGameMinute;
            }
        }
    }
    const bool bChanged = !Next.IsSameSegment(Routine);
    Routine = Next;
    if (bChanged)
    {
        UE_LOG(LogICLifeObject, Log, TEXT("[Life.Routine] NPC=%s Segment=%s Activity=%s Anchor=%s"),
            *GetUserID().ToString(), *Routine.SegmentID.ToString(), *Routine.ActivityTag.ToString(), *Routine.DestinationAnchorID.ToString());
    }
    return bChanged;
}

void UICLifeObjectUserComponent::StartApproach(const FVector& At, double Now)
{
    ApproachSample = At;
    ApproachSampleAt = Now;
    LocalReplans = 0;
    bTakingSideStep = false;
}

int32 UICLifeObjectUserComponent::NextApproachAttempt(const FVector& At, double Now, bool bStopped)
{
    // 길찾기 자체는 성공했어도 가구 모서리에 걸릴 수 있다. 한 번의 이동 중 최대 두 번만 재계산한다.
    if (LocalReplans >= 2 || (!bStopped && Now - ApproachSampleAt < 1.25)) return 0;
    const bool bStuck = bStopped || FVector::DistSquared2D(At, ApproachSample) < FMath::Square(15.);
    ApproachSample = At;
    ApproachSampleAt = Now;
    return bStuck ? ++LocalReplans : 0;
}

bool UICLifeObjectUserComponent::ShouldHoldLife() const
{
    const AICNPCBase* NPC = GetNPC();
    if (!NPC || !NPC->IsRoutineUnlocked()) return true;
    if (NPC->IsInteracting()) return true;
    // 장거리 워프 후 출발지의 가구·경로·주민이 서로 다른 프레임에 해제된다.
    // 500m 밖의 화면에 없는 주민은 실시간 이동만 멈추고, 다시 가까워지면 일과를 재평가한다.
    if (GetWorld() && GetWorld()->IsPartitionedWorld())
    {
        // 플레이어가 가까이 돌아오거나 주민이 다시 보이는 경우에는 곧바로 일과를 재개한다.
        const APlayerController* PC = GetWorld()->GetFirstPlayerController();
        const APawn* Player = PC ? PC->GetPawn() : nullptr;
        const double HoldRadius = GetWorld()->GetTimeSeconds() < DeferAfterUnloadUntil ? SearchRadiusCm : 50000.;
        if (Player && FVector::DistSquared2D(Player->GetActorLocation(), NPC->GetActorLocation()) > FMath::Square(HoldRadius)
            && !NPC->WasRecentlyRendered(.25f))
            return true;
    }
    if (const AICAIController* AI = Cast<AICAIController>(NPC->GetController()); AI && AI->IsInteractionHeld()) return true;
    const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UICWorldStateSubsystem* State = GI ? GI->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    if (!State) return true;
    const FICCharacterState Snapshot = State->GetSnapshot(NPC->GetCharacterID());
    return Snapshot.Mode != EICCharacterMode::Scheduled || Snapshot.IsDowned();
}

void UICLifeObjectUserComponent::RequestReschedule(FName Reason)
{
    bRescheduleRequested = true;
    PendingRescheduleReason = Reason;
    UE_LOG(LogICLifeObject, Verbose, TEXT("[Life.RescheduleRequested] NPC=%s Reason=%s"), *GetUserID().ToString(), *Reason.ToString());
}

FName UICLifeObjectUserComponent::ConsumeRescheduleRequest()
{
    if (!bRescheduleRequested) return NAME_None;
    bRescheduleRequested = false;
    const FName Reason = PendingRescheduleReason;
    PendingRescheduleReason = NAME_None;
    return Reason.IsNone() ? FName(TEXT("Requested")) : Reason;
}

// ---------------------------------------------------------------- 탐색·예약

int32 UICLifeObjectUserComponent::FindCandidates()
{
    Candidates.Reset();
    const UICLifeObjectSubsystem* Life = UICLifeObjectSubsystem::Get(this);
    if (!Life || !Routine.WantsObject()) return 0;
    if (AICNPCBase* NPC = GetNPC())
        if (UICNPCHomeBehaviorComponent* HomeBehavior = NPC->GetHomeBehavior(); HomeBehavior && HomeBehavior->ShouldUseHomeObjectPool())
            return HomeBehavior->FindNextHomeObjectCandidates(*this);
    const int32 Count = Life->GatherCandidates(*this, Routine, SearchRadiusCm, Candidates);
    UE_LOG(LogICLifeObject, Verbose, TEXT("[Life.Find] NPC=%s Activity=%s Candidates=%d"), *GetUserID().ToString(), *Routine.ActivityTag.ToString(), Count);
    return Count;
}

int32 UICLifeObjectUserComponent::FindCandidatesForActivity(FGameplayTag ActivityTag, const AICLifeObjectActor* ExcludeObject)
{
    Candidates.Reset();
    const UICLifeObjectSubsystem* Life = UICLifeObjectSubsystem::Get(this);
    if (!Life || !Routine.bValid || !ActivityTag.IsValid()) return 0;
    FICLifeRoutine SearchRoutine = Routine;
    SearchRoutine.ActivityTag = ActivityTag;
    Life->GatherCandidates(*this, SearchRoutine, SearchRadiusCm, Candidates);
    // GatherCandidates는 대안이 없으면 직전 오브젝트를 남겨 둔다. 쿨다운 중에는 그것까지 뺀다.
    int32 Excluded = 0;
    if (ExcludeObject)
    {
        Excluded = Candidates.RemoveAll([ExcludeObject](const FICLifeObjectCandidate& Candidate)
        {
            return Candidate.Object.Get() == ExcludeObject;
        });
    }
    const int32 Count = Candidates.Num();
    UE_LOG(LogICLifeObject, Verbose, TEXT("[Life.HomeFind] NPC=%s Activity=%s Candidates=%d CooldownExcluded=%d"),
        *GetUserID().ToString(), *ActivityTag.ToString(), Count, Excluded);
    return Count;
}

bool UICLifeObjectUserComponent::ClaimBestCandidate()
{
    if (HasClaim()) return true;
    UICLifeObjectSubsystem* Life = UICLifeObjectSubsystem::Get(this);
    if (!Life) return false;
#if WITH_DEV_AUTOMATION_TESTS
    // 재현 실험에서는 이미 사용 허가를 받은 후보 중 지정한 장소부터 시도합니다.
    // 예약 검사, 경로 탐색과 도착 판정은 일반 게임과 같은 코드를 사용합니다.
    if (FParse::Param(FCommandLine::Get(), TEXT("ICWPWalkCapture")))
    {
        FString Preferred;
        FParse::Value(FCommandLine::Get(), TEXT("ICPreferredLifeObject="), Preferred);
        // 회귀 검사에서 처음 실패한 실제 자리로 안내한다. 후보 필터와 점유 조건은 일반 플레이와 같다.
        if (FParse::Param(FCommandLine::Get(),TEXT("ICLifeRouteQA")))
        {
            const FName ID=GetUserID();
            if(ID==TEXT("NPC_R01_005")) Preferred=TEXT("LO_DuoSit_R01_001");
            if(ID==TEXT("NPC_R01_006")) Preferred=TEXT("LO_DuoSit_R01_005_03");
            if(ID==TEXT("NPC_R09_201")) Preferred=TEXT("LO_R09_SUNBED_04");
            if(ID==TEXT("NPC_R09_206")) Preferred=TEXT("LO_R09_SUNBED_05");
        }
        if (!Preferred.IsEmpty())
        {
            const int32 Index = Candidates.IndexOfByPredicate([ID=FName(*Preferred)](const FICLifeObjectCandidate& Entry)
            { return Entry.Object.IsValid() && Entry.Object->GetDebugID()==ID; });
            if (Index > 0) Candidates.Swap(0,Index);
        }
    }
#endif
    for (const FICLifeObjectCandidate& Candidate : Candidates)
    {
        AICLifeObjectActor* Object = Candidate.Object.Get();
        if (!Object) continue;
        FSmartObjectClaimHandle NewClaim;
        if (!Life->TryClaim(*this, *Object, Candidate.SlotIndex, NewClaim)) continue;
        Claim = NewClaim;
        ClaimedObject = Object;
        ClaimedSlotIndex = Candidate.SlotIndex;
        MoveFailureCount = 0;
        Say(FString::Printf(TEXT("[생활] %s → %s 슬롯 %d 예약"), *GetUserID().ToString(), *Object->GetDebugID().ToString(), ClaimedSlotIndex));
        return true;
    }
    UE_LOG(LogICLifeObject, Log, TEXT("[Life.NoFreeSlot] NPC=%s Activity=%s Candidates=%d"), *GetUserID().ToString(), *Routine.ActivityTag.ToString(), Candidates.Num());
    return false;
}

bool UICLifeObjectUserComponent::HasClaim() const
{
    const UICLifeObjectSubsystem* Life = UICLifeObjectSubsystem::Get(this);
    return Claim.IsValid() && ClaimedObject.IsValid() && Life && Life->IsClaimAlive(Claim);
}

bool UICLifeObjectUserComponent::ClaimHomeFurniture(AICLifeObjectActor& Object)
{
    if (HasClaim()) return GetClaimedObject() == &Object;
    Candidates.Reset();
    FSmartObjectSlotHandle Slot;
    for (int32 Index = 0; Object.GetSlotHandle(Index, Slot); ++Index)
    {
        auto& Candidate = Candidates.AddDefaulted_GetRef();
        Candidate.Object = &Object;
        Candidate.SlotIndex = Index;
    }
    return ClaimBestCandidate();
}

AICLifeObjectActor* UICLifeObjectUserComponent::GetClaimedObject() const
{
    return ClaimedObject.Get();
}

bool UICLifeObjectUserComponent::GetClaimTransform(FTransform& OutTransform) const
{
    const UICLifeObjectSubsystem* Life = UICLifeObjectSubsystem::Get(this);
    return Life && Claim.IsValid() && Life->GetSlotTransform(Claim, OutTransform);
}

bool UICLifeObjectUserComponent::IsAtClaimedSlot(float ExtraToleranceCm) const
{
    FTransform Slot;
    if (!GetOwner() || !GetClaimTransform(Slot)) return false;
    return FVector::DistSquared2D(GetOwner()->GetActorLocation(), Slot.GetLocation()) <= FMath::Square(ArrivalRadiusCm + ExtraToleranceCm);
}

// ---------------------------------------------------------------- 점유·연출

bool UICLifeObjectUserComponent::BeginUse()
{
    if (!HasClaim()) return false;
    if (bUsing) return true;
    UICLifeObjectSubsystem* Life = UICLifeObjectSubsystem::Get(this);
    AICLifeObjectActor* Object = ClaimedObject.Get();
    if (!Life || !Object) return false;

    Life->MarkOccupied(Claim, bOccupiedMarked);
    bUsing = true;
    LastUsedObject = Object;
    Object->OnNPCUseStarted(GetNPC());

    ACharacter* Character = Cast<ACharacter>(GetOwner());
    FTransform Slot;
    if (Character && Object->bSnapUserToSlot && GetClaimTransform(Slot))
    {
        if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
        {
            Movement->StopMovementImmediately();
            bRestoreOrientToMovement = Movement->bOrientRotationToMovement;
            Movement->bOrientRotationToMovement = false;
        }
        if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
        {
            // 의자·침대 메시와 캡슐이 겹쳐도 밀려나지 않게 사용 중에만 서로 무시한다.
            bPreviouslyIgnoredObject = Capsule->GetMoveIgnoreActors().Contains(Object);
            Capsule->IgnoreActorWhenMoving(Object, true);
            bCollisionIgnored = true;
        }
        const FRotator Facing(0.0, Slot.Rotator().Yaw, 0.0);
        const FVector Location(Slot.GetLocation().X, Slot.GetLocation().Y, Character->GetActorLocation().Z);
        Character->SetActorLocationAndRotation(Location, Facing, false, nullptr, ETeleportType::TeleportPhysics);
        if (AAIController* AI = GetAIController()) AI->SetControlRotation(Facing);
    }

    Say(FString::Printf(TEXT("[생활] %s → %s 사용 시작 (%s, 슬롯 %d, 활동 %s)"),
        *GetUserID().ToString(), *Object->GetDebugID().ToString(), ICLife::LexType(Object->ObjectType), ClaimedSlotIndex,
        *Routine.ActivityTag.ToString()), FColor::Green);
    return true;
}

void UICLifeObjectUserComponent::EndUse()
{
    StopPresentation();
    if (bCollisionIgnored)
    {
        if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
            if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
                if (AICLifeObjectActor* Object = ClaimedObject.Get()) Capsule->IgnoreActorWhenMoving(Object, bPreviouslyIgnoredObject);
        bCollisionIgnored = false;
        bPreviouslyIgnoredObject = false;
    }
    if (bRestoreOrientToMovement)
    {
        if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
            if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement()) Movement->bOrientRotationToMovement = true;
        bRestoreOrientToMovement = false;
    }
    bUsing = false;
    bOccupiedMarked = false;
}

bool UICLifeObjectUserComponent::PlayPresentation()
{
    AICLifeObjectActor* Object = ClaimedObject.Get();
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    if (!bUsing || !Object || !Character) return false;

    if (auto* SeatMontage = Object->ResolveSeatMontage(*Character);
        SeatMontage && Character->PlayAnimMontage(SeatMontage) > 0.f)
    {
        PlayingMontage = SeatMontage;
        return true;
    }

    const FICLifeSlotPresentation* Presentation = Object->FindActorPresentation(ClaimedSlotIndex);
    if (!Presentation)
    {
        if (USmartObjectSubsystem* SO = USmartObjectSubsystem::GetCurrent(GetWorld()))
        {
            const UICLifeObjectBehaviorDefinition* Behavior = Cast<UICLifeObjectBehaviorDefinition>(
                SO->GetBehaviorDefinition(Claim, UICLifeObjectBehaviorDefinition::StaticClass()));
            if (Behavior && Behavior->Presentation.IsSet()) Presentation = &Behavior->Presentation;
        }
    }
    if (!Presentation)
    {
        Say(FString::Printf(TEXT("[생활] %s : %s 애니메이션 미지정 (연출 생략)"), *GetUserID().ToString(), *Object->GetDebugID().ToString()), FColor::Silver);
        return true;
    }
    UAnimMontage* Montage = Presentation->Montage.LoadSynchronous();
    if (!Montage) return false;
    // 경비 동작처럼 구간이 없는 몽타주는 첫 프레임부터 재생합니다.
    // 의자에 앉기처럼 별도 시작 구간이 있는 동작은 지정된 구간을 사용합니다.
    const FName StartSection = Montage->IsValidSectionName(Presentation->StartSection)
        ? Presentation->StartSection : NAME_None;
    if (Character->PlayAnimMontage(Montage, Presentation->PlayRate, StartSection) <= 0.f)
        return false;
    PlayingMontage = Montage;
    Say(FString::Printf(TEXT("[생활] %s : %s 재생"), *GetUserID().ToString(), *Montage->GetName()), FColor::Green);
    return true;
}

void UICLifeObjectUserComponent::StopPresentation()
{
    if (UAnimMontage* Montage = PlayingMontage.Get())
        if (ACharacter* Character = Cast<ACharacter>(GetOwner())) Character->StopAnimMontage(Montage);
    PlayingMontage.Reset();
}

bool UICLifeObjectUserComponent::IsSleeping() const
{
    if (const AICLifeObjectActor* Object = GetClaimedObject(); bUsing && Object &&
        Object->RegionID == TEXT("PLAYER_HOUSE") && Object->ObjectType == EICLifeObjectType::Bed)
        return true;
    return GetFallback() == EICLifeFallback::SleepOnFloor && (bUsing || bFloorSleeping);
}

// ---------------------------------------------------------------- 해제

void UICLifeObjectUserComponent::ReleaseAll(FName Reason)
{
    if (bReleasing) return;
    TGuardValue<bool> Guard(bReleasing, true);

    const bool bHadSomething = Claim.IsValid() || bUsing || bFloorSleeping;
    const FName ObjectName = ClaimedObject.IsValid() ? ClaimedObject->GetDebugID() : NAME_None;

    EndUse();
    bFloorSleeping = false;
    if (Claim.IsValid())
        if (UICLifeObjectSubsystem* Life = UICLifeObjectSubsystem::Get(this)) Life->Release(Claim, Reason);

    Claim.Invalidate();
    ClaimedObject.Reset();
    ClaimedSlotIndex = INDEX_NONE;
    Candidates.Reset();
    MoveFailureCount = 0;

    if (bHadSomething)
    {
        Say(FString::Printf(TEXT("[생활] %s 점유 해제 (%s, 이유: %s)"), *GetUserID().ToString(),
            ObjectName.IsNone() ? TEXT("오브젝트 없음") : *ObjectName.ToString(), *Reason.ToString()), FColor::Yellow);
    }
}

void UICLifeObjectUserComponent::HandleSlotInvalidated(const FSmartObjectClaimHandle& InvalidatedClaim, ESmartObjectSlotState State)
{
    if (!OwnsClaim(InvalidatedClaim)) return;
    UE_LOG(LogICLifeObject, Warning, TEXT("[Life.SlotInvalidated] NPC=%s Object=%s Slot=%d"),
        *GetUserID().ToString(), ClaimedObject.IsValid() ? *ClaimedObject->GetDebugID().ToString() : TEXT("?"), ClaimedSlotIndex);
    EndUse();
    if (UICLifeObjectSubsystem* Life = UICLifeObjectSubsystem::Get(this)) Life->Release(Claim, TEXT("SlotInvalidated"), true);
    Claim.Invalidate();
    ClaimedObject.Reset();
    ClaimedSlotIndex = INDEX_NONE;
    RequestReschedule(TEXT("SlotInvalidated"));
}

void UICLifeObjectUserComponent::NotifyClaimRevoked(FName Reason)
{
    ReleaseAll(Reason);
    if (Reason == TEXT("ObjectUnloaded") && GetWorld() && GetWorld()->IsPartitionedWorld())
    {
        // 예약은 즉시 반납한다. 셀이 순차 해제되는 동안 새 예약만 보류하고 무한 대기는 피한다.
        DeferAfterUnloadUntil = GetWorld()->GetTimeSeconds() + 5.0;
    }
    RequestReschedule(Reason);
}
