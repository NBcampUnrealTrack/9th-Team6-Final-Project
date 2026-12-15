// 몬스터가 공통으로 사용하는 공격·피격·상태 관리 코드입니다.
// 공격 대상과 스폰 상태를 게임 월드 및 전투 컴포넌트와 맞추며, 사망과 정리도 처리합니다.

#include "Enemy/Character/ICEnemyBase.h"
#include "Enemy/ICMonsterPresentation.h"
#include "Quest/ICFinalTrial.h"
#include "Audio/ICBGMSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "AI/ICAIController.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "BehaviorTree/BehaviorTree.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Debug/ICLog.h"
#include "Quest/ICQuestSubsystem.h"
#include "Components/WidgetComponent.h"
#include "Components/CapsuleComponent.h"
#include "UI/Gameplay/ICCombatFeedbackWidget.h"
#include "UI/Gameplay/ICMonsterHUDLayout.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Misc/Paths.h"
#include "DrawDebugHelpers.h"
#include "HAL/IConsoleManager.h"

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
namespace
{
    TAutoConsoleVariable<int32> CVarMonsterDebugRanges(
        TEXT("ic.Monster.DebugRanges"),
        0,
        TEXT("Show monster aggro, pursuit and hit-distance rings. 0=off (default), 1=on."),
        ECVF_Cheat);

    /** Draw only range rings; text labels are intentionally omitted for clear gameplay view. */
    void DrawMonsterDebugRanges(const AICEnemyBase* Enemy)
    {
        if (!CVarMonsterDebugRanges.GetValueOnGameThread() || !Enemy->HasInitializedEnemy()
            || Enemy->IsHidden() || !Enemy->GetICAbilitySystem() || !Enemy->GetICAbilitySystem()->IsAlive()) return;

        UWorld* World = Enemy->GetWorld();
        const auto* Player = UGameplayStatics::GetPlayerPawn(World, 0);
        if (!Player || FVector::DistSquared(Player->GetActorLocation(), Enemy->GetActorLocation()) > FMath::Square(6000.0)) return;

        const FICMonsterRow& Definition = Enemy->GetMonsterDefinition();
        const auto* AI = Cast<AICAIController>(Enemy->GetController());
        const double AggroRange = AI ? AI->GetMonsterDetectionRangeCm() : Definition.GetNormalDetectionRangeCm();
        const double DamageRange = Definition.GetMaximumHitDistanceCm();
        const double PursuitRange = AI ? AI->GetMonsterPursuitRangeCm()
            : FMath::Min(DamageRange, Definition.GetHitChaseDistanceCm() * Definition.HitAggroRangeMultiplier);

        FVector Center = Enemy->GetActorLocation();
        Center.Z -= Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        Center.Z += 10.0;

        DrawDebugCircle(World, Center, DamageRange, 96, FColor::Red, false, -1.f, SDPG_Foreground, 5.f,
            FVector::ForwardVector, FVector::RightVector, false);
        DrawDebugCircle(World, Center, AggroRange, 96, FColor::Green, false, -1.f, SDPG_Foreground, 2.f,
            FVector::ForwardVector, FVector::RightVector, false);
        DrawDebugCircle(World, Center + FVector(0, 0, 2), PursuitRange, 96, FColor::Cyan, false, -1.f, SDPG_Foreground, 1.5f,
            FVector::ForwardVector, FVector::RightVector, false);
    }
}
#endif
AICEnemyBase::AICEnemyBase()
{
    IC_TRACE_FUNCTION();AbilitySystem=CreateDefaultSubobject<UICAbilitySystemComponent>(TEXT("ICAbilitySystem"));AIControllerClass=AICAIController::StaticClass();AutoPossessAI=EAutoPossessAI::Disabled;Tags.Add(TEXT("IC.Enemy"));
    GetCapsuleComponent()->InitCapsuleSize(42,96);
    GetCapsuleComponent()->SetCanEverAffectNavigation(false);
    GetMesh()->SetRelativeLocation(FVector(0,0,-96));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetCharacterMovement()->bOrientRotationToMovement=false;
    GetCharacterMovement()->bUseControllerDesiredRotation=true;
    GetCharacterMovement()->RotationRate=FRotator(0,540,0);
    bUseControllerRotationYaw=false;
    HealthBar=CreateDefaultSubobject<UWidgetComponent>(TEXT("MonsterHealthBar"));
    HealthBar->SetupAttachment(GetRootComponent());HealthBar->SetWidgetSpace(EWidgetSpace::Screen);
    HealthBar->SetDrawSize({ICMonsterHUDLayout::OverheadWidth, ICMonsterHUDLayout::OverheadHeight});
    HealthBar->SetPivot({.5f,1.f});
    HealthBar->SetRelativeLocation({0,0,140});
    HealthBar->SetCollisionEnabled(ECollisionEnabled::NoCollision);HealthBar->SetCanEverAffectNavigation(false);
    HealthBar->SetVisibility(false);
}
void AICEnemyBase::PostActorCreated()
{
    Super::PostActorCreated();
#if WITH_EDITOR
    if(!IsTemplate()&&GetWorld()&&GetWorld()->WorldType==EWorldType::Editor)PlacementGuid=FGuid::NewGuid();
#endif
}
void AICEnemyBase::PostLoad()
{
    Super::PostLoad();
#if WITH_EDITOR
    if(!IsTemplate()&&!PlacementGuid.IsValid()&&GetActorGuid().IsValid())PlacementGuid=GetActorGuid();
#endif
}
#if WITH_EDITOR
void AICEnemyBase::PostEditImport()
{
    Super::PostEditImport();
    if(!IsTemplate())PlacementGuid=FGuid::NewGuid();
}
#endif
void AICEnemyBase::BeginPlay()
{
    Super::BeginPlay();
    // DT spawns carry no placement GUID and continue to initialize explicitly.
    if(bInitializeWhenPlaced&&(PlacementGuid.IsValid()||IsNetStartupActor()))
    {
        if(!PlacementGuid.IsValid())PlacementGuid=FGuid::NewDeterministicGuid(UWorld::RemovePIEPrefix(GetPathName()));
        if(auto* Spawns=GetWorld()->GetSubsystem<UICSpawnSubsystem>())Spawns->RegisterPlacedMonster(this);
    }
}
bool AICEnemyBase::InitializeEnemy(FName SpawnerID,const FICSpawnSlotDefinition& Slot,const FTransform& Origin,bool bRestoreSavedSlot)
{
    IC_TRACE_FUNCTION();auto* D=GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;FICDefinitionResult R;
    const auto* Row=D?D->Find<FICMonsterRow>(Slot.MonsterID,R):nullptr;if(!Row||!WorldState())return false;
    if(bEnemyInitialized)return SpawnKey==FName(*(SpawnerID.ToString()+TEXT(":")+FString::FromInt(Slot.SpawnSlotIndex)));
    SpawnerDefinitionID=SpawnerID;SlotDefinition=Slot;Definition=*Row;OriginTransform=Origin;bPreserveSavedSlot=bRestoreSavedSlot;
    SpawnKey=FName(*(SpawnerID.ToString()+TEXT(":")+FString::FromInt(Slot.SpawnSlotIndex)));CharacterID=SpawnKey;
    EnableCombat(false,false);const auto& S=Definition.CombatStats;
    AbilitySystem->SetCombatBase(S.MaxHP,S.MaxMP,S.PhysicalAttack,S.MagicAttack,S.Defense,S.MoveSpeedCmPerSecond,S.AttackSpeedMultiplier,S.CriticalChance,S.CriticalMultiplier);
    FICCharacterState State;State.CharacterId=SpawnKey;State.Kind=EICCharacterKind::Background;State.MaxHP=State.HP=S.MaxHP;State.MaxMP=State.MP=S.MaxMP;State.SP=0;State.MaxSP=1;State.Position=Origin.GetLocation();State.Rotation=Origin.Rotator();
    const auto Previous=WorldState()->ExportState();const auto* Saved=Previous.SpawnSlots.Find(SpawnKey);
    const bool bRestore=bRestoreSavedSlot&&Saved&&!Saved->bDefeated&&Saved->MonsterID==Definition.ID;
    if(bRestore)
    {
        const float HealthFraction = Saved->MaxHP > 0.f ? FMath::Clamp(Saved->HP / Saved->MaxHP, 0.f, 1.f) : 1.f;
        State.HP=State.MaxHP * HealthFraction;State.MP=FMath::Clamp(Saved->MP,0.f,State.MaxMP);
        State.Combat=Saved->Combat;State.LastSimPlaySecond=Saved->LastSimPlaySecond;
        // Resume at the authored origin; stale chase positions can be obstructed
        // after streaming or terrain edits. HP, effects and identity are retained.
    }
    if(!AbilitySystem->Restore(State))return false;AbilitySystem->SetOrdinaryStaggerImmunity(Definition.bImmuneToOrdinaryHitStagger);
    GetCharacterMovement()->MaxWalkSpeed=AbilitySystem->Stat(EICStat::MoveSpeed);
    GetCharacterMovement()->bOrientRotationToMovement=false;
    GetCharacterMovement()->bUseControllerDesiredRotation=true;
    GetCharacterMovement()->RotationRate=FRotator(0,540,0);
    if(auto* CharacterMesh=Definition.Mesh.LoadSynchronous())
    {
        if (Definition.Kind != EICMonsterKind::Normal && GetMesh()->GetSkeletalMeshAsset() != CharacterMesh)
            GetMesh()->EmptyOverrideMaterials();
        GetMesh()->SetSkeletalMesh(CharacterMesh);
    }
    ICMonsterPresentation::ApplyMaterialOverrides(*GetMesh(), Definition);
    if(auto* Anim=Definition.AnimationClass.LoadSynchronous())GetMesh()->SetAnimInstanceClass(Anim);
    bEnemyInitialized=true;
    const double FieldHeight=ICMonsterPresentation::NormalFieldHeightCm*FMath::Max(.01f,Definition.VisualScaleMultiplier);
    if(ICMonsterPresentation::FitHeight(GetMesh(),FieldHeight)&&Definition.Kind!=EICMonsterKind::Normal)
        ICMonsterPresentation::SetFeetHeight(GetMesh(),GetActorLocation().Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    PresentAnimation(Definition.IdleAnimation.LoadSynchronous(),true);
    if (Definition.Kind == EICMonsterKind::Normal)
    {
        InitializeOverheadHealthBar();
        const auto Bounds=GetMesh()->CalcBounds(GetMesh()->GetComponentTransform());
        HealthBar->SetWorldLocation(FVector(GetActorLocation().X,GetActorLocation().Y,Bounds.Origin.Z+Bounds.BoxExtent.Z+22));
    }
    auto Next=WorldState()->ExportState();auto& InitialSlot=Next.SpawnSlots.FindOrAdd(SpawnKey);InitialSlot.SpawnerID=SpawnerID;InitialSlot.SlotIndex=Slot.SpawnSlotIndex;InitialSlot.MonsterID=Definition.ID;InitialSlot.MaxHP=State.MaxHP;InitialSlot.HP=State.HP;InitialSlot.MaxMP=State.MaxMP;InitialSlot.MP=State.MP;InitialSlot.bDefeated=false;InitialSlot.bRewardPending=false;if(!bRestore){InitialSlot.bAtlasEncounterTracked=false;InitialSlot.EncounterCounters.Reset();}InitialSlot.IncarnationID=bRestore&&Saved->IncarnationID.IsValid()?Saved->IncarnationID:FGuid::NewGuid();InitialSlot.RespawnReadyAtPlaySecond=0;InitialSlot.RespawnReadyAtGameMinute=0;if(!WorldState()->ApplyWorldProgress(Next))return false;
    if(!FlushToWorldState_Implementation(WorldState()))return false;
    if(!GetController())SpawnDefaultController();if(auto* AI=Cast<AICAIController>(GetController()))AI->StartExecution(nullptr,Definition.BehaviorTree.LoadSynchronous());
    SetActorHiddenInGame(false);SetActorEnableCollision(true);
    return true;
}
void AICEnemyBase::UpdateIdleUpdateRate(double ClosestPlayerDistanceSquared)
{
    const auto* AI = Cast<AICAIController>(GetController());
    const double CombatRange = FMath::Max3(Definition.GetNormalDetectionRangeCm(),
        Definition.GetMaximumHitDistanceCm(), GetAttackRangeCm());
    // Leave room to restore full updates before the player enters combat range.
    const double WakeDistance = FMath::Max(3500.0, CombatRange + 1500.0);
    const double UpdateDistance = WakeDistance + (bReducedIdleUpdate ? 0.0 : 1000.0);
    SetReducedIdleUpdate(ClosestPlayerDistanceSquared > FMath::Square(UpdateDistance)
        && bEnemyInitialized && Definition.Kind == EICMonsterKind::Normal
        && AI && !AI->GetAttackTarget() && !AI->HasMonsterAggroMemory()
        && AbilitySystem && AbilitySystem->IsAlive() && !AbilitySystem->HasRecentCombat()
        && !AbilitySystem->GetActionID().IsValid() && !bReturning);
}

void AICEnemyBase::SetReducedIdleUpdate(bool bReduce)
{
    if (bReduce == bReducedIdleUpdate) return;
    bReducedIdleUpdate = bReduce;
    if (bReduce) FullUpdateTickInterval = GetActorTickInterval();
    const float NewInterval = bReduce ? FMath::Max(FullUpdateTickInterval, 0.2f) : FullUpdateTickInterval;
    PrimaryActorTick.UpdateTickIntervalAndCoolDown(NewInterval);
}

void AICEnemyBase::InitializeOverheadHealthBar()
{
    const auto* Path = TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_MonsterHealthBar.WBP_IC_MonsterHealthBar_C");
    if (auto* WidgetClass = LoadClass<UICMonsterHealthWidget>(nullptr, Path))
    {
        HealthBar->SetWidgetSpace(EWidgetSpace::Screen);
        HealthBar->SetInitialSharedLayerName(TEXT("MonsterHealthScreen"));
        HealthBar->SetInitialLayerZOrder(-1);
        HealthBar->SetDrawSize({ICMonsterHUDLayout::OverheadWidth, ICMonsterHUDLayout::OverheadHeight});
        HealthBar->SetPivot({.5f,1.f});
        HealthBar->SetWidgetClass(WidgetClass);
        HealthBar->InitWidget();
        if (auto* Widget = Cast<UICMonsterHealthWidget>(HealthBar->GetUserWidgetObject())) Widget->SetEnemy(this);
    }
}
bool AICEnemyBase::FlushToWorldState_Implementation(UICWorldStateSubsystem* State)
{
    IC_TRACE_FUNCTION();if(!State||SpawnKey.IsNone()||!AbilitySystem)return true;const auto* Existing = State->GetStoredSpawnSlot(SpawnKey);
    FICSpawnSlotState S = Existing ? *Existing : FICSpawnSlotState{};
    const auto C=AbilitySystem->Capture();
    S.SpawnerID=SpawnerDefinitionID;S.SlotIndex=SlotDefinition.SpawnSlotIndex;S.MonsterID=Definition.ID;S.Position=C.Position;S.Rotation=C.Rotation;S.HP=C.HP;S.MP=C.MP;S.MaxHP=C.MaxHP;S.MaxMP=C.MaxMP;S.Combat=C.Combat;S.LastSimPlaySecond=C.LastSimPlaySecond;
    return State->StoreSpawnSnapshot(SpawnKey, S);
}
bool AICEnemyBase::OutsideLeash() const
{
    IC_TRACE_FUNCTION();return IsOutsideLeash(GetActorLocation());
}
bool AICEnemyBase::IsOutsideLeash(const FVector& WorldLocation) const
{
    IC_TRACE_FUNCTION();const auto Local=OriginTransform.InverseTransformPosition(WorldLocation);return SlotDefinition.LeashShape==EICLeashShape::Radius?Local.SizeSquared()>FMath::Square(SlotDefinition.LeashRadiusCm):!SlotDefinition.OriginRelativeLeashBoundsCm.IsInsideOrOn(Local);
}
bool AICEnemyBase::IsOutsidePursuitArea(const FVector& Location) const
{
    return IsOutsideAILeash(Location)
        || FVector::DistSquared(Location, GetOrigin()) > FMath::Square(FMath::Max(50., GetAIChaseLimitCm()));
}

bool AICEnemyBase::ShouldBeginReturnAfterGrace(const bool bOutsideReturnBoundary, const bool bNoTargetReturn)
{
    // Keep boundary time separate from the no-target return timer; each condition can reset independently.
    double& OutsideSince = bNoTargetReturn ? NoTargetReturnSince : OutsideReturnBoundarySince;
    if (!bOutsideReturnBoundary)
    {
        OutsideSince = -1.0;
        return false;
    }

    const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
    if (OutsideSince < 0.0) OutsideSince = Now;
    return Now - OutsideSince >= FMath::Max(0.0f, ReturnGracePeriodSeconds);
}
void AICEnemyBase::BeginReturn()
{
    IC_TRACE_FUNCTION();if(bReturning||!AbilitySystem->IsAlive())return;bReturning=true;AbilitySystem->CancelAction();AbilitySystem->SetGuarding(false);
    if (auto* AI = Cast<AICAIController>(GetController())) AI->ClearMonsterAggro();
    SetReducedIdleUpdate(false);
    HealthBarHitUntil=-1;if(HealthBar)HealthBar->SetVisibility(false);
    const auto C=AbilitySystem->Capture();for(const auto& E:C.Combat.Effects)AbilitySystem->RemoveStatus(E.InstanceID);
    AbilitySystem->SetLooseGameplayTagCount(ICTags::Returning,1);AbilitySystem->SetVitals(C.MaxHP,C.MaxMP,0);
    HitAnimationUntil=0;
}
void AICEnemyBase::FinishReturn() { IC_TRACE_FUNCTION();if(WorldState()){auto Next=WorldState()->ExportState();if(auto* Slot=Next.SpawnSlots.Find(SpawnKey)){Slot->bAtlasEncounterTracked=false;Slot->EncounterCounters.Reset();WorldState()->ApplyWorldProgress(Next);}}bReturning=false;OutsideReturnBoundarySince=NoTargetReturnSince=-1.0;SetActorRotation(OriginTransform.Rotator());if(auto* AI=Cast<AICAIController>(GetController()))AI->SetControlRotation(OriginTransform.Rotator());AbilitySystem->SetLooseGameplayTagCount(ICTags::Returning,0);FlushToWorldState_Implementation(WorldState()); }
void AICEnemyBase::HandleZeroHP()
{
    SetReducedIdleUpdate(false);
    if (!bDefeatCommitted && GetGameInstance())
    if (auto* Trial = GetGameInstance()->GetSubsystem<UICFinalTrialSubsystem>(); Trial && Trial->OnEnemyDefeated(this))
    {
        bDefeatCommitted = true;
        if (auto* AI = Cast<AICAIController>(GetController())) AI->StopExecution();
        SetActorEnableCollision(false); GetCharacterMovement()->StopMovementImmediately(); HealthBar->SetVisibility(false);
        auto* Death = Definition.DeathAnimation.LoadSynchronous(); PresentAnimation(Death, false);
        SetLifeSpan(Death ? FMath::Max(2.f, Death->GetPlayLength()) : 2.f);
        Super::HandleZeroHP();
        return;
    }
    IC_TRACE_FUNCTION();if(bDefeatCommitted||!WorldState())return;bDefeatCommitted=true;if(auto* AI=Cast<AICAIController>(GetController()))AI->StopExecution();
    WorldState()->FlushParticipants();
    FlushToWorldState_Implementation(WorldState());auto State=WorldState()->ExportState();auto& S=State.SpawnSlots.FindChecked(SpawnKey);S.bDefeated=true;S.HP=0;
    S.RespawnReadyAtPlaySecond=AbilitySystem->PlaySecond()+(SlotDefinition.bOverrideRespawnTime?SlotDefinition.RespawnPlaySeconds:Definition.RespawnPlaySeconds);
    S.RespawnReadyAtGameMinute=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute+FMath::Max(0.,Definition.RespawnGameMinutes);
    State.MonsterKilledAt.Add(SpawnKey,AbilitySystem->PlaySecond());if(Definition.Kind!=EICMonsterKind::Normal)State.DefeatedBosses.Add(Definition.ID);S.bRewardPending=true;
    if(!WorldState()->ApplyWorldProgress(State)){bDefeatCommitted=false;UE_LOG(LogICWorldState,Error,TEXT("[Enemy.DeathCommitFailed] %s"),*SpawnKey.ToString());return;}
    if (UICQuestSubsystem* Quests = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICQuestSubsystem>() : nullptr)
    {
        Quests->ReportObjectiveEvent(EICQuestObjectiveType::Defeat, Definition.ID, 1, S.IncarnationID);
    }
    auto Rewards=WorldState()->ExportState();FString Reason;if(FICRewardService::PrepareMonsterDefeat(Rewards,SpawnKey,Definition,AbilitySystem->Definitions(),AbilitySystem->PlaySecond(),Reason))WorldState()->CommitGameplayTransaction(Rewards,Rewards.SpawnSlots.FindChecked(SpawnKey).IncarnationID);
    else UE_LOG(LogICInventory,Warning,TEXT("[Enemy.RewardPending] Key=%s Reason=%s"),*SpawnKey.ToString(),*Reason);
    UE_LOG(LogICWorldState,Log,TEXT("[Enemy.Defeated] Key=%s ReadyAt=%.2f"),*SpawnKey.ToString(),S.RespawnReadyAtPlaySecond);SetActorEnableCollision(false);
    GetCharacterMovement()->StopMovementImmediately();HealthBar->SetVisibility(false);
    auto* Death=Definition.DeathAnimation.LoadSynchronous();PresentAnimation(Death,false);
    const float DeathSeconds=Death?FMath::Max(1.f,Death->GetPlayLength()):1.f;
    if(Definition.Kind==EICMonsterKind::RegionalBoss)
    {
        // 지역 보스는 쓰러진 채로 잠시 남아 있다가 천천히 투명해지며 사라진다.
        // 머티리얼의 IC_Fade 파라미터(1→0)로 디더 페이드한다. 파라미터가 없는 머티리얼은 그냥 그대로 남았다가 사라진다.
        constexpr float HoldSeconds=4.f,FadeSeconds=2.5f;
        SetLifeSpan(DeathSeconds+HoldSeconds+FadeSeconds+.2f);
        const double FadeStart=GetWorld()->GetTimeSeconds()+DeathSeconds+HoldSeconds;
        FTimerHandle FadeTimer;
        GetWorldTimerManager().SetTimer(FadeTimer,FTimerDelegate::CreateWeakLambda(this,[this,FadeStart,FadeSeconds]()
        {
            const double Progress=(GetWorld()->GetTimeSeconds()-FadeStart)/FadeSeconds;
            if(Progress<0)return;
            GetMesh()->SetScalarParameterValueOnMaterials(TEXT("IC_Fade"),FMath::Clamp(1.f-float(Progress),0.f,1.f));
        }),.05f,true);
    }
    else SetLifeSpan(DeathSeconds);
    Super::HandleZeroHP();
}
void AICEnemyBase::EndPlay(const EEndPlayReason::Type Reason)
{
    IC_TRACE_FUNCTION();if(!bSuppressPersistence&&!bDefeatCommitted&&WorldState()&&!SpawnKey.IsNone())
    {FlushToWorldState_Implementation(WorldState());if(!bPreserveSavedSlot){auto State=WorldState()->ExportState();auto& S=State.SpawnSlots.FindChecked(SpawnKey);S.Position=OriginTransform.GetLocation();S.Rotation=OriginTransform.Rotator();S.HP=S.MaxHP;S.MP=S.MaxMP;S.Combat=FICCombatState();WorldState()->ApplyWorldProgress(State);}}
    Super::EndPlay(Reason);
}
void AICEnemyBase::PresentAnimation(UAnimSequence* Animation,bool Loop,float Rate)
{
    if(!Animation)return;
    PresentedAnimation=Animation;GetMesh()->PlayAnimation(Animation,Loop);GetMesh()->SetPlayRate(Rate);
}
void AICEnemyBase::PlayHitReaction()
{
    if(!bEnemyInitialized)return;
    HealthBarHitUntil=AbilitySystem->PlaySecond()+8.;
    if(!UICBGMSubsystem::CanPlayEffects(GetWorld()))
    {UE_LOG(LogICCore,Verbose,TEXT("[Enemy.HitCue.Suppressed] Actor=%s"),*GetName());return;}
    UE_LOG(LogICCore,Verbose,TEXT("[Enemy.HitCue.Play] Actor=%s"),*GetName());
    const FVector Impact=GetMesh()->Bounds.Origin;
    if(auto* VFX=Definition.HitVFX.LoadSynchronous())UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(),VFX,Impact,FRotator::ZeroRotator,FVector::OneVector,true,true,ENCPoolMethod::AutoRelease);
    // 지역 보스는 잔타격에 움찔하거나 비명을 지르지 않고 패턴을 이어 간다.
    // HP 구간 이벤트(80% 그로기, 60% 광폭화 포효, 30% 그로기)에서만 크게 반응한다.
    if(Definition.Kind==EICMonsterKind::RegionalBoss)
    {
        PlayBossHPEvent();
        return;
    }
    // 다단히트·지속 피해로 짧게 연달아 맞을 때 피격음이 겹쳐 반복되지 않게 간격을 둔다.
    if(auto* Sound=Definition.HitSound.LoadSynchronous())
    {
        const double Now=GetWorld()->GetTimeSeconds();
        if(Now<LastHitSoundAt||Now-LastHitSoundAt>=.6){LastHitSoundAt=Now;UGameplayStatics::PlaySoundAtLocation(this,Sound,GetActorLocation());}
    }
    float SkillRate=1.f;
    const bool bR17SkillAnimation=AbilitySystem->GetR17SkillAnimation(SkillRate)!=nullptr;
    if(!bDefeatCommitted && !bR17SkillAnimation)
        if(auto* Animation=Definition.HitAnimation.LoadSynchronous())
        {
            HitAnimationUntil=AbilitySystem->PlaySecond()+.5;
            PresentAnimation(Animation,false,FMath::Max(.1f,Animation->GetPlayLength()/.5f));
        }
}
namespace
{
    /** 같은 드래곤 애니메이션 폴더의 다른 시퀀스(ScreamAnim, SleepAnim 등)를 찾는다. 없으면 nullptr. */
    UAnimSequence* ICSiblingAnimation(const TSoftObjectPtr<UAnimSequence>& Reference,const TCHAR* Name)
    {
        const FString Package=Reference.ToSoftObjectPath().GetLongPackageName();
        if(Package.IsEmpty())return nullptr;
        const FString Path=FPaths::GetPath(Package)/Name+TEXT(".")+Name;
        return LoadObject<UAnimSequence>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
}
void AICEnemyBase::PlayBossHPEvent()
{
    if(bDefeatCommitted||!AbilitySystem)return;
    const FICCharacterState Snapshot=AbilitySystem->Capture();
    if(Snapshot.MaxHP<=0||Snapshot.HP<=0)return;
    const double Ratio=Snapshot.HP/Snapshot.MaxHP;
    if(Ratio>=.999)BossHPEventIndex=0;   // 복귀 등으로 다시 가득 차면 처음부터
    static constexpr double Thresholds[]={.8,.6,.3};
    constexpr int32 Count=UE_ARRAY_COUNT(Thresholds);
    if(BossHPEventIndex>=Count||Ratio>Thresholds[BossHPEventIndex])return;
    // 한 방에 여러 구간을 넘으면 가장 낮은 구간 하나만 연출한다.
    while(BossHPEventIndex+1<Count&&Ratio<=Thresholds[BossHPEventIndex+1])++BossHPEventIndex;
    const bool bRage=BossHPEventIndex==1;
    ++BossHPEventIndex;
    AbilitySystem->CancelAction();
    if(auto* Sound=Definition.HitSound.LoadSynchronous())
    {LastHitSoundAt=GetWorld()->GetTimeSeconds();UGameplayStatics::PlaySoundAtLocation(this,Sound,GetActorLocation(),bRage?1.4f:1.f,bRage?.8f:1.f);}
    const double Now=AbilitySystem->PlaySecond();
    if(bRage)
    {
        // 광폭화: 포효 + 발밑 충격파. 이후 HP 조건이 열리는 광폭 패턴이 우선 선택된다.
        constexpr double Seconds=2.2;
        HitAnimationUntil=Now+Seconds;
        if(auto* Roar=ICSiblingAnimation(Definition.IdleAnimation,TEXT("ScreamAnim")))
            PresentAnimation(Roar,false,FMath::Max(.1f,float(Roar->GetPlayLength()/Seconds)));
        if(auto* Wave=LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave")))
            UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(),Wave,GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),FRotator::ZeroRotator,FVector(8,8,3),true,true,ENCPoolMethod::AutoRelease);
        UE_LOG(LogICCore,Log,TEXT("[Boss.HPEvent] Actor=%s Event=Rage HP=%.0f%%"),*GetName(),Ratio*100.);
        return;
    }
    // 그로기: 1초간 크게 휘청이며 공격하지 않는다.
    constexpr double Seconds=1.0;
    HitAnimationUntil=Now+Seconds;
    if(auto* Hit=Definition.HitAnimation.LoadSynchronous())
        PresentAnimation(Hit,false,FMath::Max(.1f,float(Hit->GetPlayLength()/Seconds)));
    UE_LOG(LogICCore,Log,TEXT("[Boss.HPEvent] Actor=%s Event=Groggy HP=%.0f%%"),*GetName(),Ratio*100.);
}
bool AICEnemyBase::IsHitStaggered() const
{
    return bEnemyInitialized&&AbilitySystem&&AbilitySystem->PlaySecond()<HitAnimationUntil;
}
bool AICEnemyBase::ShouldShowHealthBar() const
{
    if (Definition.Kind != EICMonsterKind::Normal) return false;
    if(!bEnemyInitialized||bDefeatCommitted||bReturning||!AbilitySystem||!AbilitySystem->IsAlive()
        ||!UICGameUserSettings::Get()->bEnemyHealthBars)return false;
    const auto* AI=Cast<AICAIController>(GetController());
    const auto* Target=AI?AI->GetAttackTarget():nullptr;
    const bool Chasing=IsValid(Target)&&IsHostileTo(Target)&&Target->GetICAbilitySystem()&&Target->GetICAbilitySystem()->IsAlive();
    if (Chasing || AbilitySystem->PlaySecond() < HealthBarHitUntil) return true;
    const auto* Player = Cast<AICPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
    return Player && Player->GetHUDCombatTarget() == this;
}
void AICEnemyBase::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    DrawMonsterDebugRanges(this);
#endif
    if(HealthBar)
    {
        const bool Show = ShouldShowHealthBar();
        if (HealthBar->IsVisible() != Show)
        {
            HealthBar->SetVisibility(Show);
            HealthBar->SetComponentTickEnabled(true);
        }
        // A collapsed UUserWidget cannot tick itself back into view.
        if(Show)if(auto* Widget=Cast<UICMonsterHealthWidget>(HealthBar->GetUserWidgetObject()))Widget->RefreshHealth();
    }
    if(!bEnemyInitialized||bDefeatCommitted||!AbilitySystem->IsAlive()||!Definition.AnimationClass.IsNull())return;
    float PendingSkillRate=1.f;
    if(AbilitySystem->PlaySecond()<HitAnimationUntil && !AbilitySystem->GetR17SkillAnimation(PendingSkillRate))return;
    const FGuid Action=AbilitySystem->GetActionID();
    if(Action.IsValid()&&!IsReturning())
    {
        // 돌진(스킬 이동) 중에는 달리기 모션을 빠르게 돌리고, 이동이 끝나면 대기 자세로 돌아간다.
        if(AbilitySystem->IsSkillMoving())
        {
            if(auto* Run=Definition.MoveAnimation.LoadSynchronous();Run&&PresentedAnimation!=Run)PresentAnimation(Run,true,1.8f);
            PresentedAction=Action;bSkillDashPresented=true;
            return;
        }
        if(bSkillDashPresented)
        {
            bSkillDashPresented=false;
            if(auto* Idle=Definition.IdleAnimation.LoadSynchronous())PresentAnimation(Idle,true);
            return;
        }
        if(Action!=PresentedAction)
        {
            PresentedAction=Action;
            float SkillRate=1.f;
            if(auto* Animation=AbilitySystem->GetR17SkillAnimation(SkillRate))
                PresentAnimation(Animation,false,SkillRate);
            else if(auto* AttackAnimation=Definition.AttackAnimation.LoadSynchronous())
                PresentAnimation(AttackAnimation,false,AttackAnimation->GetPlayLength()/.8f);
        }
        return;
    }
    PresentedAction.Invalidate();bSkillDashPresented=false;
    auto* Animation=GetVelocity().SizeSquared2D()>25?Definition.MoveAnimation.LoadSynchronous():Definition.IdleAnimation.LoadSynchronous();
    if(Animation&&Animation!=PresentedAnimation)PresentAnimation(Animation,true);
}
