// NPC의 외형, 대화, 전투와 생활 상태를 초기화하는 공통 클래스입니다.
// NPC ID로 정의를 읽고 시작 장비·스케줄 등의 실제 동작을 연결합니다.

#include "NPC/Character/ICNPCBase.h"
#include "Character/Animation/ICCharacterAnimInstance.h"
#include "Character/Animation/ICCharacterAnimationProfile.h"
#include "Character/Animation/ICFacialAnimationComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "UI/Framework/ICText.h"
#include "AI/ICAIController.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/NPC/ICServiceRow.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "StateTree.h"
#include "NPC/World/ICNPCStoryGate.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Debug/ICLog.h"
#include "Core/Controller/ICPlayerController.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Data/Rows/NPC/ICGiftPreferenceRow.h"
#include "NPC/Schedule/ICNPCScheduleLibrary.h"
#include "Components/WidgetComponent.h"
#include "Components/CapsuleComponent.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "EngineUtils.h"
#include "UI/Quest/ICNPCQuestMarkerWidget.h"
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "NPC/Behavior/ICNPCHomeBehaviorComponent.h"
#include "AI/ICNPCAIController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Combat/GAS/ICGameplayTags.h"
AICNPCBase::AICNPCBase()
{
    IC_TRACE_FUNCTION();
    AIControllerClass=AICNPCAIController::StaticClass();
    AutoPossessAI=EAutoPossessAI::Disabled;
    QuestMarker=CreateDefaultSubobject<UWidgetComponent>(TEXT("QuestMarker"));
    QuestMarker->SetupAttachment(GetCapsuleComponent());
    QuestMarker->SetWidgetSpace(EWidgetSpace::Screen);
    QuestMarker->SetDrawSize(FVector2D(70,80));
    QuestMarker->SetRelativeLocation(FVector(0,0,125));
    QuestMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LifeObjectUser=CreateDefaultSubobject<UICLifeObjectUserComponent>(TEXT("LifeObjectUser"));
    HomeBehavior=CreateDefaultSubobject<UICNPCHomeBehaviorComponent>(TEXT("HomeBehavior"));

    // NPC는 플레이어(Pawn)·월드에는 막히되, NPC 전용 채널끼리는 겹쳐서 좁은 통로에서
    // 서로 캡슐에 끼지 않는다. RVO는 이 Overlap 상태에서 회피 방향만 보조한다.
    if (UCapsuleComponent* Capsule = GetCapsuleComponent())
    {
        Capsule->SetCollisionObjectType(ECC_GameTraceChannel1); // Config의 NPC 채널
        Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
        Capsule->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Overlap);
    }

    auto* Movement=GetCharacterMovement();
    Movement->MaxWalkSpeed=ScheduleMoveSpeed;

    Movement->bUseRVOAvoidance=true;
    Movement->AvoidanceConsiderationRadius=300.f;
    Movement->AvoidanceWeight=.5f;
}
void AICNPCBase::BeginPlay()
{
    IC_TRACE_FUNCTION();Super::BeginPlay();
    for(TActorIterator<AICLifeObjectActor> It(GetWorld());It;++It)
        if(It->ObjectType==EICLifeObjectType::Bed)GetCapsuleComponent()->IgnoreActorWhenMoving(*It,true);
    if(!bInitialized&&!NPCDefinitionID.IsNone())InitializeNPC(NPCDefinitionID);
}
void AICNPCBase::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bInitialized && bLastRoutineUnlocked != IsRoutineUnlocked()) RefreshExecution();
    UpdateMovementSpeed();
}
bool AICNPCBase::IsFollowingPlayerSprint() const
{
    const auto* State=WorldState();const auto* Member=State?State->GetStoredCharacter(CharacterID):nullptr;
    if(!Member||Member->Kind!=EICCharacterKind::Recruitable||Member->Mode!=EICCharacterMode::Companion
        ||Member->PartySlot<0||Member->PartySlot>=3||Member->IsDowned()||bInteracting
        ||!AbilitySystem||!AbilitySystem->IsAlive()||!AbilitySystem->CanAcceptMovementInput()
        ||AbilitySystem->GetActionID().IsValid()||AbilitySystem->HasMatchingGameplayTag(ICTags::Staggered)
        ||!GetCharacterMovement()->IsMovingOnGround())return false;
    const auto* Leader=Cast<AICPlayerCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(),0));
    return Leader&&Leader->IsSprinting()&&Leader->GetVelocity().SizeSquared2D()>100.f;
}
void AICNPCBase::UpdateMovementSpeed()
{
    auto* Movement=GetCharacterMovement();const auto* State=WorldState();
    const auto* Member=State?State->GetStoredCharacter(CharacterID):nullptr;
    if(!Member||Member->Mode!=EICCharacterMode::Companion||Member->PartySlot<0)
    {Movement->MaxWalkSpeed=ScheduleMoveSpeed;return;}
    if(Member->IsDowned()||!AbilitySystem||!AbilitySystem->IsAlive()||!AbilitySystem->CanAcceptMovementInput())
    {Movement->MaxWalkSpeed=0;return;}
    // Read this NPC's current DEX/equipment/buffs, then apply the same sprint multiplier as the leader.
    float Multiplier=1.f;
    if(IsFollowingPlayerSprint())
        if(const auto* Leader=Cast<AICPlayerCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(),0)))
            Multiplier=Leader->SprintSpeedMultiplier;
    Movement->MaxWalkSpeed=FMath::Max(0.f,float(AbilitySystem->Stat(EICStat::MoveSpeed)))*Multiplier;
}
void AICNPCBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    IC_TRACE_FUNCTION();
    if (auto* Time = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICTimeSubsystem>() : nullptr)
        Time->OnTimeJumped.RemoveDynamic(this, &ThisClass::HandleTimeJumped);
    Super::EndPlay(EndPlayReason);
}
bool AICNPCBase::InitializeNPC(FName ID)
{
    if (bInitialized) return NPCDefinitionID == ID;
    IC_TRACE_FUNCTION();auto* D=GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;FICDefinitionResult R;
    const auto* NPC=D?D->Find<FICNPCRow>(ID,R):nullptr;if(!NPC||NPC->InitialAnchorID.IsNone()||!WorldState())return false;
    const auto Kind=static_cast<EICCharacterKind>(static_cast<int32>(NPC->Type)+1);
    if(!WorldState()->EnsureCharacter(ID,Kind))return false;


    auto State=WorldState()->GetSnapshot(ID);
    const bool bFixedPlacement = NPC->ScheduleID.IsNone() && NPC->ScheduleStateTree.IsNull();
    const FName AnchorID = !ICNPCStoryGate::CanRunRoutine(*NPC, WorldState()->GetQuestStates())
        ? ICNPCStoryGate::InitialAnchor(*NPC, WorldState()->GetQuestStates())
        : (!bFixedPlacement && !State.CurrentAnchorID.IsNone() ? State.CurrentAnchorID : NPC->InitialAnchorID);
    if(State.Mode==EICCharacterMode::Scheduled&&!AnchorID.IsNone())if(auto* Spawns=GetWorld()->GetSubsystem<UICSpawnSubsystem>())
    {
        FTransform AnchorTransform;
        if(Spawns->ResolveLoadedAnchor(AnchorID,AnchorTransform))
        {
            State.CurrentAnchorID=AnchorID;State.Position=AnchorTransform.GetLocation();State.Rotation=AnchorTransform.Rotator();
            WorldState()->SetCharacterState(State);SetActorLocationAndRotation(State.Position,State.Rotation);
        }
    }
    Definition=*NPC;NPCDefinitionID=ID;GetCharacterMovement()->MaxWalkSpeed=ScheduleMoveSpeed;if(Kind==EICCharacterKind::Recruitable)EnableCombat(true,false);
    if(!InitializeState(ID))return false;
    AnimationProfile = Definition.AnimationProfile;
    USkeletalMesh* CharacterMesh = Definition.Mesh.LoadSynchronous();
    if (!CharacterMesh && !GetMesh()->GetSkeletalMeshAsset() && Definition.RegionID == TEXT("R01"))
    {
        const FString NPCID = ID.ToString();
        const int32 Number = FCString::Atoi(*NPCID.Right(3));
        if (Number >= 1 && Number <= 11 && NPCID == FString::Printf(TEXT("NPC_R01_%03d"), Number))
        {
            // The commissioning table can leave final appearances empty. Use the
            // matching sample character while keeping the authored rows intact.
            const FString MeshPath = FString::Printf(
                TEXT("/Game/IsekaiClass/NPC/SampleNPC/R01/%s/SK_R01_%d.SK_R01_%d"), *NPCID, Number, Number);
            CharacterMesh = LoadObject<USkeletalMesh>(nullptr, *MeshPath);
            if (CharacterMesh && AnimationProfile.IsNull())
            {
                const FString ProfilePath = FString::Printf(
                    TEXT("/Game/IsekaiClass/Animation/NPC/%s/DA_ANIM_%s.DA_ANIM_%s"), *NPCID, *NPCID, *NPCID);
                AnimationProfile = TSoftObjectPtr<UICCharacterAnimationProfile>(FSoftObjectPath(ProfilePath));
            }
        }
    }
    if (CharacterMesh)
    {
        GetMesh()->SetSkeletalMesh(CharacterMesh);
        GetMesh()->SetRelativeTransform(Definition.MeshTransform);
    }
    if(auto* Anim=Definition.AnimationClass.LoadSynchronous())GetMesh()->SetAnimInstanceClass(Anim);
    RefreshFacialAnimation();
    RefreshWeaponAppearance();
    bInitialized=true;
    if(auto* MarkerClass=LoadClass<UICNPCQuestMarkerWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCQuestMarker.WBP_IC_NPCQuestMarker_C")))
    {
        QuestMarker->SetRelativeLocation(FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+40));
        QuestMarker->SetWidgetClass(MarkerClass);QuestMarker->InitWidget();
        if(auto* Marker=Cast<UICNPCQuestMarkerWidget>(QuestMarker->GetWidget()))Marker->SetNPC(this);
    }
    if (auto* Time = GetGameInstance()->GetSubsystem<UICTimeSubsystem>())
        Time->OnTimeJumped.AddUniqueDynamic(this, &ThisClass::HandleTimeJumped);
    RefreshExecution();return true;
}
void AICNPCBase::HandleTimeJumped(double FromGameMinute, double ToGameMinute)
{
    IC_TRACE_FUNCTION();
    if (!bInitialized || !WorldState() || !IsRoutineUnlocked()) return;
    const FICCharacterState Previous = WorldState()->GetSnapshot(CharacterID);
    if (Previous.IsDowned() || Previous.Mode != EICCharacterMode::Scheduled) return;
    if (LifeObjectUser)
    {
        // 시간 점프 전의 오브젝트 사용 상태를 이어가지 않는다. 새 시각 기준으로 오브젝트를 다시 고른다.
        LifeObjectUser->ReleaseAll(TEXT("TimeJump"));
        LifeObjectUser->RequestReschedule(TEXT("TimeJump"));
    }

    auto* Definitions = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    auto* Spawns = GetWorld() ? GetWorld()->GetSubsystem<UICSpawnSubsystem>() : nullptr;
    if (!Definitions || !Spawns) return;

    FICDefinitionResult Result;
    const FICScheduleRow* Schedule = Definitions->Find<FICScheduleRow>(Definition.ScheduleID, Result);
    if (!Schedule) return;
    const FICNPCScheduleResolution Current = UICNPCScheduleLibrary::ResolveSchedule(*Schedule, ToGameMinute);
    if (!Current.bFound || Current.DestinationAnchorID.IsNone()) return;

    FTransform Destination;
    if (!Spawns->ResolveLoadedAnchor(Current.DestinationAnchorID, Destination))
    {
        UE_LOG(LogICWorldState, Warning, TEXT("[NPC.TimeJumpAnchorUnavailable] NPC=%s Anchor=%s From=%.2f To=%.2f"),
            *CharacterID.ToString(), *Current.DestinationAnchorID.ToString(), FromGameMinute, ToGameMinute);
        return;
    }

    if (Previous.CurrentAnchorID != Current.DestinationAnchorID)
    {
        FICCharacterState Updated = Previous;
        Updated.CurrentAnchorID = Current.DestinationAnchorID;
        Updated.Position = Destination.GetLocation();
        Updated.Rotation = Destination.Rotator();
        if (!WorldState()->SetCharacterState(Updated)) return;
    }
    SetActorLocationAndRotation(Destination.GetLocation(), Destination.Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
    if (auto* AI = Cast<AICAIController>(GetController())) AI->RestoreScheduleFacing();
    UE_LOG(LogICWorldState, Verbose, TEXT("[NPC.TimeJumpRelocated] NPC=%s Anchor=%s From=%.2f To=%.2f"),
        *CharacterID.ToString(), *Current.DestinationAnchorID.ToString(), FromGameMinute, ToGameMinute);
}
void AICNPCBase::UpdatePartyCollision(bool bCompanion)
{
    if (bPartyPassThrough == bCompanion) return;

    auto& Capsule = *GetCapsuleComponent();
    auto& CharacterMesh = *GetMesh();
    auto& Movement = *GetCharacterMovement();
    if (bCompanion)
    {
        RegularCapsuleResponses = Capsule.GetCollisionResponseToChannels();
        RegularMeshResponses = CharacterMesh.GetCollisionResponseToChannels();
        bRegularAvoidanceEnabled = Movement.bUseRVOAvoidance;
    }

    // Keep the floor, walls and projectile hit queries active for companions.
    for (const auto Channel : {ECC_Pawn, ECC_GameTraceChannel1, ECC_Visibility})
    {
        Capsule.SetCollisionResponseToChannel(Channel, bCompanion ? ECR_Ignore : RegularCapsuleResponses.GetResponse(Channel));
        CharacterMesh.SetCollisionResponseToChannel(Channel, bCompanion ? ECR_Ignore : RegularMeshResponses.GetResponse(Channel));
    }
    Movement.SetAvoidanceEnabled(!bCompanion && bRegularAvoidanceEnabled);
    bPartyPassThrough = bCompanion;
}

void AICNPCBase::RefreshExecution()
{
    IC_TRACE_FUNCTION();if(!bInitialized||!WorldState())return;const auto S=WorldState()->GetSnapshot(CharacterID);
    bLastRoutineUnlocked = IsRoutineUnlocked();
    UpdatePartyCollision(S.Mode == EICCharacterMode::Companion && S.PartySlot >= 0);
    UpdateMovementSpeed();
    if(S.IsDowned()){if(auto* AI=Cast<AICAIController>(GetController()))AI->StopExecution();return;}
    GetWorldTimerManager().ClearTimer(DefeatTimer);SetActorEnableCollision(true);
    if(!GetController())SpawnDefaultController();if(auto* AI=Cast<AICAIController>(GetController()))AI->StartExecution(
        S.Mode==EICCharacterMode::Companion || !bLastRoutineUnlocked ? nullptr : Cast<UStateTree>(Definition.ScheduleStateTree.LoadSynchronous()),nullptr);
}
bool AICNPCBase::IsRoutineUnlocked() const
{
    const auto* State = WorldState();
    return bInitialized && State && ICNPCStoryGate::CanRunRoutine(Definition, State->GetQuestStates());
}
void AICNPCBase::HandleZeroHP()
{
    IC_TRACE_FUNCTION();if(bZeroHPHandled)return;EndInteraction();if(LifeObjectUser)LifeObjectUser->ReleaseAll(TEXT("ZeroHP"));if(auto* AI=Cast<AICAIController>(GetController()))AI->StopExecution();

    SetActorEnableCollision(false);GetWorldTimerManager().SetTimer(DefeatTimer,this,&AActor::K2_DestroyActor,1.f,false);
    Super::HandleZeroHP();
}
void AICNPCBase::HoldDownedActor()
{ IC_TRACE_FUNCTION();GetWorldTimerManager().ClearTimer(DefeatTimer);SetActorEnableCollision(false); }
void AICNPCBase::StoredCharacterChanged(FName ID)
{
    IC_TRACE_FUNCTION();
    if (ID != CharacterID) { Super::StoredCharacterChanged(ID); return; }
    const auto Previous=AbilitySystem?AbilitySystem->Capture():FICCharacterState();
    Super::StoredCharacterChanged(ID);
    if(ID==CharacterID&&AbilitySystem){const auto Current=AbilitySystem->Capture();if(Previous.Mode!=Current.Mode||Previous.LifeState!=Current.LifeState)RefreshExecution();}
}
void AICNPCBase::RestoreFromWorldState_Implementation(const FICWorldState& Candidate)
{ IC_TRACE_FUNCTION();EndInteraction();if(LifeObjectUser)LifeObjectUser->ReleaseAll(TEXT("Load"));Super::RestoreFromWorldState_Implementation(Candidate);RefreshExecution(); }
TArray<FName> AICNPCBase::GetAvailableServices() const
{
    IC_TRACE_FUNCTION();
    if (!WorldState() || !IsRoutineUnlocked()) return {};
    const FICCharacterState State = WorldState()->GetSnapshot(CharacterID);
    if (State.Mode == EICCharacterMode::Companion && !State.IsDowned()) return Definition.ServiceIDs;
    if (State.Mode != EICCharacterMode::Scheduled || State.IsDowned()) return {};
    auto* D=GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;auto* T=GetGameInstance()?GetGameInstance()->GetSubsystem<UICTimeSubsystem>():nullptr;FICDefinitionResult R;
    const auto* Schedule=D?D->Find<FICScheduleRow>(Definition.ScheduleID,R):nullptr;if(!Schedule||!T)return {};
    const auto* Segment = UICNPCScheduleLibrary::FindActiveSegment(*Schedule, T->GetClock().GameMinute);
    if (Segment && Segment->Activity == EICScheduleActivity::Work) return Segment->ServiceIDs;
    return {};
}
// 플레이어가 NPC에 상호작용할 때 어떤 대화나 행동을 시작할지 결정합니다.
// 현재 NPC와 진행 조건을 확인한 뒤 컨트롤러가 적절한 화면을 열 수 있게 합니다.
bool AICNPCBase::TryInteract(AICPlayerController* Requester)
{
    IC_TRACE_FUNCTION();
    if(!bInitialized||!Requester||!Requester->GetPawn()||bInteracting||!WorldState()
        || FVector::DistSquared(Requester->GetPawn()->GetActorLocation(),GetActorLocation())>FMath::Square(350.f))return false;
    const auto State=WorldState()->GetSnapshot(CharacterID);
    if(State.IsDowned()||(State.Mode!=EICCharacterMode::Scheduled&&!CanDismiss()))
    {UE_LOG(LogICInteraction,Verbose,TEXT("[NPC.InteractRejected] NPC=%s Mode=%d Downed=%d"),*CharacterID.ToString(),static_cast<int32>(State.Mode),State.IsDowned()?1:0);return false;}
    // 취침 중 NPC는 일반 대화 후보에서 제외한다(NPC 최신 구현 규칙 3장).
    if(IsSleepingForInteraction())
    {UE_LOG(LogICInteraction,Verbose,TEXT("[NPC.InteractRejected] NPC=%s Reason=Sleeping"),*CharacterID.ToString());return false;}
    const TArray<FName> Services=GetAvailableServices();
    const FName ServiceID=Services.Num()>0?Services[0]:NAME_None;
    bInteracting=true;
    if (LifeObjectUser) LifeObjectUser->SetDialoguePaused(true);
    if (LifeObjectUser && LifeObjectUser->IsUsing()) DialogueSlotRotation = GetActorRotation();
    if(auto* AI=Cast<AICAIController>(GetController()))AI->SetInteractionHold(true,Requester->GetPawn());
    GetCharacterMovement()->StopMovementImmediately();
    FaceDialoguePlayer(Requester->GetPawn());
    UE_LOG(LogICInteraction,Log,TEXT("[NPC.Interact] NPC=%s Service=%s"),*CharacterID.ToString(),*ServiceID.ToString());
    OnInteractionStarted.Broadcast(this,Requester,ServiceID);
    return true;
}
void AICNPCBase::FaceDialoguePlayer(const AActor* Player)
{
    if (!bInteracting || !IsValid(Player)) return;
    const FVector TowardPlayer = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
    if (TowardPlayer.IsNearlyZero()) return;
    const FRotator Facing = TowardPlayer.Rotation();
    if (auto* AI = Cast<AICAIController>(GetController())) AI->SetControlRotation(Facing);
    if (!GetActorRotation().Equals(Facing, .1f)) SetActorRotation(Facing);
}
void AICNPCBase::EndInteraction()
{
    IC_TRACE_FUNCTION();
    if (FacialAnimation)
    {
        FacialAnimation->StopDialogue();
        FacialAnimation->ClearDialogueExpression();
    }
    if(!bInteracting)return;
    bInteracting=false;
    if (DialogueSlotRotation.IsSet() && LifeObjectUser && LifeObjectUser->IsUsing())
    {
        SetActorRotation(DialogueSlotRotation.GetValue());
        if (auto* AI = Cast<AICAIController>(GetController())) AI->SetControlRotation(DialogueSlotRotation.GetValue());
    }
    DialogueSlotRotation.Reset();
    if (LifeObjectUser) LifeObjectUser->SetDialoguePaused(false);
    if(auto* AI=Cast<AICAIController>(GetController())) AI->SetInteractionHold(false,nullptr);
    UE_LOG(LogICInteraction,Log,TEXT("[NPC.InteractEnd] NPC=%s"),*CharacterID.ToString());
}
bool AICNPCBase::TryGiveGift(AICPlayerController* Requester, FName ItemID)
{
    int32 UnusedAffinityDelta = 0;
    return TryGiveGiftWithResult(Requester, ItemID, UnusedAffinityDelta);
}

bool AICNPCBase::TryGiveGiftWithResult(AICPlayerController* Requester, FName ItemID, int32& OutAffinityDelta)
{
    OutAffinityDelta = 0;
    auto Fail=[Requester](const FText& Message){if(Requester)Requester->ShowLocalized(Message);return false;};
    if (!Requester || Requester->GetWorld()!=GetWorld() || !WorldState() || !Requester->GetPawn()
        || FVector::DistSquared(Requester->GetPawn()->GetActorLocation(),GetActorLocation())>FMath::Square(350.f))
        return Fail(NSLOCTEXT("ICGift","TooFar","NPC 가까이에서 선물해 주세요."));
    if(ItemID.IsNone())return Fail(NSLOCTEXT("ICGift","ChooseItem","선물할 아이템을 선택해 주세요."));
    auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult Result;
    const auto* Preference=D->Find<FICGiftPreferenceRow>(Definition.GiftPreferenceID,Result);
    if (!Preference)return Fail(NSLOCTEXT("ICGift","Unavailable","이 NPC에게는 선물할 수 없습니다."));
    const auto* Item=D->Find<FICItemRow>(ItemID,Result);
    if(!Item||!Item->bCanGift||Item->Kind==EPlayerItemKind::Quest||Item->Tab==EPlayerItemTab::Quest)
        return Fail(NSLOCTEXT("ICGift","ItemUnavailable","선물할 수 없는 아이템입니다."));
    if(!WorldState()->FlushParticipants())return Fail(NSLOCTEXT("ICGift","StateChanged","아이템 상태가 변경되었습니다. 다시 선택해 주세요."));
    auto Next=WorldState()->ExportState();auto* NPC=Next.Characters.Find(CharacterID);
    if(!NPC||(NPC->Mode!=EICCharacterMode::Scheduled&&NPC->Mode!=EICCharacterMode::Companion)||NPC->IsDowned())
        return Fail(NSLOCTEXT("ICGift","NPCUnavailable","지금은 선물을 받을 수 없습니다."));
    const auto* Entry=Preference->Items.FindByPredicate([ItemID](const auto& E){return E.ItemID==ItemID;});
    const bool bPreferred = Entry && Entry->Preference == EICGiftPreference::Preferred;
    const auto* KnownGifts=Next.Codex.PreferredGifts.Find(CharacterID);
    const bool bDiscover=bPreferred&&Next.Codex.TalkedNPCs.Contains(CharacterID)
        &&(!KnownGifts||!KnownGifts->Items.Contains(ItemID));
    const int32 MaximumDelta = bPreferred ? Preference->PreferredAffinityDelta : Preference->OtherGiftAffinityMax;
    if(MaximumDelta>0&&NPC->Affinity>=500&&!bDiscover)return Fail(NSLOCTEXT("ICGift","MaxAffinity","호감도가 이미 최대입니다."));
    auto* Slot=Next.Inventory.Bag.Slots.FindByPredicate([ItemID](const auto& S){return S.ItemID==ItemID&&!S.IsEmpty()&&!S.bLocked;});
    if(!Slot)return Fail(NSLOCTEXT("ICGift","MissingItem","선물할 아이템이 없거나 잠겨 있습니다."));
    const int32 MinimumOtherDelta = FMath::Max(0, Preference->OtherGiftAffinityMin);
    const int32 Delta = bPreferred ? Preference->PreferredAffinityDelta
        : FMath::RandRange(MinimumOtherDelta, FMath::Max(MinimumOtherDelta, Preference->OtherGiftAffinityMax));
    if(--Slot->Count==0)*Slot=FPlayerItemInstance();
    if(bDiscover)Next.Codex.PreferredGifts.FindOrAdd(CharacterID).Items.Add(ItemID);
    const int32 PreviousAffinity=NPC->Affinity;
    NPC->Affinity=static_cast<int32>(FMath::Clamp<int64>(int64(NPC->Affinity)+Delta,0,500));
    const int32 ActualDelta=NPC->Affinity-PreviousAffinity;
    if(!WorldState()->CommitGameplayTransaction(Next,FGuid::NewGuid()))return Fail(NSLOCTEXT("ICGift","CommitFailed","선물을 전달하지 못했습니다. 다시 시도해 주세요."));
    OutAffinityDelta = ActualDelta;
    const FText Name=Item->DisplayName.IsEmpty()?FText::FromName(ItemID):Item->DisplayName;
    FNumberFormattingOptions Signed;Signed.SetAlwaysSign(true);
    Requester->ShowLocalized(ActualDelta==0?FText::Format(NSLOCTEXT("ICGift","Given","{0} 1개를 선물했습니다."),Name)
        :FText::Format(NSLOCTEXT("ICGift","GivenAffinity","{0} 1개를 선물했습니다. 호감도 {1}"),Name,FText::AsNumber(ActualDelta,&Signed)));
    return true;
}
bool AICNPCBase::CanRecruit() const
{
    const auto* State = WorldState();
    const auto* Character = State ? State->GetStoredCharacter(CharacterID) : nullptr;
    return bInitialized && IsRoutineUnlocked() && Definition.Type == EICNPCType::Recruitable && Definition.bRecruitable && Character
        && Character->Kind == EICCharacterKind::Recruitable && Character->Affinity >= 300
        && Character->Mode == EICCharacterMode::Scheduled && Character->PartySlot == INDEX_NONE
        && !Character->IsDowned();
}

bool AICNPCBase::TryRecruit(AICPlayerController* Requester)
{
    if (!Requester || Requester->GetWorld() != GetWorld() || !bInteracting) return false;
    if (!CanRecruit())
    {
        Requester->ShowLocalized(NSLOCTEXT("ICNPC", "RecruitUnavailable", "현재는 동료로 영입할 수 없습니다."));
        return false;
    }
    auto* State = WorldState();
    bool Occupied[3] = {false, false, false};
    for (const auto& Pair : State->ExportState().Characters)
        if (Pair.Value.PartySlot >= 0 && Pair.Value.PartySlot < UE_ARRAY_COUNT(Occupied))
            Occupied[Pair.Value.PartySlot] = true;
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Occupied); ++Index)
        if (!Occupied[Index] && State->SetPartySlot(CharacterID, Index))
        {
            EndInteraction();
            Requester->ShowLocalized(NSLOCTEXT("ICNPC", "Recruited", "동료가 되었습니다."));
            return true;
        }
    Requester->ShowLocalized(NSLOCTEXT("ICNPC", "PartyFull", "동료는 최대 3명까지 함께할 수 있습니다."));
    return false;
}

bool AICNPCBase::CanDismiss() const
{
    const auto* State = WorldState();
    const auto* Character = State ? State->GetStoredCharacter(CharacterID) : nullptr;
    return bInitialized && Character && Character->Kind == EICCharacterKind::Recruitable
        && Character->Mode == EICCharacterMode::Companion && Character->PartySlot >= 0 && !Character->IsDowned();
}

bool AICNPCBase::TryDismiss(AICPlayerController* Requester)
{
    if (!Requester || Requester->GetWorld() != GetWorld() || !bInteracting || !CanDismiss()) return false;
    if (!WorldState()->SetPartySlot(CharacterID, INDEX_NONE)) return false;
    EndInteraction();
    Requester->ShowLocalized(NSLOCTEXT("ICNPC", "Dismissed", "동료를 해제했습니다."));
    return true;
}

FText AICNPCBase::GetInteractionText() const
{
    IC_TRACE_FUNCTION();
    if(IsSleepingForInteraction())return NSLOCTEXT("ICNPC","SleepingInteraction","(자는 중)");
    return ICText::Get(TEXT("NPC_TalkHint"));
}
bool AICNPCBase::IsSleepingForInteraction() const
{
    if(LifeObjectUser&&LifeObjectUser->IsSleeping())return true;
    const auto* Anim=GetMesh()?Cast<UICCharacterAnimInstance>(GetMesh()->GetAnimInstance()):nullptr;
    return Anim&&Anim->bSleeping;
}
TArray<FICNPCInteractionOption> AICNPCBase::GetInteractionOptions() const
{
    IC_TRACE_FUNCTION();
    TArray<FICNPCInteractionOption> Options;
    auto Add=[&Options](EICNPCInteractionOption Kind,const FText& Label,FName ServiceID,bool bEnabled)
    { FICNPCInteractionOption Option;Option.Option=Kind;Option.Label=Label;Option.ServiceID=ServiceID;Option.bEnabled=bEnabled;Options.Add(Option); };
    if (CanDismiss()) Add(EICNPCInteractionOption::Dismiss, ICText::Get(TEXT("NPC_Dismiss")), NAME_None, true);
    else if (CanRecruit()) Add(EICNPCInteractionOption::Recruit, ICText::Get(TEXT("NPC_Recruit")), NAME_None, true);
    Add(EICNPCInteractionOption::Talk,ICText::Get(TEXT("NPC_Talk")),NAME_None,true);
    Add(EICNPCInteractionOption::Gift,ICText::Get(TEXT("NPC_Gift")),NAME_None,true);

    auto* D=GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    if(D)
    {
        const TArray<FName> Working=GetAvailableServices();FICDefinitionResult R;
        for(const FName ID:Definition.ServiceIDs)
        {
            const auto* Service=D->Find<FICServiceRow>(ID,R);
            if(Service&&Service->Type==EICServiceType::Shop){Add(EICNPCInteractionOption::Trade,ICText::Get(TEXT("NPC_Trade")),ID,Working.Contains(ID));break;}
        }
    }
    Add(EICNPCInteractionOption::End,ICText::Get(TEXT("NPC_EndTalk")),NAME_None,true);
    return Options;
}
