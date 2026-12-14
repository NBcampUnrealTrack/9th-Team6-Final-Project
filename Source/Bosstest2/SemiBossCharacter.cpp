// 중간 보스의 공격 실행, 피격과 전투 연출을 담당합니다.
// 패턴별 실행 상태와 재사용 시간 등을 저장해 다음 행동과 연결합니다.

#include "SemiBossCharacter.h"
#include "SemiBossAIController.h"
#include "CombatMotionLibrary.h"
#include "AIController.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimInstance.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "UObject/ConstructorHelpers.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/ICGameplayTags.h"

ASemiBossCharacter::ASemiBossCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    AIControllerClass = ASemiBossAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    bUseControllerRotationYaw = false;
    GetCapsuleComponent()->InitCapsuleSize(100.0f,120.0f);
    GetCharacterMovement()->MaxWalkSpeed = 310.0f;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0,300,0);
    GetMesh()->SetRelativeLocation(FVector(0,0,-120));
    GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
    GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    CombatDisplay = CreateDefaultSubobject<UMonsterCombatDisplayComponent>(TEXT("CombatDisplay"));
    CombatDisplay->bShowStatusText = false; // 상태 확인용 머리 위 글씨는 끄고 바닥 범위 표시만 남긴다.
    PatternSetAsset = TSoftObjectPtr<UMonsterPatternSet>(FSoftObjectPath(TEXT("/Game/BossTest/Combat/DA_SemiBossPatterns.DA_SemiBossPatterns")));
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(TEXT("/Game/ParagonSevarog/Characters/Heroes/Sevarog/Meshes/Sevarog.Sevarog"));
    if (MeshAsset.Succeeded()) GetMesh()->SetSkeletalMesh(MeshAsset.Object);
    static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Idle(TEXT("/Game/ParagonSevarog/Characters/Heroes/Sevarog/Animations/Idle.Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Move(TEXT("/Game/ParagonSevarog/Characters/Heroes/Sevarog/Animations/Jog_Fwd.Jog_Fwd"));
    static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Death(TEXT("/Game/ParagonSevarog/Characters/Heroes/Sevarog/Animations/Death_front.Death_front"));
    if (Idle.Succeeded()) IdleAnimation=Idle.Object;
    if (Move.Succeeded()) MoveAnimation=Move.Object;
    if (Death.Succeeded()) DeathAnimation=Death.Object;
}

void ASemiBossCharacter::SyncAfterEnemyInitialized()
{
    // The shared initializer owns GAS stats, persistence, rewards and quests;
    // the research boss keeps its own mesh proportions and animation playback.
    bEnemySyncDone=true;
    MaxHealth=AbilitySystem->Capture().MaxHP;
    CurrentHealth=AbilitySystem->Capture().HP;
    HomeLocation=GetActorLocation();
    UE_LOG(LogTemp,Display,TEXT("[Boss] %s enemy init mesh scale %s -> %s"),*GetName(),
        *GetMesh()->GetRelativeScale3D().ToString(),*AuthoredMeshTransform.GetScale3D().ToString());
    GetMesh()->SetRelativeTransform(AuthoredMeshTransform);
    GetCharacterMovement()->bUseControllerDesiredRotation=false;
    GetCharacterMovement()->bOrientRotationToMovement=true;
    GetCharacterMovement()->RotationRate=FRotator(0,300,0);
    UCombatMotionLibrary::ConfigureNPC(GetMesh());
    PlaySequence(IdleAnimation,true);
    RefreshGASProtection();
}

void ASemiBossCharacter::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    // 공용 몬스터 초기화가 메시를 줄이기 전에 보스 원래 메시 크기를 기억한다.
    // 레벨에 배치된 인스턴스는 에디터 도구·초기화로 이미 줄어든 값이 저장돼 있을 수 있어서 블루프린트 기본값을 기준으로 삼는다.
    AuthoredMeshTransform=GetMesh()->GetRelativeTransform();
    if(const ASemiBossCharacter* Defaults=GetClass()->GetDefaultObject<ASemiBossCharacter>(); Defaults && Defaults!=this && Defaults->GetMesh())
    {
        const FTransform ClassTransform=Defaults->GetMesh()->GetRelativeTransform();
        if(!ClassTransform.GetScale3D().Equals(AuthoredMeshTransform.GetScale3D(),0.01f))
            UE_LOG(LogTemp,Warning,TEXT("[Boss] %s placed mesh scale %s differs from blueprint %s; using blueprint"),*GetName(),
                *AuthoredMeshTransform.GetScale3D().ToString(),*ClassTransform.GetScale3D().ToString());
        AuthoredMeshTransform=ClassTransform;
    }
}

void ASemiBossCharacter::BeginPlay()
{
    Super::BeginPlay();
    HomeLocation=GetActorLocation();
    Tags.AddUnique(TEXT("IC.Enemy"));
    GetCharacterMovement()->bUseControllerDesiredRotation=false;
    if(!HasInitializedEnemy())
    {
        EnableCombat(false,false);
        AbilitySystem->SetCombatBase(MaxHealth,0,32,32,0,310,1,0,1.5);
        FICCharacterState State;State.CharacterId=GetFName();State.Kind=EICCharacterKind::Background;
        State.MaxHP=State.HP=MaxHealth;State.MaxMP=State.MP=0;State.SP=0;State.MaxSP=1;
        AbilitySystem->Restore(State);
    }
    CurrentHealth=AbilitySystem->Capture().HP;
    AbilitySystem->SetOrdinaryStaggerImmunity(true);
    AbilitySystem->OnStateChanged.AddUniqueDynamic(this,&ASemiBossCharacter::CombatStateChanged);
    RefreshGASProtection();
    LoadedPatterns=PatternSetAsset.LoadSynchronous();
    UCombatMotionLibrary::ConfigureNPC(GetMesh());
    PlaySequence(IdleAnimation,true);
}

void ASemiBossCharacter::PlaySequence(UAnimSequenceBase* Animation,bool bLoop,float PlayRate,bool bHoldLastFrame)
{
    if (!Animation) return;
    if(GetMesh()->GetAnimationMode()==EAnimationMode::AnimationBlueprint)
    {
        if(bLoop) UCombatMotionLibrary::StopAction(GetMesh());
        else UCombatMotionLibrary::PlayAction(GetMesh(),Animation,PlayRate,0.12f,0.20f,bHoldLastFrame);
        return;
    }
    GetMesh()->PlayAnimation(Animation,bLoop);
    if (UAnimSingleNodeInstance* Instance=GetMesh()->GetSingleNodeInstance())
    {
        Instance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
        Instance->SetPlayRate(PlayRate);
    }
}

void ASemiBossCharacter::UpdateLocomotion()
{
    if(GetMesh()->GetAnimationMode()==EAnimationMode::AnimationBlueprint) return;
    UAnimSequenceBase* Desired=GetVelocity().SizeSquared2D()>64.0f ? MoveAnimation.Get() : IdleAnimation.Get();
    UAnimSingleNodeInstance* Instance=GetMesh()->GetSingleNodeInstance();
    if (Desired && (!Instance || Instance->GetCurrentAsset()!=Desired)) PlaySequence(Desired,true);
}

bool ASemiBossCharacter::TryStartAttackPattern(AActor* Target,FName RequestedPattern)
{
    if (bDead || bAttackActive || !IsValid(Target) || !LoadedPatterns) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    const float Distance=FVector::Dist2D(GetActorLocation(),Target->GetActorLocation());
    TArray<const FMonsterAttackPattern*> Candidates;
    float TotalWeight=0.0f;
    for (const FMonsterAttackPattern& Pattern:LoadedPatterns->Patterns)
    {
        const double* Cooldown=ReadyAt.Find(Pattern.PatternId);
        if (!Pattern.Animation || Pattern.PatternId.IsNone() || Pattern.SelectionWeight<=0 ||
            (!RequestedPattern.IsNone() && RequestedPattern!=Pattern.PatternId) ||
            Distance<Pattern.MinRange || Distance>Pattern.MaxRange || (Cooldown && Now<*Cooldown)) continue;
        Candidates.Add(&Pattern);
        TotalWeight+=Pattern.SelectionWeight*(Pattern.PatternId==LastPatternId ? 0.35f : 1.0f);
    }
    if (Candidates.IsEmpty()) return false;
    float Roll=FMath::FRandRange(0.0f,TotalWeight);
    const FMonsterAttackPattern* Chosen=Candidates.Last();
    for (const FMonsterAttackPattern* Candidate:Candidates)
    {
        Roll-=Candidate->SelectionWeight*(Candidate->PatternId==LastPatternId ? 0.35f : 1.0f);
        if (Roll<=0) { Chosen=Candidate; break; }
    }
    ActivePattern=*Chosen;
    AttackForward=(Target->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
    if (AttackForward.IsNearlyZero()) AttackForward=GetActorForwardVector();
    AttackOrigin=ActivePattern.Execution==EMonsterPatternExecution::TargetArea ? Target->GetActorLocation() : GetActorLocation();
    ChargeLength=0;
    if (ActivePattern.Execution==EMonsterPatternExecution::Charge)
    {
        FVector End=GetActorLocation()+AttackForward*FMath::Min(ActivePattern.ChargeDistance,Distance+200.0f);
        const FVector HomeOffset=(End-HomeLocation).GetSafeNormal2D();
        if (FVector::Dist2D(End,HomeLocation)>HomeLeashRadius-200) End=HomeLocation+HomeOffset*(HomeLeashRadius-200);
        UNavigationSystemV1* Navigation=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
        FNavLocation Projected;
        if (!Navigation || !Navigation->ProjectPointToNavigation(End,Projected,FVector(250,250,500))) return false;
        ChargeEnd=Projected.Location+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        AttackForward=(ChargeEnd-GetActorLocation()).GetSafeNormal2D();
        ChargeLength=FVector::Dist2D(GetActorLocation(),ChargeEnd);
        if (ChargeLength<100) return false;
    }
    if (AAIController* AI=Cast<AAIController>(GetController())) AI->StopMovement();
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->bOrientRotationToMovement=false;
    ActiveTarget=Target;
    bAttackActive=true; bDamageResolved=false; bChargeActive=false; bRecovery=false; bLastAttackHit=false;
    ChargeTravelled=0;
    ImpactAt=Now+FMath::Max(0.0f,ActivePattern.DamageDelaySeconds);
    FinishAt=ImpactAt+FMath::Max(0.15f,ActivePattern.RecoverySeconds);
    if (ActivePattern.Execution==EMonsterPatternExecution::Charge) FinishAt+=ChargeLength/FMath::Max(1.0f,ActivePattern.ChargeSpeed);
    ReadyAt.Add(ActivePattern.PatternId,Now+ActivePattern.CooldownSeconds);
    LastPatternId=ActivePattern.PatternId;
    const float TotalDuration=FMath::Max(0.1f,static_cast<float>(FinishAt-Now));
    PlaySequence(ActivePattern.Animation,false,ActivePattern.Animation->GetPlayLength()/TotalDuration);
    UE_LOG(LogTemp,Display,TEXT("SemiBoss started %s"),*ActivePattern.PatternId.ToString());
    return true;
}

void ASemiBossCharacter::TickEnemySync(bool bFullSync)
{
    if(!bEnemySyncDone && HasInitializedEnemy())
    {
        if(bFullSync) SyncAfterEnemyInitialized();
        else
        {
            // 최종 보스는 자체 등장 연출·체력 흐름을 쓰므로 메시 크기만 되돌린다.
            bEnemySyncDone=true;
            UE_LOG(LogTemp,Display,TEXT("[Boss] %s enemy init mesh scale %s -> %s"),*GetName(),
                *GetMesh()->GetRelativeScale3D().ToString(),*AuthoredMeshTransform.GetScale3D().ToString());
            GetMesh()->SetRelativeTransform(AuthoredMeshTransform);
        }
    }
    // 공용 몬스터 초기화(재스폰·리셋 포함)는 메시를 일반 몬스터 키로 줄여 버린다.
    // 보스는 배치할 때의 메시 크기·위치를 유지해야 하므로 바뀌면 즉시 되돌린다.
    else if(bEnemySyncDone && !GetMesh()->GetRelativeScale3D().Equals(AuthoredMeshTransform.GetScale3D(),0.01f))
    {
        UE_LOG(LogTemp,Warning,TEXT("[Boss] %s mesh scale %s -> restore %s"),*GetName(),
            *GetMesh()->GetRelativeScale3D().ToString(),*AuthoredMeshTransform.GetScale3D().ToString());
        GetMesh()->SetRelativeTransform(AuthoredMeshTransform);
    }
}

void ASemiBossCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    TickEnemySync();
    if (bDead) return;
    if (!bAttackActive) { UpdateLocomotion(); return; }
    const double Now=GetWorld()->GetTimeSeconds();
    if(!bChargeActive) SetActorRotation(FMath::RInterpTo(GetActorRotation(),AttackForward.Rotation(),DeltaSeconds,14));
    if (Now>=ImpactAt && !bDamageResolved)
    {
        bDamageResolved=true;
        if (ActivePattern.Execution==EMonsterPatternExecution::Charge)
        {
            bChargeActive=true;
            PlaySequence(MoveAnimation,true,1.7f);
        }
        else ResolveInstantAttack();
    }
    if (bChargeActive) UpdateCharge(DeltaSeconds);
    if (Now>=FinishAt)
    {
        bAttackActive=false;ActiveTarget.Reset();
        GetCharacterMovement()->bOrientRotationToMovement=true;
        UpdateLocomotion();
    }
}

bool ASemiBossCharacter::HasClearDamagePath(AActor* Target,const FVector& From) const
{
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SemiBossDamage),false,this);
    Params.AddIgnoredActor(Target);
    return !GetWorld()->LineTraceSingleByChannel(Hit,From,Target->GetActorLocation(),ECC_Visibility,Params);
}

bool ASemiBossCharacter::IsTargetInsideStrike(const FVector& Point) const
{
    if (FMath::Abs(Point.Z-AttackOrigin.Z)>300) return false;
    const FVector Delta=Point-AttackOrigin;
    const float Distance=Delta.Size2D();
    if (ActivePattern.Execution==EMonsterPatternExecution::TargetArea) return Distance<=ActivePattern.AreaRadius;
    if (Distance<ActivePattern.MinRange || Distance>ActivePattern.MaxRange) return false;
    return Distance<1 || FVector::DotProduct(Delta.GetSafeNormal2D(),AttackForward)>=FMath::Cos(FMath::DegreesToRadians(ActivePattern.HitHalfAngleDegrees));
}

void ASemiBossCharacter::ApplyHitToTarget()
{
    AActor* Target=ActiveTarget.Get();
    if (!IsValid(Target) || bLastAttackHit) return;
    DealCombatDamage(Target,ActivePattern.Damage);
    bLastAttackHit=true;
}

void ASemiBossCharacter::ResolveInstantAttack()
{
    DamageFlashUntil=GetWorld()->GetTimeSeconds()+0.18;
    AActor* Target=ActiveTarget.Get();
    if (IsValid(Target) && IsTargetInsideStrike(Target->GetActorLocation()) && HasClearDamagePath(Target,AttackOrigin)) ApplyHitToTarget();
    bRecovery=true;
}

void ASemiBossCharacter::UpdateCharge(float DeltaSeconds)
{
    const FVector Previous=GetActorLocation();
    const float Step=FMath::Min(FMath::Max(1.0f,ActivePattern.ChargeSpeed)*DeltaSeconds,ChargeLength-ChargeTravelled);
    FHitResult Hit;
    AddActorWorldOffset(AttackForward*Step,true,&Hit);
    const FVector Current=GetActorLocation();
    ChargeTravelled+=FVector::Dist2D(Previous,Current);
    AActor* Target=ActiveTarget.Get();
    if (IsValid(Target) && !bLastAttackHit && FMath::Abs(Target->GetActorLocation().Z-Current.Z)<300)
    {
        FVector Point=Target->GetActorLocation();Point.Z=0;
        FVector A=Previous;A.Z=0;FVector B=Current;B.Z=0;
        if (FVector::DistSquared(Point,FMath::ClosestPointOnSegment(Point,A,B))<=FMath::Square(ActivePattern.ChargeHalfWidth) && HasClearDamagePath(Target,Current)) ApplyHitToTarget();
    }
    if (Hit.bBlockingHit || ChargeTravelled>=ChargeLength-2) EnterRecovery();
}

void ASemiBossCharacter::EnterRecovery()
{
    bChargeActive=false;bRecovery=true;
    GetCharacterMovement()->StopMovementImmediately();
    FinishAt=GetWorld()->GetTimeSeconds()+FMath::Max(0.15f,ActivePattern.RecoverySeconds);
    PlaySequence(IdleAnimation,true);
}

void ASemiBossCharacter::CancelAttackPattern()
{
    UCombatMotionLibrary::StopAction(GetMesh(),0.14f);
    bAttackActive=false;bChargeActive=false;bRecovery=false;ActiveTarget.Reset();
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->bOrientRotationToMovement=true;
    if (!bDead) UpdateLocomotion();
}

float ASemiBossCharacter::TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer)
{
    if(!CanBeDamaged() || IsGASDamageProtected() || bDead || !AbilitySystem || Amount<=0) return 0;
    const float Before=AbilitySystem->Capture().HP;
    UICAbilitySystemComponent* Source=nullptr;
    if(auto* Character=Cast<AICCharacterBase>(Causer)) Source=Character->GetICAbilitySystem();
    if(!Source && EventInstigator) if(auto* Character=Cast<AICCharacterBase>(EventInstigator->GetPawn())) Source=Character->GetICAbilitySystem();
    FICAttackCapture Attack;Attack.Magnitude=Amount;
    AbilitySystem->ApplyDamage(Attack,Source,false,true,false,true);
    return FMath::Max(0.f,Before-static_cast<float>(AbilitySystem->Capture().HP));
}

void ASemiBossCharacter::CombatStateChanged()
{
    if(bSyncingCombatHealth || !AbilitySystem) return;
    const float Previous=CurrentHealth;
    CurrentHealth=AbilitySystem->Capture().HP;
    if(!FMath::IsNearlyEqual(Previous,CurrentHealth)) OnCombatHealthChanged(Previous,CurrentHealth);
}

void ASemiBossCharacter::RestoreHealthForPhase(float Health)
{
    TGuardValue<bool> Guard(bSyncingCombatHealth,true);
    CurrentHealth=FMath::Clamp(Health,0.f,MaxHealth);
    if(AbilitySystem)
    {
        AbilitySystem->SetVitals(CurrentHealth,AbilitySystem->Capture().MP,0);
        if(CurrentHealth>0)
        {
            AbilitySystem->SetLooseGameplayTagCount(ICTags::Dead,0);
            AbilitySystem->SetLooseGameplayTagCount(ICTags::Downed,0);
            bZeroHPHandled=false;
        }
    }
}

void ASemiBossCharacter::RefreshGASProtection()
{
    if(!AbilitySystem) return;
    const bool Protected=!CanBeDamaged() || IsGASDamageProtected();
    if(Protected==bBossProtectionApplied) return;
    bBossProtectionApplied=Protected;
    if(Protected) AbilitySystem->AddLooseGameplayTag(ICTags::Invulnerable);
    else AbilitySystem->RemoveLooseGameplayTag(ICTags::Invulnerable);
}

bool ASemiBossCharacter::DealCombatDamage(AActor* Target,float Amount)
{
    auto* Character=Cast<AICCharacterBase>(Target);
    if(!Character || !Character->GetICAbilitySystem() || !AbilitySystem) return false;
    FICAttackCapture Attack;Attack.Magnitude=Amount;
    return Character->GetICAbilitySystem()->ApplyDamage(Attack,AbilitySystem,false,true,false,true);
}

void ASemiBossCharacter::OnCombatHealthChanged(float Previous,float Health)
{
    if(Health<=0 && !HandleHealthDepleted()) CompleteCombatDefeat();
}

void ASemiBossCharacter::HandleZeroHP()
{
    if(IsGASDamageProtected()) return;
    if(!bDead && !HandleHealthDepleted()) CompleteCombatDefeat();
}

void ASemiBossCharacter::CompleteCombatDefeat()
{
    if(bDead) return;
    bDead=true;CancelAttackPattern();
    if(HasInitializedEnemy()) AICEnemyBase::HandleZeroHP();
    else AICCharacterBase::HandleZeroHP();
    if(auto* AI=Cast<AAIController>(GetController()))
    { AI->StopMovement();if(AI->GetBrainComponent()) AI->GetBrainComponent()->StopLogic(TEXT("GAS boss defeated")); }
    GetCharacterMovement()->DisableMovement();SetActorEnableCollision(false);
    PlaySequence(DeathAnimation,false,1,true);
    SetLifeSpan(DeathAnimation ? DeathAnimation->GetPlayLength()+1 : 2);
}

FMonsterCombatDisplayState ASemiBossCharacter::GetCombatDisplayState() const
{
    FMonsterCombatDisplayState State;
    State.MaxRange=420;
    State.Stage=bDead ? EMonsterCombatStage::Dead : EMonsterCombatStage::Idle;
    if (!bAttackActive || bDead) return State;
    State.AttackName=ActivePattern.DisplayName.IsEmpty() ? FText::FromName(ActivePattern.PatternId) : ActivePattern.DisplayName;
    State.bUseFixedCenter=true;State.Center=AttackOrigin;State.Facing=AttackForward;
    State.MinRange=ActivePattern.MinRange;State.MaxRange=ActivePattern.MaxRange;
    State.HalfAngleDegrees=ActivePattern.HitHalfAngleDegrees;
    State.Shape=EMonsterAttackDisplayShape::Sector;
    if (ActivePattern.Execution==EMonsterPatternExecution::TargetArea)
    {
        State.Shape=EMonsterAttackDisplayShape::Circle;State.MinRange=0;State.MaxRange=ActivePattern.AreaRadius;
    }
    else if (ActivePattern.Execution==EMonsterPatternExecution::Charge)
    {
        State.Shape=EMonsterAttackDisplayShape::Lane;State.MinRange=0;State.MaxRange=ChargeLength;
        State.LaneHalfWidth=ActivePattern.ChargeHalfWidth;
    }
    State.Stage=!bDamageResolved ? EMonsterCombatStage::Windup : bChargeActive ? EMonsterCombatStage::Active :
        GetWorld()->GetTimeSeconds()<DamageFlashUntil ? EMonsterCombatStage::DamageCheck : EMonsterCombatStage::Recovery;
    if (!bDamageResolved)
    {
        State.WindupDurationSeconds=FMath::Max(0.0f,ActivePattern.DamageDelaySeconds);
        State.WindupRemainingSeconds=FMath::Clamp(static_cast<float>(ImpactAt-GetWorld()->GetTimeSeconds()),0.0f,State.WindupDurationSeconds);
    }
    return State;
}

