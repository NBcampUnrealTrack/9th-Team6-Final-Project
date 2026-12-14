// 최종 보스 캐릭터의 공격 패턴과 상태 전환을 실행합니다.
// 등장, 전투 진행, 사망 시 연출을 실제 보스 액터와 연결합니다.

#include "FinalBossCharacter.h"
#include "FinalBossAIController.h"
#include "CombatMotionLibrary.h"
#include "ResearchDroppedWeapon.h"
#include "FinalBossSoulBolt.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Particles/ParticleSystemComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimInstance.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"

AFinalBossCharacter::AFinalBossCharacter()
{
    MaxHealth=1800;AggroRadius=4500;HomeLeashRadius=4400;
    MonsterID=TEXT("MON_BOSS_SEVAROG_001");PlacedLeashRadiusCm=7200;
    AIControllerClass=AFinalBossAIController::StaticClass();
    PatternSetAsset.Reset();
    PhaseSetAsset=TSoftObjectPtr<UFinalBossPhaseSet>(FSoftObjectPath(TEXT("/Game/BossTest/Combat/DA_FinalBossPhases.DA_FinalBossPhases")));
    PhaseOverlayMaterial=TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/BossTest/Combat/M_BossPhaseOverlay.M_BossPhaseOverlay")));
    AwakeningVeil=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AwakeningVeil"));
    AwakeningVeil->SetupAttachment(GetRootComponent());
    AwakeningVeil->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    AwakeningVeil->SetCanEverAffectNavigation(false);AwakeningVeil->SetCastShadow(false);
    AwakeningVeil->SetAbsolute(false,false,true);AwakeningVeil->SetVisibility(false);
    AwakeningVeil->SetTranslucentSortPriority(5);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(Sphere.Succeeded()) AwakeningVeil->SetStaticMesh(Sphere.Object);
}

void AFinalBossCharacter::BeginPlay()
{
    Super::BeginPlay();
    // 재도전 초기화용 원본 상태. 페이즈 머티리얼(MID)을 만들기 전에 저장한다.
    SpawnTransform=GetActorTransform();
    OriginalMesh=GetMesh()->GetSkeletalMeshAsset();
    OriginalMaterials.Reset();
    for(UMaterialInterface* Material:GetMesh()->GetMaterials()) OriginalMaterials.Add(Material);
    LoadedPhases=PhaseSetAsset.LoadSynchronous();
    if(!LoadedPhases || LoadedPhases->Phases.Num()!=3)
    {
        UE_LOG(LogTemp,Error,TEXT("Final boss requires exactly three phase definitions"));
        return;
    }
    // Preserve the texture, normals, roughness and masked sections of the original materials.
    GetMesh()->SetOverlayMaterial(nullptr);
    for(int32 Index=0;Index<FMath::Min(5,GetMesh()->GetNumMaterials());++Index)
    {
        PhaseMaterials.Add(GetMesh()->CreateDynamicMaterialInstance(Index));
    }
    ApplyPhaseAppearance();
    if(LoadedPhases->AwakeningVeilMaterial)
    {
        VeilMaterial=UMaterialInstanceDynamic::Create(LoadedPhases->AwakeningVeilMaterial,this);
        AwakeningVeil->SetMaterial(0,VeilMaterial);
    }
}

void AFinalBossCharacter::CompleteRoomReveal()
{
    bRoomRevealComplete=true;
    // 실제 이동은 다음 Tick에서 시작한다. 입구 연출이 이 호출 직후 AI를 재시작하기 때문이다.
    bDescentPending=bWalkDownOnReveal && !IsDead();
    RefreshGASProtection();
}

void AFinalBossCharacter::PrewarmEffects()
{
    if(bEffectsPrewarmed || !LoadedPhases || !GetWorld()) return;
    bEffectsPrewarmed=true;
    TSet<UNiagaraSystem*> NiagaraSystems;TSet<UParticleSystem*> CascadeSystems;
    for(const FFinalBossPhaseDefinition& Phase:LoadedPhases->Phases)
        for(const FFinalBossAttackPattern& Pattern:Phase.Patterns)
        {
            if(Pattern.WindupEffect) NiagaraSystems.Add(Pattern.WindupEffect);
            if(Pattern.ImpactEffect) CascadeSystems.Add(Pattern.ImpactEffect);
        }
    if(LoadedPhases->AwakeningAbsorptionEffect) NiagaraSystems.Add(LoadedPhases->AwakeningAbsorptionEffect);
    if(LoadedPhases->AwakeningEffect) CascadeSystems.Add(LoadedPhases->AwakeningEffect);
    if(LoadedPhases->ResurrectionSmokeEffect) CascadeSystems.Add(LoadedPhases->ResurrectionSmokeEffect);
    // 보스 발밑에 아주 작게 띄웠다가 바로 지운다. 연출 중(조명 꺼짐)이라 눈에 띄지 않는다.
    const FVector Location=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-5.f);
    TArray<TWeakObjectPtr<USceneComponent>> Warmups;
    for(UNiagaraSystem* System:NiagaraSystems)
        if(UNiagaraComponent* Effect=UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,System,Location,FRotator::ZeroRotator,FVector(0.02f),true,true,ENCPoolMethod::None,true))
        { Effect->SetCastShadow(false);Warmups.Add(Effect); }
    for(UParticleSystem* System:CascadeSystems)
        if(UParticleSystemComponent* Effect=UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),System,Location,FRotator::ZeroRotator,FVector(0.02f),true))
        { Effect->SetCastShadow(false);Warmups.Add(Effect); }
    FTimerHandle Cleanup;
    GetWorldTimerManager().SetTimer(Cleanup,FTimerDelegate::CreateWeakLambda(this,[Warmups]()
    { for(const TWeakObjectPtr<USceneComponent>& Effect:Warmups) if(Effect.IsValid()) Effect->DestroyComponent(); }),0.6f,false);
    UE_LOG(LogTemp,Display,TEXT("Final boss prewarmed %d Niagara / %d Cascade effects"),NiagaraSystems.Num(),CascadeSystems.Num());
}

void AFinalBossCharacter::ResetForRetry()
{
    if(IsDead() || !LoadedPhases) return;
    CancelAttackPattern();
    if(bVeilStarted) EndAwakeningVeil();
    RestoreAwakeningCamera();
    bTransitioning=false;bRestartBrainAfterTransition=false;TransitionHealth=-1.f;
    bDescentPending=false;bDescending=false;bRoomRevealComplete=false;NextChargeTime=0;
    PhaseIndex=0;WaveIndex=0;ResolvedHits=0;Cooldowns.Reset();PreviousPattern=NAME_None;bAwakenedAppearanceApplied=false;
    // 각성·부활 페이즈에서 바뀐 메시와 머티리얼(무기 숨김 포함)을 원래대로 되돌린다.
    if(OriginalMesh && GetMesh()->GetSkeletalMeshAsset()!=OriginalMesh) GetMesh()->SetSkeletalMesh(OriginalMesh,true);
    GetMesh()->SetOverlayMaterial(nullptr);
    GetMesh()->EmptyOverrideMaterials();
    for(int32 Index=0;Index<OriginalMaterials.Num();++Index) GetMesh()->SetMaterial(Index,OriginalMaterials[Index]);
    PhaseMaterials.Reset();
    for(int32 Index=0;Index<FMath::Min(5,GetMesh()->GetNumMaterials());++Index)
        PhaseMaterials.Add(GetMesh()->CreateDynamicMaterialInstance(Index));
    GetMesh()->SetVisibility(true,true);
    ApplyPhaseAppearance();
    SetPhaseMaxHealth(0);
    RestoreHealthForPhase(MaxHealth);
    TeleportTo(SpawnTransform.GetLocation(),SpawnTransform.Rotator(),false,true);
    GetCharacterMovement()->StopMovementImmediately();
    SetHomeLocation(SpawnTransform.GetLocation());
    if(AAIController* AI=Cast<AAIController>(GetController()))
    {
        AI->StopMovement();
        if(UBlackboardComponent* BB=AI->GetBlackboardComponent())
        {
            BB->SetValueAsVector(TEXT("HomeLocation"),SpawnTransform.GetLocation());
            BB->ClearValue(TEXT("TargetActor"));
            BB->SetValueAsBool(TEXT("ReturningHome"),false);
        }
    }
    UCombatMotionLibrary::StopAction(GetMesh(),0.f);
    UpdateLocomotion();
    RefreshGASProtection();
    UE_LOG(LogTemp,Display,TEXT("Final boss reset for retry: HP %.0f, phase 1"),GetCurrentHealth());
}

void AFinalBossCharacter::BeginDescent()
{
    bDescentPending=false;
    AAIController* AI=Cast<AAIController>(GetController());
    if(AI)
    {
        AI->StopMovement();
        if(AI->GetBrainComponent()) AI->GetBrainComponent()->StopLogic(TEXT("Boss descending throne stairs"));
    }
    // 앞쪽 바닥 높이를 50cm 간격으로 재서, 가장 낮은 바닥(계단 아래)에 처음 닿는 지점을 찾는다.
    const FVector Start=GetActorLocation();
    const FVector Facing=GetActorForwardVector().GetSafeNormal2D();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(FinalBossDescent),false,this);
    TArray<TPair<float,float>> Samples;
    float LowestGround=TNumericLimits<float>::Max();
    for(float Distance=50.f;Distance<=DescentMaxDistanceCm;Distance+=50.f)
    {
        const FVector Point=Start+Facing*Distance;
        FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,Point+FVector(0,0,300),Point-FVector(0,0,3000),ECC_Visibility,Params)) continue;
        if(Cast<APawn>(Hit.GetActor())) continue;
        Samples.Emplace(Distance,Hit.ImpactPoint.Z);
        LowestGround=FMath::Min(LowestGround,static_cast<float>(Hit.ImpactPoint.Z));
    }
    const float StandingGround=Start.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    float FloorDistance=-1.f;
    if(LowestGround<StandingGround-20.f)
        for(const TPair<float,float>& Sample:Samples)
            if(Sample.Value<=LowestGround+15.f) { FloorDistance=Sample.Key;break; }
    if(FloorDistance<0.f)
    {
        UE_LOG(LogTemp,Display,TEXT("Final boss descent skipped: no lower floor ahead"));
        FinishDescent();return;
    }
    DescentTarget=Start+Facing*FMath::Min(FloorDistance+DescentFloorMarginCm,DescentMaxDistanceCm);
    DescentEndTime=GetWorld()->GetTimeSeconds()+FMath::Max(4.0,FVector::Dist2D(Start,DescentTarget)/FMath::Max(50.f,GetCharacterMovement()->MaxWalkSpeed)*2.0+2.0);
    bDescending=true;
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    GetCharacterMovement()->bOrientRotationToMovement=true;
    RefreshGASProtection();
    UE_LOG(LogTemp,Display,TEXT("Final boss descending throne stairs to %s"),*DescentTarget.ToString());
}

void AFinalBossCharacter::TickDescent(float DeltaSeconds)
{
    const FVector ToTarget=(DescentTarget-GetActorLocation())*FVector(1,1,0);
    if(ToTarget.SizeSquared()<=FMath::Square(60.f) || GetWorld()->GetTimeSeconds()>=DescentEndTime)
    {
        FinishDescent();return;
    }
    AddMovementInput(ToTarget.GetSafeNormal(),1.f);
    UpdateLocomotion();
}

void AFinalBossCharacter::FinishDescent()
{
    bDescentPending=false;bDescending=false;
    GetCharacterMovement()->StopMovementImmediately();
    SetHomeLocation(GetActorLocation());
    if(AAIController* AI=Cast<AAIController>(GetController()))
    {
        // 귀환 기준점을 계단 아래로 옮겨, 대상이 없을 때 왕좌로 다시 올라가지 않게 한다.
        if(UBlackboardComponent* BB=AI->GetBlackboardComponent()) BB->SetValueAsVector(TEXT("HomeLocation"),GetActorLocation());
        if(AI->GetBrainComponent()) AI->GetBrainComponent()->RestartLogic();
    }
    RefreshGASProtection();
    UpdateLocomotion();
}

const FFinalBossPhaseDefinition* AFinalBossCharacter::Phase() const
{
    return LoadedPhases && LoadedPhases->Phases.IsValidIndex(PhaseIndex) ? &LoadedPhases->Phases[PhaseIndex] : nullptr;
}

FLinearColor AFinalBossCharacter::GetPhaseColor() const
{
    return Phase() ? Phase()->Color : FLinearColor::White;
}

void AFinalBossCharacter::ApplyPhaseAppearance()
{
    if(!Phase()) return;
    if(PhaseIndex==1)
    {
        for(int32 Index=0;Index<PhaseMaterials.Num();++Index)
        {
            UMaterialInstanceDynamic* Material=PhaseMaterials[Index];
            if(!Material) continue;
            if(Index==0 || Index==2 || Index==3)
                Material->SetVectorParameterValue(TEXT("Cloth_Tint"),FLinearColor(0.12f,0.20f,0.34f));
            if(Index<4)
                Material->SetVectorParameterValue(TEXT("Steel_Tint"),FLinearColor(0.45f,0.50f,0.60f));
            if(Index==4)
            {
                Material->SetVectorParameterValue(TEXT("Steel_Tint_Weapon"),FLinearColor(0.45f,0.50f,0.60f));
                Material->SetVectorParameterValue(TEXT("Light_Weapon"),Phase()->Color*0.7f);
            }
        }
    }
    GetCharacterMovement()->MaxWalkSpeed=Phase()->MoveSpeed;
}

float AFinalBossCharacter::TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer)
{
    if(!CanBeDamaged() || bTransitioning || IsDead() || !Phase()) return 0;
    return Super::TakeDamage(Amount,Event,EventInstigator,Causer);
}

void AFinalBossCharacter::OnCombatHealthChanged(float Previous,float Health)
{
    // 전환 중 들어온 피해는 무시하고, 전환을 시작할 때 정한 HP로 되돌린다(직전 값으로 되돌리면 채운 HP가 덮어씌워진다).
    if(bTransitioning || !CanBeDamaged())
    { RestoreHealthForPhase(bTransitioning && TransitionHealth>0.f ? TransitionHealth : Previous);return; }
    if(PhaseIndex==0 && LoadedPhases && LoadedPhases->Phases.IsValidIndex(1))
    {
        const float Threshold=PhaseTwoEnterHealth>0.f ? FMath::Min(PhaseTwoEnterHealth,MaxHealth)
            : PhaseTwoEnterFraction>0.f ? MaxHealth*PhaseTwoEnterFraction : MaxHealth*LoadedPhases->Phases[1].EnterHealthFraction;
        if(Health<=Threshold) { BeginAwakeningFromPhaseOne();return; }
    }
    if(Health<=0)
    {
        if(!HandleHealthDepleted()) { CompleteCombatDefeat();RestoreAwakeningCamera(); }
    }
}

void AFinalBossCharacter::BeginAwakeningFromPhaseOne()
{
    if(bTransitioning || PhaseIndex!=0) return;
    // 1페이즈 HP가 기준 이하(한 방에 0이 된 경우 포함)면 죽지 않고 각성한다. 2페이즈는 새 HP로 시작한다.
    SetPhaseMaxHealth(1);
    TransitionHealth=PhaseTwoStartHealth>0.f ? FMath::Min(PhaseTwoStartHealth,MaxHealth) : MaxHealth;
    RestoreHealthForPhase(TransitionHealth);
    BeginPhaseTransition(1);
    UE_LOG(LogTemp,Display,TEXT("Final boss awakening: phase 2 starts with HP %.0f"),TransitionHealth);
}

void AFinalBossCharacter::SetPhaseMaxHealth(int32 Index)
{
    const float Values[3]={Phase1MaxHealth,Phase2MaxHealth,Phase3MaxHealth};
    const float NewMax=Values[FMath::Clamp(Index,0,2)];
    if(NewMax<=0.f) return;
    MaxHealth=NewMax;
    if(!AbilitySystem) return;
    TGuardValue<bool> Guard(bSyncingCombatHealth,true);
    FICCharacterState State=AbilitySystem->Capture();
    if(FMath::IsNearlyEqual(State.MaxHP,NewMax)) return;
    // 몬스터의 GAS 최대 HP는 전투 기본값(MonsterBase)에서 다시 계산되므로 그 값도 함께 바꾼다.
    AbilitySystem->SetCombatBase(NewMax,AbilitySystem->Stat(EICStat::MaxMP),AbilitySystem->Stat(EICStat::PhysicalAttack),
        AbilitySystem->Stat(EICStat::MagicAttack),AbilitySystem->Stat(EICStat::Defense),AbilitySystem->Stat(EICStat::MoveSpeed),
        AbilitySystem->Stat(EICStat::AttackSpeed),AbilitySystem->Stat(EICStat::CriticalChance),AbilitySystem->Stat(EICStat::CriticalMultiplier));
    State.MaxHP=NewMax;State.HP=FMath::Min(State.HP,NewMax);
    if(!AbilitySystem->Restore(State))
    {
        UE_LOG(LogTemp,Warning,TEXT("Final boss phase %d max HP %.0f could not be applied to GAS"),Index+1,NewMax);
    }
    else
    {
        UE_LOG(LogTemp,Display,TEXT("Final boss phase %d max HP %.0f"),Index+1,NewMax);
    }
}

void AFinalBossCharacter::CompleteCombatDefeat()
{
    if(IsDead()) return;
    Super::CompleteCombatDefeat();
    // 공용 몬스터 사망 처리와 기본 보스 처리가 짧은 수명을 걸어 시체가 바로 사라지므로, 연출은 여기서 직접 끝낸다.
    SetLifeSpan(0.f);
    float FallSeconds=0.f;
    bDeathRagdoll=false;
    USkeletalMeshComponent* Body=GetMesh();
    if(bRagdollOnDeath && Body && Body->GetPhysicsAsset())
    {
        // 마지막 자세로 굳지 않게 물리로 축 늘어뜨린다. 캡슐은 끄고 메시만 바닥과 부딪히게 한다.
        if(UAnimInstance* Anim=Body->GetAnimInstance()) Anim->Montage_Stop(0.f);
        SetActorEnableCollision(true);
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetCollisionProfileName(TEXT("Ragdoll"));
        Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Body->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
        Body->SetAllBodiesSimulatePhysics(true);
        Body->SetSimulatePhysics(true);
        Body->WakeAllRigidBodies();
        Body->bBlendPhysics=true;
        bDeathRagdoll=true;
        FallSeconds=RagdollSeconds;
    }
    else
    {
        UAnimSequenceBase* Fall=LoadedPhases && LoadedPhases->DefeatAnimation ? LoadedPhases->DefeatAnimation.Get() : DeathAnimation.Get();
        if(Fall)
        {
            const float Rate=FMath::Max(0.1f,DeathAnimationPlayRate);
            PlaySequence(Fall,false,Rate,true);
            FallSeconds=Fall->GetPlayLength()/Rate+CorpseHoldSeconds;
        }
    }
    bDeathSequence=true;bDeathSmokeSpawned=false;
    DeathSinkStart=GetWorld()->GetTimeSeconds()+FallSeconds;
    DeathMeshStart=GetMesh()->GetRelativeLocation();
    DeathSinkDepth=FMath::Max(150.f,GetMesh()->Bounds.BoxExtent.Z*2.2f);
    if(DeathSlowMotionScale<0.999f && DeathSlowMotionSeconds>0.f)
    {
        // 타이머는 느려진 게임 시간으로 흐르므로 실제 시간 길이에 배율을 곱한다.
        UGameplayStatics::SetGlobalTimeDilation(this,DeathSlowMotionScale);
        FTimerHandle Restore;
        GetWorldTimerManager().SetTimer(Restore,FTimerDelegate::CreateWeakLambda(this,[this]()
        { UGameplayStatics::SetGlobalTimeDilation(this,1.f); }),DeathSlowMotionSeconds*DeathSlowMotionScale,false);
    }
    UE_LOG(LogTemp,Display,TEXT("Final boss defeated: %s, vanish after %.1fs"),bDeathRagdoll ? TEXT("ragdoll") : TEXT("fall animation"),FallSeconds);
}

void AFinalBossCharacter::TickDeathSequence()
{
    const double Now=GetWorld()->GetTimeSeconds();
    if(Now<DeathSinkStart) return;
    if(!bDeathSmokeSpawned)
    {
        bDeathSmokeSpawned=true;
        if(LoadedPhases && LoadedPhases->ResurrectionSmokeEffect)
        {
            // 래그돌이면 캡슐은 제자리라 실제 몸이 쓰러진 위치(메시 경계 중심)에서 연기를 피운다.
            FVector Feet=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            if(bDeathRagdoll) { Feet=GetMesh()->Bounds.Origin;Feet.Z-=GetMesh()->Bounds.BoxExtent.Z; }
            const float Scale=FMath::Clamp(GetMesh()->Bounds.BoxExtent.Z/200.f,1.f,6.f);
            if(UParticleSystemComponent* Smoke=UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),LoadedPhases->ResurrectionSmokeEffect,Feet,FRotator::ZeroRotator,FVector(Scale)))
                Smoke->SetCastShadow(false);
        }
    }
    if(bDeathRagdoll)
    {
        // 연기에 가려진 뒤 몸을 숨기고, 연기가 끝날 즈음 제거한다.
        if(Now>=DeathSinkStart+RagdollVanishDelay)
        {
            bDeathSequence=false;
            GetMesh()->SetSimulatePhysics(false);
            GetMesh()->SetVisibility(false,true);
            UGameplayStatics::SetGlobalTimeDilation(this,1.f);
            SetLifeSpan(2.5f);
        }
        return;
    }
    const float Alpha=FMath::Clamp(static_cast<float>((Now-DeathSinkStart)/FMath::Max(0.2f,CorpseSinkSeconds)),0.f,1.f);
    GetMesh()->SetRelativeLocation(DeathMeshStart-FVector(0,0,DeathSinkDepth*FMath::InterpEaseIn(0.f,1.f,Alpha,2.f)));
    if(Alpha>=1.f)
    {
        bDeathSequence=false;
        UGameplayStatics::SetGlobalTimeDilation(this,1.f);
        Destroy();
    }
}

bool AFinalBossCharacter::HandleHealthDepleted()
{
    // GAS가 HP 0을 먼저 처리하는 경우에도 1페이즈에서는 사망 대신 각성으로 보낸다.
    if(PhaseIndex==0 && LoadedPhases && LoadedPhases->Phases.IsValidIndex(1)) { BeginAwakeningFromPhaseOne();return true; }
    if(bTransitioning || PhaseIndex!=1 || !LoadedPhases || !LoadedPhases->ResurrectedMesh) return false;
    SetPhaseMaxHealth(2);
    TransitionHealth=MaxHealth*LoadedPhases->RevivedHealthFraction;
    BeginPhaseTransition(2);return true;
}

EFinalBossTransitionStage AFinalBossCharacter::GetTransitionStage() const
{
    if(!bTransitioning) return EFinalBossTransitionStage::None;
    if(PhaseIndex==1) return EFinalBossTransitionStage::Awakening;
    const double Elapsed=GetWorld()->GetTimeSeconds()-TransitionStartTime;
    if(Elapsed<LoadedPhases->DefeatSeconds) return EFinalBossTransitionStage::Defeat;
    if(Elapsed<LoadedPhases->DefeatSeconds+LoadedPhases->SmokeSeconds) return EFinalBossTransitionStage::Smoke;
    return EFinalBossTransitionStage::Reviving;
}

void AFinalBossCharacter::BeginPhaseTransition(int32 NewPhase)
{
    CancelAttackPattern();
    PhaseIndex=NewPhase;bTransitioning=true;RefreshGASProtection();bAwakenedAppearanceApplied=false;bVeilStarted=false;
    TransitionStartTime=GetWorld()->GetTimeSeconds();
    TransitionEndTime=TransitionStartTime+FMath::Max(0.5f,Phase()->TransitionSeconds);
    if(NewPhase==2)
    {
        const float SwapAt=LoadedPhases->DefeatSeconds+LoadedPhases->SmokeSeconds*LoadedPhases->AppearanceSwapFraction;
        const float SpawnLength=Phase()->TransitionAnimation ? Phase()->TransitionAnimation->GetPlayLength() : 0;
        TransitionEndTime=TransitionStartTime+FMath::Max(LoadedPhases->DefeatSeconds+LoadedPhases->SmokeSeconds+LoadedPhases->ReviveSeconds,SwapAt+SpawnLength+0.25f);
        DropDefeatedWeapon();
    }
    ApplyPhaseAppearance();
    if(AAIController* AI=Cast<AAIController>(GetController()))
    {
        AI->StopMovement();
        UBrainComponent* Brain=AI->GetBrainComponent();
        bRestartBrainAfterTransition=Brain && Brain->IsRunning();
        if(Brain) Brain->StopLogic(TEXT("Final boss phase transition"));
    }
    GetCharacterMovement()->DisableMovement();
    if(NewPhase==2 && LoadedPhases->DefeatAnimation)
        PlaySequence(LoadedPhases->DefeatAnimation,false,LoadedPhases->DefeatAnimation->GetPlayLength()/LoadedPhases->DefeatSeconds,true);
    else if(Phase()->TransitionAnimation)
        PlaySequence(Phase()->TransitionAnimation,false,1,true);
    if(NewPhase==1) BeginAwakeningVeil();
    if(bEnableAwakeningCamera)
    {
        APlayerController* PC=UGameplayStatics::GetPlayerController(this,0);
        if(PC && PC->IsLocalController() && PC->GetPawn() && FVector::Dist2D(PC->GetPawn()->GetActorLocation(),GetActorLocation())<=AggroRadius)
        {
            AwakeningCamera=GetWorld()->SpawnActor<ACameraActor>();
            if(AwakeningCamera)
            {
                CinematicController=PC;PreviousViewTarget=PC->GetViewTarget();
                PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);bLockedPlayerInput=true;
                AwakeningCamera->GetCameraComponent()->SetFieldOfView(65);
                TickPhaseTransition();
                PC->SetViewTargetWithBlend(AwakeningCamera,0.35f,VTBlend_Cubic,0,true);
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("FinalBoss entered phase %d at HP %.0f"),GetCurrentPhase(),GetCurrentHealth());
}

void AFinalBossCharacter::TickPhaseTransition()
{
    const double Now=GetWorld()->GetTimeSeconds();
    const float Progress=FMath::Clamp(static_cast<float>((Now-TransitionStartTime)/(TransitionEndTime-TransitionStartTime)),0.0f,1.0f);
    if(PhaseIndex==1) TickAwakeningVeil(Progress);
    else
    {
        const float SmokeElapsed=static_cast<float>(Now-TransitionStartTime)-LoadedPhases->DefeatSeconds;
        if(SmokeElapsed>=0 && SmokeElapsed<LoadedPhases->SmokeSeconds)
        {
            if(!bVeilStarted) BeginAwakeningVeil();
            TickAwakeningVeil(SmokeElapsed/LoadedPhases->SmokeSeconds);
        }
        else if(SmokeElapsed>=LoadedPhases->SmokeSeconds && bVeilStarted) EndAwakeningVeil();
    }
    if(AwakeningCamera)
    {
        const float Alpha=FMath::InterpEaseInOut(0.0f,1.0f,Progress,2.0f);
        const FVector Focus=GetActorLocation()+FVector(0,0,170);
        const FVector Direction=GetActorForwardVector().RotateAngleAxis(FMath::Lerp(-25.0f,25.0f,Alpha),FVector::UpVector);
        const FVector Position=Focus+Direction*1450+FVector(0,0,180);
        AwakeningCamera->SetActorLocationAndRotation(Position,(Focus-Position).Rotation());
    }
    if(Now<TransitionEndTime) return;
    EndAwakeningVeil();
    RestoreAwakeningCamera();
    UCombatMotionLibrary::StopAction(GetMesh(),0.2f);
    bTransitioning=false;TransitionHealth=-1.f;RefreshGASProtection();GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    UpdateLocomotion();
    if(bRestartBrainAfterTransition)
        if(AAIController* AI=Cast<AAIController>(GetController()))
            if(AI->GetBrainComponent()) AI->GetBrainComponent()->RestartLogic();
    bRestartBrainAfterTransition=false;
}

void AFinalBossCharacter::BeginAwakeningVeil()
{
    USkeletalMesh* TargetMesh=PhaseIndex==2 ? LoadedPhases->ResurrectedMesh.Get() : LoadedPhases->AwakenedMesh.Get();
    UMaterialInterface* Material=PhaseIndex==2 ? LoadedPhases->ResurrectionSmokeMaterial.Get() : LoadedPhases->AwakeningVeilMaterial.Get();
    if(!TargetMesh || !Material) return;
    VeilMaterial=UMaterialInstanceDynamic::Create(Material,this);AwakeningVeil->SetMaterial(0,VeilMaterial);bVeilStarted=true;
    SavedMeshTickOption=static_cast<uint8>(GetMesh()->VisibilityBasedAnimTickOption);bSavedMeshTickOption=true;
    GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    const FVector Extent=GetMesh()->Bounds.BoxExtent;
    VeilWorldScale=FVector(FMath::Max(480.0f,Extent.X+160),FMath::Max(480.0f,Extent.Y+160),FMath::Max(560.0f,Extent.Z+160))/50.0f;
    VeilCenter=GetActorLocation()+FVector(0,0,130);
    AwakeningVeil->SetWorldLocation(VeilCenter);AwakeningVeil->SetWorldScale3D(VeilWorldScale*0.8f);
    VeilMaterial->SetVectorParameterValue(TEXT("VeilColor"),PhaseIndex==2 ? FLinearColor(0.32f,0.35f,0.36f) : FLinearColor(1,0.035f,0.015f));
    VeilMaterial->SetScalarParameterValue(TEXT("Coverage"),0);
    AwakeningVeil->SetVisibility(true);
    if(PhaseIndex==1 && LoadedPhases->AwakeningEffect)
        AwakeningParticles=UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),LoadedPhases->AwakeningEffect,VeilCenter,FRotator::ZeroRotator,FVector(2.7f),false);
    if(PhaseIndex==1 && LoadedPhases->AwakeningAbsorptionEffect)
        AwakeningAbsorption=SpawnAbsorption(LoadedPhases->AwakeningAbsorptionEffect,VeilCenter,500);
    if(PhaseIndex==2 && LoadedPhases->ResurrectionSmokeEffect)
    {
        AwakeningParticles=UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),LoadedPhases->ResurrectionSmokeEffect,VeilCenter-FVector(0,0,180),FRotator::ZeroRotator,FVector(4.0f),false);
        if(AwakeningParticles && LoadedPhases->ResurrectionSmokeSpriteMaterial)
            for(int32 Index=0;Index<AwakeningParticles->GetNumMaterials();++Index)
                AwakeningParticles->SetMaterial(Index,LoadedPhases->ResurrectionSmokeSpriteMaterial);
    }
}

void AFinalBossCharacter::TickAwakeningVeil(float Progress)
{
    if(!bVeilStarted || !VeilMaterial) return;
    const float CoverBy=PhaseIndex==2 ? 0.16f : 0.32f;
    const float RecedeAt=PhaseIndex==2 ? 0.72f : 0.65f;
    VeilCoverage=Progress<CoverBy ? FMath::SmoothStep(0.0f,CoverBy,Progress) :
        Progress<RecedeAt ? 1.0f : 1.0f-FMath::SmoothStep(RecedeAt,0.98f,Progress);
    VeilMaterial->SetScalarParameterValue(TEXT("Coverage"),VeilCoverage);
    AwakeningVeil->SetWorldScale3D(VeilWorldScale*(0.8f+0.25f*VeilCoverage));
    // Hide only after the veil is opaque; reveal the new mesh while the veil recedes.
    const float HideFrom=PhaseIndex==2 ? 0.18f : 0.36f;
    const float RevealAt=PhaseIndex==2 ? 0.78f : 0.68f;
    GetMesh()->SetVisibility(!(Progress>=HideFrom && Progress<RevealAt),true);
    if(!bAwakenedAppearanceApplied && Progress>=FMath::Clamp(LoadedPhases->AppearanceSwapFraction,0.4f,0.6f))
        ApplyAwakenedAppearance(Progress);
}

void AFinalBossCharacter::ApplyAwakenedAppearance(float Progress)
{
    USkeletalMesh* NewMesh=PhaseIndex==2 ? LoadedPhases->ResurrectedMesh.Get() : LoadedPhases->AwakenedMesh.Get();
    if(!NewMesh || !GetMesh()->GetSkeletalMeshAsset() || NewMesh->GetSkeleton()!=GetMesh()->GetSkeletalMeshAsset()->GetSkeleton())
    {
        UE_LOG(LogTemp,Error,TEXT("Awakening mesh must use the boss animation skeleton"));return;
    }
    GetMesh()->SetOverlayMaterial(nullptr);
    GetMesh()->EmptyOverrideMaterials();
    // The swap is fully covered: discard the corpse pose and its held montage.
    if(GetMesh()->GetAnimInstance()) GetMesh()->GetAnimInstance()->Montage_Stop(0);
    GetMesh()->SetSkeletalMesh(NewMesh,true);
    PhaseMaterials.Reset();
    bAwakenedAppearanceApplied=true;
    if(PhaseIndex==2) RestoreHealthForPhase(MaxHealth*LoadedPhases->RevivedHealthFraction);
    if(Phase()->TransitionAnimation)
    {
        const float Length=Phase()->TransitionAnimation->GetPlayLength();
        PlaySequence(Phase()->TransitionAnimation,false,1.0f,PhaseIndex==1);
        if(PhaseIndex==1)
            UCombatMotionLibrary::SetActionPosition(GetMesh(),FMath::Min(Length-0.001f,static_cast<float>(GetWorld()->GetTimeSeconds()-TransitionStartTime)));
    }
    UE_LOG(LogTemp,Display,TEXT("FinalBoss swapped awakening mesh to %s under VFX cover"),*NewMesh->GetName());
}

void AFinalBossCharacter::DropDefeatedWeapon()
{
    if(!LoadedPhases->DroppedWeaponMesh || !LoadedPhases->WeaponHiddenMaterial || LoadedPhases->WeaponMaterialIndex<0) return;
    const FTransform Transform=GetMesh()->GetSocketTransform(LoadedPhases->DroppedWeaponBone,RTS_World);
    FActorSpawnParameters Params;Params.Owner=this;Params.Instigator=this;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if(AResearchDroppedWeapon* Weapon=GetWorld()->SpawnActor<AResearchDroppedWeapon>(Transform.GetLocation(),Transform.Rotator(),Params))
    {
        Weapon->SetActorScale3D(Transform.GetScale3D());
        Weapon->InitializeWeapon(LoadedPhases->DroppedWeaponMesh,LoadedPhases->DroppedWeaponSeconds,GetActorForwardVector());
        GetMesh()->SetMaterial(LoadedPhases->WeaponMaterialIndex,LoadedPhases->WeaponHiddenMaterial);
        UE_LOG(LogTemp,Display,TEXT("FinalBoss dropped weapon from %s with floor collision"),*LoadedPhases->DroppedWeaponBone.ToString());
    }
}

void AFinalBossCharacter::EndAwakeningVeil()
{
    bVeilStarted=false;
    AwakeningVeil->SetVisibility(false);VeilCoverage=0;
    GetMesh()->SetVisibility(true,true);
    if(bSavedMeshTickOption)
    {
        GetMesh()->VisibilityBasedAnimTickOption=static_cast<EVisibilityBasedAnimTickOption>(SavedMeshTickOption);
        bSavedMeshTickOption=false;
    }
    if(VeilMaterial) VeilMaterial->SetScalarParameterValue(TEXT("Coverage"),0);
    if(IsValid(AwakeningParticles))
    {
        AwakeningParticles->bAutoDestroy=true;
        AwakeningParticles->DeactivateSystem();
    }
    AwakeningParticles=nullptr;
    if(IsValid(AwakeningAbsorption))
    {
        AwakeningAbsorption->SetAutoDestroy(true);AwakeningAbsorption->Deactivate();
        FadingEffects.Add(AwakeningAbsorption);
    }
    AwakeningAbsorption=nullptr;
}

UNiagaraComponent* AFinalBossCharacter::SpawnAbsorption(UNiagaraSystem* System,const FVector& Location,float Radius)
{
    if(!System) return nullptr;
    FadingEffects.RemoveAll([](const TWeakObjectPtr<UNiagaraComponent>& Effect){ return !Effect.IsValid(); });
    UNiagaraComponent* Effect=UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,System,Location,FRotator::ZeroRotator,FVector::OneVector,true,false,ENCPoolMethod::None,false);
    if(!Effect) return nullptr;
    Effect->SetVariableFloat(TEXT("User.Ribbon Radius"),Radius);
    Effect->SetVariableFloat(TEXT("User.Particulate Radius"),Radius);
    Effect->SetVariableFloat(TEXT("User.Haze Radius"),Radius*0.7f);
    Effect->SetVariableFloat(TEXT("User.Haze Size"),Radius*0.45f);
    Effect->SetVariableFloat(TEXT("User.Core ColorBoost"),0.7f);
    Effect->SetVariableFloat(TEXT("User.Ribbon ColorBoost"),0.6f);
    Effect->SetVariableFloat(TEXT("User.Particulate ColorBoost"),0.5f);
    // These are presentation components only; all damage remains in the attack timeline.
    Effect->SetCanEverAffectNavigation(false);Effect->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Effect->SetCastShadow(false);
    Effect->Activate(true);
    return Effect;
}

void AFinalBossCharacter::StartWindupEffects()
{
    if(!ActiveAttack.WindupEffect) return;
    const TArray<FMonsterCombatDisplayState> Lanes=MakeLaneTelegraphs();
    if(!Lanes.IsEmpty())
    {
        for(const FMonsterCombatDisplayState& Lane:Lanes)
            if(UNiagaraComponent* Effect=SpawnAbsorption(ActiveAttack.WindupEffect,GroundEffectLocation(Lane.Center+Lane.Facing*Lane.MaxRange*0.6f),ActiveAttack.WindupEffectRadius)) WindupEffects.Add(Effect);
    }
    else if(ActiveAttack.Execution==EFinalBossExecution::SoulMines || ActiveAttack.Execution==EFinalBossExecution::MeteorRain)
    {
        for(const FVector& Center:AreaCenters)
            if(UNiagaraComponent* Effect=SpawnAbsorption(ActiveAttack.WindupEffect,GroundEffectLocation(Center),ActiveAttack.WindupEffectRadius)) WindupEffects.Add(Effect);
    }
    else
    {
        const FVector Position=Origin+Forward*(GetCapsuleComponent()->GetScaledCapsuleRadius()+100);
        if(UNiagaraComponent* Effect=SpawnAbsorption(ActiveAttack.WindupEffect,Position,ActiveAttack.WindupEffectRadius)) WindupEffects.Add(Effect);
    }
}

FVector AFinalBossCharacter::GroundEffectLocation(const FVector& Position) const
{
    // 바닥(정적 지형)만 찾는다. 위 300cm에서 쏘면 근처 벽·기둥 윗면에 장판이 올라가므로 기준점 바로 위에서 쏜다.
    // 벽 안쪽에서 시작한 선은 그 벽을 무시하고 아래 바닥에 닿는다.
    FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(BossAttackFXFloor),false,this);
    if(GetWorld()->LineTraceSingleByObjectType(Hit,Position+FVector(0,0,40),Position-FVector(0,0,1500),FCollisionObjectQueryParams(ECC_WorldStatic),Params))
        return Hit.ImpactPoint+FVector(0,0,8);
    return Position;
}

void AFinalBossCharacter::SpawnImpactEffect(const FVector& Position,const FVector& Direction)
{
    if(!ActiveAttack.ImpactEffect) return;
    // 다단 패턴(운석·지진·부채꼴)에서 이펙트가 쌓이지 않도록 동시 개수를 제한한다. 판정과는 무관하다.
    LiveImpactEffects.RemoveAll([](const TWeakObjectPtr<UParticleSystemComponent>& Live){ return !Live.IsValid(); });
    if(LiveImpactEffects.Num()>=MaxConcurrentImpactEffects) return;
    // A short phase-coloured flare keeps small legacy bursts readable against the dark floor.
    if(UNiagaraComponent* Flare=SpawnAbsorption(ActiveAttack.WindupEffect,GroundEffectLocation(Position)+FVector(0,0,35),110.0f))
    {
        Flare->SetVariableFloat(TEXT("User.Core ColorBoost"),1.4f);
        Flare->SetVariableFloat(TEXT("User.Ribbon ColorBoost"),1.0f);
        FadingEffects.Add(Flare);
        FTimerHandle FadeTimer;TWeakObjectPtr<UNiagaraComponent> WeakFlare=Flare;
        GetWorldTimerManager().SetTimer(FadeTimer,FTimerDelegate::CreateLambda([WeakFlare]()
        { if(WeakFlare.IsValid()) WeakFlare->Deactivate(); }),0.4f,false);
        FTimerHandle CleanupTimer;
        GetWorldTimerManager().SetTimer(CleanupTimer,FTimerDelegate::CreateLambda([WeakFlare]()
        { if(WeakFlare.IsValid()) WeakFlare->DestroyComponent(); }),1.2f,false);
    }
    UParticleSystemComponent* Effect=UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),ActiveAttack.ImpactEffect,GroundEffectLocation(Position),Direction.Rotation(),FVector(ActiveAttack.ImpactEffectScale),true);
    if(!Effect) return;
    ++SpawnedAttackEffects;Effect->SetCanEverAffectNavigation(false);Effect->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Effect->SetCastShadow(false);LiveImpactEffects.Add(Effect);
    // Source packs can contain looping emitters. Bound every attack burst independently of the pack.
    FTimerHandle Timer;TWeakObjectPtr<UParticleSystemComponent> WeakEffect=Effect;
    GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(this,[WeakEffect]()
    { if(WeakEffect.IsValid()) WeakEffect->DestroyComponent(); }),1.2f,false);
}

void AFinalBossCharacter::SpawnAttackImpactEffects()
{
    const TArray<FMonsterCombatDisplayState> Lanes=MakeLaneTelegraphs();
    if(!Lanes.IsEmpty())
    {
        for(const FMonsterCombatDisplayState& Lane:Lanes)
            for(float Fraction:{0.2f,0.55f,0.9f}) SpawnImpactEffect(Lane.Center+Lane.Facing*Lane.MaxRange*Fraction,Lane.Facing);
    }
    else if(ActiveAttack.Execution==EFinalBossExecution::SoulMines || ActiveAttack.Execution==EFinalBossExecution::MeteorRain)
    {
        for(const FVector& Center:AreaCenters) SpawnImpactEffect(Center,Forward);
    }
    else SpawnImpactEffect(Origin+Forward*(ActiveAttack.Execution==EFinalBossExecution::Cleave ? ActiveAttack.Attack.MaxRange*0.55f : 0.0f),Forward);
}

void AFinalBossCharacter::UpdateActiveEffects()
{
    for(int32 Index=0;Index<ActiveEffects.Num();++Index)
    {
        if(!IsValid(ActiveEffects[Index])) continue;
        FVector Position;
        if(ActiveAttack.Execution==EFinalBossExecution::ExpandingRing)
            Position=Origin+Forward.RotateAngleAxis(Index*360.0f/ActiveEffects.Num(),FVector::UpVector)*CurrentRingRadius;
        else Position=Origin+Forward.RotateAngleAxis(CurrentSweepAngle,FVector::UpVector)*ActiveAttack.Attack.MaxRange*0.75f;
        ActiveEffects[Index]->SetWorldLocation(GroundEffectLocation(Position));
    }
}

void AFinalBossCharacter::StopWindupEffects(bool bImmediate)
{
    if(bImmediate)
    {
        for(UNiagaraComponent* Effect:ActiveEffects) if(IsValid(Effect)) Effect->DestroyComponent();
        ActiveEffects.Reset();
    }
    for(UNiagaraComponent* Effect:WindupEffects)
    {
        if(!IsValid(Effect)) continue;
        if(bImmediate) Effect->DestroyComponent();
        else { Effect->SetAutoDestroy(true);Effect->Deactivate();FadingEffects.Add(Effect); }
    }
    WindupEffects.Reset();
    if(bImmediate)
    {
        for(const TWeakObjectPtr<UNiagaraComponent>& Effect:FadingEffects) if(Effect.IsValid()) Effect->DestroyComponent();
        FadingEffects.Reset();
    }
}

int32 AFinalBossCharacter::GetActiveWindupEffectCount() const
{
    int32 Count=0;
    for(const UNiagaraComponent* Effect:WindupEffects) if(IsValid(Effect) && Effect->IsActive()) ++Count;
    return Count;
}

bool AFinalBossCharacter::IsAwakeningAbsorptionActive() const
{
    return IsValid(AwakeningAbsorption) && AwakeningAbsorption->IsActive();
}

void AFinalBossCharacter::RestoreAwakeningCamera()
{
    if(APlayerController* PC=CinematicController.Get())
    {
        if(bLockedPlayerInput) { PC->SetIgnoreMoveInput(false);PC->SetIgnoreLookInput(false); }
        if(PC->GetViewTarget()==AwakeningCamera && PreviousViewTarget.IsValid())
            PC->SetViewTargetWithBlend(PreviousViewTarget.Get(),0.45f,VTBlend_Cubic,0,true);
    }
    bLockedPlayerInput=false;CinematicController.Reset();PreviousViewTarget.Reset();
    // Keep the outgoing camera alive until the view blend has completed.
    if(IsValid(AwakeningCamera)) AwakeningCamera->SetLifeSpan(0.6f);
    AwakeningCamera=nullptr;
}

void AFinalBossCharacter::GatherReadyPatterns(AActor* Target,FName RequestedPattern,TArray<const FFinalBossAttackPattern*>& OutPatterns) const
{
    if(IsWaitingForRoomReveal() || IsDead() || bTransitioning || bFinalAttackActive || bCombatRepositioning || !IsValid(Target) || !Phase()) return;
    const double Now=GetWorld()->GetTimeSeconds();
    const float Distance=FVector::Dist2D(GetActorLocation(),Target->GetActorLocation());
    for(const FFinalBossAttackPattern& Pattern:Phase()->Patterns)
    {
        const FMonsterAttackPattern& A=Pattern.Attack;
        const double* Ready=Cooldowns.Find(A.PatternId);
        if(!A.Animation || A.PatternId.IsNone() || A.SelectionWeight<=0 ||
            (!RequestedPattern.IsNone() && RequestedPattern!=A.PatternId) ||
            Distance<A.MinRange || Distance>A.MaxRange || (Ready && Now<*Ready)) continue;
        if(Pattern.bRangedHarass && !HasClearPath(Target,GetActorLocation())) continue;
        OutPatterns.Add(&Pattern);
    }
    if(RequestedPattern.IsNone() && Distance>=Phase()->RangedHarassDistance &&
        OutPatterns.ContainsByPredicate([](const FFinalBossAttackPattern* P){return P->bRangedHarass;}))
        OutPatterns.RemoveAll([](const FFinalBossAttackPattern* P){return !P->bRangedHarass;});
}

bool AFinalBossCharacter::HasReadyAttackPattern(AActor* Target) const
{
    if(CanStraightCharge(Target)) return true;
    TArray<const FFinalBossAttackPattern*> Candidates;
    GatherReadyPatterns(Target,NAME_None,Candidates);
    return !Candidates.IsEmpty();
}

bool AFinalBossCharacter::IsMeleeExecution(EFinalBossExecution Execution)
{
    return Execution==EFinalBossExecution::Cleave || Execution==EFinalBossExecution::LineSlam ||
        Execution==EFinalBossExecution::Quake || Execution==EFinalBossExecution::Worldbreaker;
}

const FFinalBossAttackPattern* AFinalBossCharacter::FindChargeTemplate() const
{
    if(!Phase()) return nullptr;
    const FFinalBossAttackPattern* Fallback=nullptr;
    for(const FFinalBossAttackPattern& Pattern:Phase()->Patterns)
    {
        if(!Pattern.Attack.Animation || Pattern.bRangedHarass) continue;
        if(Pattern.Execution==EFinalBossExecution::LineSlam) return &Pattern;
        if(!Fallback && Pattern.Execution==EFinalBossExecution::Cleave) Fallback=&Pattern;
    }
    return Fallback;
}

bool AFinalBossCharacter::CanStraightCharge(AActor* Target) const
{
    if(!bPhaseOneCharge || PhaseIndex!=0 || IsWaitingForRoomReveal() || IsDead() || bTransitioning || bFinalAttackActive ||
        bCombatRepositioning || !IsValid(Target) || !GetWorld() || GetWorld()->GetTimeSeconds()<NextChargeTime) return false;
    const float Distance=FVector::Dist2D(GetActorLocation(),Target->GetActorLocation());
    return Distance>=ChargeMinDistanceCm && Distance<=ChargeMaxDistanceCm && FindChargeTemplate() && HasClearPath(Target,GetActorLocation());
}

bool AFinalBossCharacter::StartStraightCharge(AActor* Target)
{
    const FFinalBossAttackPattern* Template=FindChargeTemplate();
    if(!Template || !IsValid(Target)) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    FVector Direction=(Target->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
    if(Direction.IsNearlyZero()) Direction=GetActorForwardVector().GetSafeNormal2D();
    // 방향과 길이는 예고 시점에 고정한다. 이후 플레이어를 따라가지 않으므로 옆으로 빠지면 피할 수 있다.
    float Length=FVector::Dist2D(GetActorLocation(),Target->GetActorLocation())+ChargeOvershootCm;
    const float Probe=FMath::Max(40.f,GetCapsuleComponent()->GetScaledCapsuleRadius()*0.6f);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FinalBossChargeWall),false,this);
    FHitResult Wall;
    if(GetWorld()->SweepSingleByObjectType(Wall,GetActorLocation(),GetActorLocation()+Direction*Length,FQuat::Identity,
        FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(Probe),Query))
        Length=FMath::Max(0.f,Wall.Distance-60.f);
    if(Length<300.f) return false;

    ActiveAttack=*Template;
    ActiveAttack.Execution=EFinalBossExecution::LineSlam; // 바닥 예고선(레인) 표시를 그대로 쓴다.
    ActiveAttack.bRangedHarass=false;
    ActiveAttack.Attack.MinRange=0;ActiveAttack.Attack.MaxRange=Length;ActiveAttack.Attack.ChargeHalfWidth=ChargeHalfWidthCm;
    ActiveAttack.Attack.Damage*=ChargeDamageMultiplier;
    ActiveAttack.Attack.DamageDelaySeconds=ChargeWindupSeconds*AttackDelayMultiplier;ActiveAttack.Attack.RecoverySeconds=ChargeRecoverySeconds;
    ActiveAttack.Attack.DisplayName=NSLOCTEXT("FinalBoss","StraightCharge","Straight Charge");
    FinalTarget=Target;PreviousPattern=TEXT("StraightCharge");SpawnedAttackEffects=0;
    Forward=Direction;Origin=GetActorLocation();AreaCenters.Reset();
    ChargeLengthCm=Length;ChargeTravelledCm=0;

    if(AAIController* AI=Cast<AAIController>(GetController())) AI->StopMovement();
    GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->bOrientRotationToMovement=false;
    bStraightCharge=true;bChargeDashing=false;
    bFinalAttackActive=true;bImpactResolved=false;bContinuousActive=false;bFinalAttackHit=false;
    WaveIndex=0;ResolvedHits=0;FlashUntil=0;++AttackSerial;
    ImpactTime=Now+ActiveAttack.Attack.DamageDelaySeconds;
    EndTime=ImpactTime+Length/FMath::Max(100.f,ChargeSpeedCmPerSecond)+ChargeRecoverySeconds;
    NextChargeTime=Now+ChargeCooldownSeconds;
    // 예고 동안 공격 모션 앞부분을 천천히 재생해 힘을 모으는 자세를 보여 준다.
    UAnimSequenceBase* Windup=ActiveAttack.Attack.Animation;
    PlaySequence(Windup,false,Windup->GetPlayLength()*0.35f/FMath::Max(0.1f,ActiveAttack.Attack.DamageDelaySeconds),true);
    StartWindupEffects();
    UE_LOG(LogTemp,Display,TEXT("FinalBoss phase %d started StraightCharge length %.0f"),GetCurrentPhase(),Length);
    return true;
}

void AFinalBossCharacter::TickStraightCharge(float DeltaSeconds)
{
    const FVector Previous=GetActorLocation();
    const float Step=FMath::Min(ChargeSpeedCmPerSecond*DeltaSeconds,FMath::Max(0.f,ChargeLengthCm-ChargeTravelledCm));
    FVector Next=Previous+Forward*Step;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FinalBossCharge),false,this);
    // 계단·경사 높이를 따라간다.
    const float Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FHitResult Floor;
    if(GetWorld()->LineTraceSingleByObjectType(Floor,Next+FVector(0,0,Half),Next-FVector(0,0,Half*3),FCollisionObjectQueryParams(ECC_WorldStatic),Query))
        Next.Z=Floor.ImpactPoint.Z+Half;
    // 벽(정적 지형)에 막히면 멈춘다. 플레이어·동료는 밀치지 않고 통과하며 판정만 받는다.
    FHitResult Wall;
    const bool bBlocked=GetWorld()->SweepSingleByObjectType(Wall,Previous,Next,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),
        FCollisionShape::MakeSphere(FMath::Max(40.f,GetCapsuleComponent()->GetScaledCapsuleRadius()*0.6f)),Query);
    if(bBlocked) Next=Wall.Location;
    SetActorLocation(Next,false);
    SetActorRotation(Forward.Rotation());
    ChargeTravelledCm+=FVector::Dist2D(Previous,Next);

    AActor* Target=FinalTarget.Get();
    if(!bFinalAttackHit && IsValid(Target) && FMath::Abs(Target->GetActorLocation().Z-Next.Z)<350.f)
    {
        float Reach=ChargeHalfWidthCm;
        if(const ACharacter* Character=Cast<ACharacter>(Target)) Reach+=Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
        const FVector Point=Target->GetActorLocation();
        if(FVector::DistSquared2D(Point,FMath::ClosestPointOnSegment(Point,Previous,Next))<=Reach*Reach) ApplyAttackDamage(Target);
    }
    if(bBlocked || ChargeTravelledCm>=ChargeLengthCm-2.f || Step<=KINDA_SMALL_NUMBER)
    {
        bChargeDashing=false;
        EndTime=GetWorld()->GetTimeSeconds()+ChargeRecoverySeconds;
        PlaySequence(IdleAnimation,true);
    }
}

bool AFinalBossCharacter::TryStartAttackPattern(AActor* Target,FName RequestedPattern)
{
    TArray<const FFinalBossAttackPattern*> Candidates;
    GatherReadyPatterns(Target,RequestedPattern,Candidates);
    // 1페이즈 직선 돌격은 패턴 에셋과 별개인 공격이다. 멀리 있으면 고르고, 다른 패턴이 있으면 확률로 섞는다.
    if(RequestedPattern.IsNone() && CanStraightCharge(Target) &&
        (Candidates.IsEmpty() || FMath::FRand()<ChargeChanceWithOtherPatterns) && StartStraightCharge(Target)) return true;
    if(Candidates.IsEmpty()) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    float Total=0;
    for(const FFinalBossAttackPattern* P:Candidates) Total+=P->Attack.SelectionWeight*(P->Attack.PatternId==PreviousPattern ? 0.35f : 1.0f);
    float Roll=FMath::FRandRange(0.0f,Total);
    const FFinalBossAttackPattern* Chosen=Candidates.Last();
    for(const FFinalBossAttackPattern* Candidate:Candidates)
    {
        Roll-=Candidate->Attack.SelectionWeight*(Candidate->Attack.PatternId==PreviousPattern ? 0.35f : 1.0f);
        if(Roll<=0) { Chosen=Candidate;break; }
    }
    ActiveAttack=*Chosen;FinalTarget=Target;PreviousPattern=ActiveAttack.Attack.PatternId;SpawnedAttackEffects=0;
    // 근접 패턴은 피할 시간을 주기 위해 선딜레이를 늘린다(복사본만 수정, 에셋 값은 그대로).
    if(IsMeleeExecution(ActiveAttack.Execution) && !ActiveAttack.bRangedHarass)
        ActiveAttack.Attack.DamageDelaySeconds+=MeleeWindupExtraSeconds;
    ActiveAttack.Attack.DamageDelaySeconds*=AttackDelayMultiplier;
    if(PhaseIndex==2)
    {
        // 3페이즈 완화(복사본만 수정, 패턴 에셋 값은 그대로).
        ActiveAttack.Attack.DamageDelaySeconds*=Phase3WindupMultiplier;
        ActiveAttack.Attack.CooldownSeconds*=Phase3CooldownMultiplier;
        ActiveAttack.ActiveSeconds*=Phase3ActiveSlowdown;
        ActiveAttack.RingHalfWidth*=Phase3RingWidthMultiplier;
        ActiveAttack.PulseInterval*=Phase3MeteorIntervalMultiplier;
        ActiveAttack.PulseCount=FMath::Max(1,ActiveAttack.PulseCount-Phase3MeteorPulseReduction);
    }
    Forward=(Target->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
    if(Forward.IsNearlyZero()) Forward=GetActorForwardVector();
    Origin=GetActorLocation();AreaCenters.Reset();
    LockedBoltAim=Target->GetActorLocation()+FVector(0,0,25);
    if(ActiveAttack.Execution==EFinalBossExecution::SoulMines || ActiveAttack.Execution==EFinalBossExecution::MeteorRain)
    {
        Origin=Target->GetActorLocation();AreaCenters.Add(Origin);
        if(ActiveAttack.Execution==EFinalBossExecution::SoulMines)
        {
            const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
            AreaCenters.Add(Origin+Right*650);AreaCenters.Add(Origin-Right*650);
        }
    }
    if(AAIController* AI=Cast<AAIController>(GetController())) AI->StopMovement();
    GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->bOrientRotationToMovement=false;
    bFinalAttackActive=true;bImpactResolved=false;bContinuousActive=false;bFinalAttackHit=false;
    WaveIndex=0;ResolvedHits=0;FlashUntil=0;++AttackSerial;
    ImpactTime=Now+FMath::Max(0.0f,ActiveAttack.Attack.DamageDelaySeconds);
    EndTime=ImpactTime+FMath::Max(0.15f,ActiveAttack.Attack.RecoverySeconds);
    Cooldowns.Add(PreviousPattern,Now+ActiveAttack.Attack.CooldownSeconds);
    float Duration=ActiveAttack.Attack.DamageDelaySeconds+ActiveAttack.Attack.RecoverySeconds;
    if(ActiveAttack.Execution==EFinalBossExecution::MeteorRain) Duration+=FMath::Max(0,ActiveAttack.PulseCount-1)*ActiveAttack.PulseInterval;
    if(ActiveAttack.Execution==EFinalBossExecution::ExpandingRing || ActiveAttack.Execution==EFinalBossExecution::Worldbreaker) Duration+=ActiveAttack.ActiveSeconds;
    PlaySequence(ActiveAttack.Attack.Animation,false,ActiveAttack.Attack.Animation->GetPlayLength()/FMath::Max(0.1f,Duration));
    StartWindupEffects();
    UE_LOG(LogTemp,Display,TEXT("FinalBoss phase %d started %s"),GetCurrentPhase(),*PreviousPattern.ToString());
    return true;
}

void AFinalBossCharacter::Tick(float DeltaSeconds)
{
    RefreshGASProtection();
    ACharacter::Tick(DeltaSeconds);
    // 1페이즈 최대 HP 적용. DT 초기화가 GAS 최대 HP를 덮어쓰므로 초기화 직후 한 번 더 적용한다.
    if(!bPhaseHealthReady || (!bPhaseHealthAfterInit && HasInitializedEnemy()))
    {
        bPhaseHealthReady=true;bPhaseHealthAfterInit=HasInitializedEnemy();
        if(PhaseIndex==0 && !bTransitioning && !IsDead()) { SetPhaseMaxHealth(0);RestoreHealthForPhase(MaxHealth); }
    }
    // 최종 보스 크기는 DT_IC_Monster의 Visual Scale Multiplier(일반 몬스터 키 160cm 기준 배율)로 정한다.
    if(bDeathSequence) { TickDeathSequence();return; }
    if(IsDead() || IsWaitingForRoomReveal()) return;
    if(bDescentPending) BeginDescent();
    if(bDescending) { TickDescent(DeltaSeconds);return; }
    if(bTransitioning) { TickPhaseTransition();return; }
    if(bCombatRepositioning) { TickCombatReposition(DeltaSeconds);return; }
    if(!bFinalAttackActive) { UpdateLocomotion();return; }
    const double Now=GetWorld()->GetTimeSeconds();
    if(!bImpactResolved)
    {
        const FVector PreparedFacing=ActiveAttack.Execution==EFinalBossExecution::Worldbreaker ? Forward.RotateAngleAxis(-ActiveAttack.SweepDegrees*0.5f,FVector::UpVector) : Forward;
        SetActorRotation(FMath::RInterpTo(GetActorRotation(),PreparedFacing.Rotation(),DeltaSeconds,14));
    }
    if(!bImpactResolved && Now>=ImpactTime) ResolveImpact();
    if(bChargeDashing) TickStraightCharge(DeltaSeconds);
    if(bContinuousActive) TickActiveAttack(DeltaSeconds);
    if(bImpactResolved && !bContinuousActive && !bChargeDashing && Now>=EndTime) FinishFinalAttack();
}

bool AFinalBossCharacter::HasClearPath(AActor* Target,const FVector& From) const
{
    FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(FinalBossDamage),false,this);Params.AddIgnoredActor(Target);
    return !GetWorld()->LineTraceSingleByChannel(Hit,From,Target->GetActorLocation(),ECC_Visibility,Params);
}

bool AFinalBossCharacter::TargetInLane(const FVector& Point,const FVector& Start,const FVector& Direction,float Length,float HalfWidth) const
{
    const FVector Delta=Point-Start;
    const float Along=FVector::DotProduct(Delta,Direction);
    const float Clamped=FMath::Clamp(Along,0.0f,Length);
    return FVector::DistSquared2D(Point,Start+Direction*Clamped)<=HalfWidth*HalfWidth;
}

bool AFinalBossCharacter::TargetInCurrentArea(AActor* Target) const
{
    const FVector Point=Target->GetActorLocation();
    if(FMath::Abs(Point.Z-Origin.Z)>350) return false;
    const FMonsterAttackPattern& A=ActiveAttack.Attack;
    if(ActiveAttack.Execution==EFinalBossExecution::SoulMines || ActiveAttack.Execution==EFinalBossExecution::MeteorRain)
    {
        for(const FVector& Center:AreaCenters)
            if(FVector::Dist2D(Point,Center)<=A.AreaRadius && HasClearPath(Target,Center)) return true;
        return false;
    }
    if(!HasClearPath(Target,Origin)) return false;
    const TArray<FMonsterCombatDisplayState> Lanes=MakeLaneTelegraphs();
    if(!Lanes.IsEmpty())
    {
        for(const FMonsterCombatDisplayState& Lane:Lanes)
            if(TargetInLane(Point,Lane.Center,Lane.Facing,Lane.MaxRange,Lane.LaneHalfWidth)) return true;
        return false;
    }
    const FVector Delta=Point-Origin;const float Distance=Delta.Size2D();
    if(Distance<A.MinRange || Distance>A.MaxRange) return false;
    if(ActiveAttack.Execution==EFinalBossExecution::Quake) return true;
    return Distance<1 || FVector::DotProduct(Delta.GetSafeNormal2D(),Forward)>=FMath::Cos(FMath::DegreesToRadians(A.HitHalfAngleDegrees));
}

void AFinalBossCharacter::ApplyAttackDamage(AActor* Target)
{
    if(!IsValid(Target)) return;
    if(DealCombatDamage(Target,ActiveAttack.Attack.Damage)) { bFinalAttackHit=true;++ResolvedHits; }
}

void AFinalBossCharacter::ResolveImpact()
{
    const double Now=GetWorld()->GetTimeSeconds();
    bImpactResolved=true;FlashUntil=Now+0.18;LastImpactOrigin=Origin;
    if(bStraightCharge)
    {
        // 선딜레이가 끝나면 예고선을 따라 달려 나간다. 판정은 이동 중에 처리한다.
        StopWindupEffects(true);
        bChargeDashing=true;
        PlaySequence(MoveAnimation,true,1.8f);
        return;
    }
    // Charging markers must end at impact; the pack's long-lived core can otherwise look like a live mine.
    StopWindupEffects(true);
    SpawnAttackImpactEffects();
    if(ActiveAttack.Execution==EFinalBossExecution::ExpandingRing || ActiveAttack.Execution==EFinalBossExecution::Worldbreaker)
    {
        bContinuousActive=true;ActiveStartTime=Now;
        CurrentRingRadius=ActiveAttack.Attack.MinRange;
        CurrentSweepAngle=-ActiveAttack.SweepDegrees*0.5f;
        const int32 Count=ActiveAttack.Execution==EFinalBossExecution::ExpandingRing ? 12 : 1;
        for(int32 Index=0;Index<Count;++Index)
            if(UNiagaraComponent* Effect=SpawnAbsorption(ActiveAttack.WindupEffect,GroundEffectLocation(Origin),90.0f)) ActiveEffects.Add(Effect);
        UpdateActiveEffects();
        EndTime=Now+FMath::Max(0.2f,ActiveAttack.ActiveSeconds)+ActiveAttack.Attack.RecoverySeconds;
        return;
    }
    AActor* Target=FinalTarget.Get();
    if(ActiveAttack.Execution==EFinalBossExecution::SoulBolt)
    {
        const FVector Start=Origin+Forward*(GetCapsuleComponent()->GetScaledCapsuleRadius()+100);
        FActorSpawnParameters Params;Params.Owner=this;Params.Instigator=this;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if(AFinalBossSoulBolt* Bolt=GetWorld()->SpawnActor<AFinalBossSoulBolt>(Start,(LockedBoltAim-Start).Rotation(),Params))
        {
            const float SpawnOffset=GetCapsuleComponent()->GetScaledCapsuleRadius()+100;
            const float Life=FMath::Max(0.1f,(ActiveAttack.Attack.MaxRange-SpawnOffset)/1100.0f);
            Bolt->InitializeBolt(this,ActiveAttack.Attack.Damage,AttackSerial,Life,ActiveAttack.EffectColor,ActiveAttack.WindupEffect);LiveBolts.Add(Bolt);
            EndTime=Now+FMath::Max(Life,ActiveAttack.Attack.RecoverySeconds);
        }
        return;
    }
    if(IsValid(Target) && TargetInCurrentArea(Target)) ApplyAttackDamage(Target);
    if(ActiveAttack.Execution==EFinalBossExecution::MeteorRain && ++WaveIndex<FMath::Max(1,ActiveAttack.PulseCount) && IsValid(Target))
    {
        Origin=Target->GetActorLocation();AreaCenters.Reset();AreaCenters.Add(Origin);
        ImpactTime=Now+FMath::Max(0.2f,ActiveAttack.PulseInterval*AttackDelayMultiplier);bImpactResolved=false;
        EndTime=ImpactTime+ActiveAttack.Attack.RecoverySeconds;
        StartWindupEffects();
    }
}

void AFinalBossCharacter::TickActiveAttack(float DeltaSeconds)
{
    const float Alpha=FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds()-ActiveStartTime)/FMath::Max(0.2f,ActiveAttack.ActiveSeconds)),0.0f,1.0f);
    const FMonsterAttackPattern& A=ActiveAttack.Attack;
    AActor* Target=FinalTarget.Get();
    const FVector Delta=IsValid(Target) ? Target->GetActorLocation()-Origin : FVector::ZeroVector;
    bool bInside=false;
    if(ActiveAttack.Execution==EFinalBossExecution::ExpandingRing)
    {
        const float Previous=CurrentRingRadius;
        CurrentRingRadius=FMath::Lerp(A.MinRange,A.MaxRange,Alpha);
        const float Radius=Delta.Size2D();
        float FeetZ=IsValid(Target) ? Target->GetActorLocation().Z : BIG_NUMBER;
        if(const ACharacter* Character=Cast<ACharacter>(Target)) FeetZ-=Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        // Ground height can differ between the throne, the caster and the player.
        // Compare jump clearance against the floor under the target, never the spawn platform.
        float FloorZ=Origin.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if(IsValid(Target))
        {
            FHitResult FloorHit;
            FCollisionQueryParams FloorParams(SCENE_QUERY_STAT(FinalBossRingFloor),false,this);
            FloorParams.AddIgnoredActor(Target);
            const FVector TraceStart=Target->GetActorLocation();
            if(GetWorld()->LineTraceSingleByChannel(FloorHit,TraceStart,TraceStart-FVector(0,0,1500),ECC_Visibility,FloorParams))
                FloorZ=FloorHit.ImpactPoint.Z;
        }
        bInside=Radius>=Previous-ActiveAttack.RingHalfWidth && Radius<=CurrentRingRadius+ActiveAttack.RingHalfWidth && FeetZ<=FloorZ+70;
    }
    else
    {
        const float Previous=CurrentSweepAngle;
        CurrentSweepAngle=FMath::Lerp(-ActiveAttack.SweepDegrees*0.5f,ActiveAttack.SweepDegrees*0.5f,Alpha);
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
        const float Angle=FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(Delta,Right),FVector::DotProduct(Delta,Forward)));
        bInside=Delta.Size2D()>=A.MinRange && Delta.Size2D()<=A.MaxRange &&
            Angle>=Previous-A.HitHalfAngleDegrees && Angle<=CurrentSweepAngle+A.HitHalfAngleDegrees && FMath::Abs(Delta.Z)<350;
        SetActorRotation(Forward.RotateAngleAxis(CurrentSweepAngle,FVector::UpVector).Rotation());
    }
    UpdateActiveEffects();
    if(!bFinalAttackHit && IsValid(Target) && bInside && HasClearPath(Target,Origin)) ApplyAttackDamage(Target);
    if(Alpha>=1)
    {
        bContinuousActive=false;
        for(UNiagaraComponent* Effect:ActiveEffects) if(IsValid(Effect)) Effect->DestroyComponent();
        ActiveEffects.Reset();
    }
}

bool AFinalBossCharacter::ResolveBoltHit(AActor* Target,float Damage,int32 Serial)
{
    if(IsDead() || bTransitioning || Serial!=AttackSerial || !IsValid(Target) || Target!=FinalTarget.Get() || bFinalAttackHit) return false;
    SpawnImpactEffect(Target->GetActorLocation(),Forward);
    if(!DealCombatDamage(Target,Damage)) return false;
    bFinalAttackHit=true;++ResolvedHits;
    return true;
}

void AFinalBossCharacter::FinishFinalAttack()
{
    StopWindupEffects(true);
    bFinalAttackActive=false;bContinuousActive=false;bStraightCharge=false;bChargeDashing=false;FinalTarget.Reset();
    GetCharacterMovement()->bOrientRotationToMovement=true;UpdateLocomotion();
}

bool AFinalBossCharacter::TryStartCombatReposition(AActor* Target)
{
    if(!bEnablePhaseOneMovement || PhaseIndex!=0 || bTransitioning || IsDead() || bFinalAttackActive ||
        bCombatRepositioning || !IsValid(Target) || GetCharacterMovement()->MaxWalkSpeed<1) return false;
    AAIController* AI=Cast<AAIController>(GetController());
    UNavigationSystemV1* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    if(!AI || !Nav) return false;
    const FVector Toward=(Target->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Toward)*StepSide;
    const float Distance=FVector::Dist2D(Target->GetActorLocation(),GetActorLocation());
    const FVector Offset=Distance>1500 ? Toward*450+Side*160 : Distance<650 ? -Toward*320+Side*180 : Side*420;
    for(float Sign:{1.0f,-1.0f})
    {
        const FVector Desired=GetActorLocation()+Offset*Sign;
        if(FVector::Dist2D(Desired,GetHomeLocation())>HomeLeashRadius-400) continue;
        FNavLocation Goal;
        if(!Nav->ProjectPointToNavigation(Desired,Goal,FVector(200,200,500))) continue;
        if(FVector::Dist2D(Goal.Location,GetActorLocation())<150) continue;
        if(AI->MoveToLocation(Goal.Location,60,false,true,true,false,nullptr,false)==EPathFollowingRequestResult::Failed) continue;
        StepSide*=-1;bCombatRepositioning=true;RepositionTarget=Target;
        CombatStepEndTime=GetWorld()->GetTimeSeconds()+CombatStepSeconds;
        GetCharacterMovement()->bOrientRotationToMovement=false;
        UE_LOG(LogTemp,Display,TEXT("FinalBoss phase 1 combat step to %s"),*Goal.Location.ToCompactString());return true;
    }
    return false;
}

void AFinalBossCharacter::TickCombatReposition(float DeltaSeconds)
{
    AAIController* AI=Cast<AAIController>(GetController());
    if(GetWorld()->GetTimeSeconds()>=CombatStepEndTime || !RepositionTarget.IsValid() || !AI || AI->GetMoveStatus()!=EPathFollowingStatus::Moving)
    {
        StopCombatReposition();UpdateLocomotion();return;
    }
    const FVector Toward=(RepositionTarget->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
    SetActorRotation(FMath::RInterpTo(GetActorRotation(),Toward.Rotation(),DeltaSeconds,6.0f));
    UpdateLocomotion();
}

void AFinalBossCharacter::StopCombatReposition()
{
    if(!bCombatRepositioning) return;
    bCombatRepositioning=false;RepositionTarget.Reset();
    if(AAIController* AI=Cast<AAIController>(GetController())) AI->StopMovement();
    GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->bOrientRotationToMovement=true;
}

void AFinalBossCharacter::CancelAttackPattern()
{
    UCombatMotionLibrary::StopAction(GetMesh(),0.14f);
    StopCombatReposition();
    StopWindupEffects(true);
    bFinalAttackActive=false;bContinuousActive=false;bImpactResolved=false;bStraightCharge=false;bChargeDashing=false;FinalTarget.Reset();
    ++AttackSerial;
    for(const TWeakObjectPtr<AFinalBossSoulBolt>& Bolt:LiveBolts) if(Bolt.IsValid()) Bolt->Destroy();
    LiveBolts.Reset();
    GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->bOrientRotationToMovement=true;
    if(!IsDead() && !bTransitioning) UpdateLocomotion();
}

FMonsterCombatDisplayState AFinalBossCharacter::MakeTelegraph() const
{
    FMonsterCombatDisplayState State;
    const int32 DisplayPhase=bTransitioning && PhaseIndex==2 && !bAwakenedAppearanceApplied ? 2 : GetCurrentPhase();
    State.StatusLine=FText::FromString(FString::Printf(TEXT("PHASE %d/3 | HP %.0f / %.0f"),DisplayPhase,GetCurrentHealth(),MaxHealth));
    State.PhaseColor=GetPhaseColor();State.bUsePhaseColor=true;State.MaxRange=0;
    if(IsDead()) { State.Stage=EMonsterCombatStage::Dead;return State; }
    if(bTransitioning)
    {
        State.Stage=EMonsterCombatStage::PhaseTransition;
        const EFinalBossTransitionStage Stage=GetTransitionStage();
        State.AttackName=FText::FromString(Stage==EFinalBossTransitionStage::Awakening ? TEXT("AWAKENING") :
            Stage==EFinalBossTransitionStage::Defeat ? TEXT("DEFEATED") : Stage==EFinalBossTransitionStage::Smoke ? TEXT("RESURRECTION - SMOKE") : TEXT("REAPER REBORN"));
        return State;
    }
    State.Stage=EMonsterCombatStage::Idle;
    if(bCombatRepositioning) State.AttackName=FText::FromString(TEXT("REPOSITIONING"));
    if(!bFinalAttackActive) return State;
    const FMonsterAttackPattern& A=ActiveAttack.Attack;
    State.AttackName=A.DisplayName.IsEmpty() ? FText::FromName(A.PatternId) : A.DisplayName;
    if(ActiveAttack.Execution==EFinalBossExecution::MeteorRain)
        State.AttackName=FText::FromString(FString::Printf(TEXT("%s (%d/%d)"),*State.AttackName.ToString(),FMath::Min(WaveIndex+1,ActiveAttack.PulseCount),ActiveAttack.PulseCount));
    State.bUseFixedCenter=true;State.Center=Origin;State.Facing=Forward;State.MinRange=A.MinRange;State.MaxRange=A.MaxRange;
    State.HalfAngleDegrees=A.HitHalfAngleDegrees;State.Shape=EMonsterAttackDisplayShape::Sector;
    switch(ActiveAttack.Execution)
    {
    case EFinalBossExecution::LineSlam:
    case EFinalBossExecution::SoulBolt:
    case EFinalBossExecution::RiftFan:
        State.Shape=EMonsterAttackDisplayShape::Lane;State.MinRange=0;State.LaneHalfWidth=A.ChargeHalfWidth;break;
    case EFinalBossExecution::RiftCross:
        State.Shape=EMonsterAttackDisplayShape::Lane;State.MinRange=0;State.LaneHalfWidth=A.ChargeHalfWidth;
        State.Center=Origin-Forward*A.MaxRange;State.MaxRange=A.MaxRange*2;break;
    case EFinalBossExecution::SoulMines:
    case EFinalBossExecution::MeteorRain:
        State.Shape=EMonsterAttackDisplayShape::Circle;State.MinRange=0;State.MaxRange=A.AreaRadius;break;
    case EFinalBossExecution::Quake:
        State.Shape=EMonsterAttackDisplayShape::Circle;break;
    case EFinalBossExecution::ExpandingRing:
        State.Shape=EMonsterAttackDisplayShape::Circle;
        State.MinRange=FMath::Max(0.0f,A.MinRange-ActiveAttack.RingHalfWidth);
        State.MaxRange=A.MaxRange+ActiveAttack.RingHalfWidth;
        if(bContinuousActive)
        {
            State.MinRange=FMath::Max(0.0f,CurrentRingRadius-ActiveAttack.RingHalfWidth);
            State.MaxRange=CurrentRingRadius+ActiveAttack.RingHalfWidth;
        }
        break;
    case EFinalBossExecution::Worldbreaker:
        State.HalfAngleDegrees=FMath::Min(180.0f,ActiveAttack.SweepDegrees*0.5f+A.HitHalfAngleDegrees);
        if(bContinuousActive) { State.Facing=Forward.RotateAngleAxis(CurrentSweepAngle,FVector::UpVector);State.HalfAngleDegrees=A.HitHalfAngleDegrees; }
        break;
    default:break;
    }
    State.Stage=!bImpactResolved ? EMonsterCombatStage::Windup : bContinuousActive ? EMonsterCombatStage::Active :
        GetWorld()->GetTimeSeconds()<FlashUntil ? EMonsterCombatStage::DamageCheck : EMonsterCombatStage::Recovery;
    if(!bImpactResolved)
    {
        State.WindupDurationSeconds=WaveIndex>0 ? FMath::Max(0.2f,ActiveAttack.PulseInterval) : FMath::Max(0.0f,A.DamageDelaySeconds);
        State.WindupRemainingSeconds=FMath::Clamp(static_cast<float>(ImpactTime-GetWorld()->GetTimeSeconds()),0.0f,State.WindupDurationSeconds);
    }
    return State;
}

FMonsterCombatDisplayState AFinalBossCharacter::GetCombatDisplayState() const { return MakeTelegraph(); }

TArray<FMonsterCombatDisplayState> AFinalBossCharacter::GetAttackTelegraphs() const
{
    TArray<FMonsterCombatDisplayState> States;States.Add(MakeTelegraph());
    if(!bFinalAttackActive || bTransitioning || IsDead()) return States;
    if(ActiveAttack.Execution==EFinalBossExecution::SoulMines)
    {
        for(int32 Index=1;Index<AreaCenters.Num();++Index)
        { FMonsterCombatDisplayState Extra=States[0];Extra.Center=AreaCenters[Index];States.Add(Extra); }
    }
    const TArray<FMonsterCombatDisplayState> Lanes=MakeLaneTelegraphs();
    if(!Lanes.IsEmpty()) return Lanes;
    if(ActiveAttack.Execution==EFinalBossExecution::MeteorRain && GetWorld()->GetTimeSeconds()<FlashUntil && !bImpactResolved)
    {
        FMonsterCombatDisplayState Extra=States[0];Extra.Center=LastImpactOrigin;Extra.Stage=EMonsterCombatStage::DamageCheck;
        Extra.WindupDurationSeconds=0;Extra.WindupRemainingSeconds=0;States.Add(Extra);
    }
    return States;
}

TArray<FMonsterCombatDisplayState> AFinalBossCharacter::MakeLaneTelegraphs() const
{
    TArray<FMonsterCombatDisplayState> Lanes;
    FMonsterCombatDisplayState Base=MakeTelegraph();
    Base.Shape=EMonsterAttackDisplayShape::Lane;Base.MinRange=0;
    Base.LaneHalfWidth=ActiveAttack.Attack.ChargeHalfWidth;
    if(ActiveAttack.Execution==EFinalBossExecution::RiftCross)
    {
        Lanes.Add(Base);Base.Facing=FVector::CrossProduct(FVector::UpVector,Forward);
        Base.Center=Origin-Base.Facing*ActiveAttack.Attack.MaxRange;Lanes.Add(Base);
    }
    else if(ActiveAttack.Execution==EFinalBossExecution::RiftFan)
    {
        const int32 Count=FMath::Clamp(ActiveAttack.FanLaneCount,2,7);
        const float Spread=FMath::Clamp(ActiveAttack.FanSpreadDegrees,10.0f,150.0f);
        for(int32 Index=0;Index<Count;++Index)
        {
            Base.Center=Origin;Base.MaxRange=ActiveAttack.Attack.MaxRange;
            Base.Facing=Forward.RotateAngleAxis(FMath::Lerp(-Spread*0.5f,Spread*0.5f,static_cast<float>(Index)/(Count-1)),FVector::UpVector);
            Lanes.Add(Base);
        }
    }
    else if(ActiveAttack.Execution==EFinalBossExecution::LineSlam) Lanes.Add(Base);
    return Lanes;
}

void AFinalBossCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    // 사망 슬로 모션 중에 맵을 나가도 시간 배율이 남지 않게 되돌린다.
    if(bDeathSequence || IsDead()) UGameplayStatics::SetGlobalTimeDilation(this,1.f);
    StopWindupEffects(true);
    EndAwakeningVeil();
    RestoreAwakeningCamera();
    for(const TWeakObjectPtr<AFinalBossSoulBolt>& Bolt:LiveBolts) if(Bolt.IsValid()) Bolt->Destroy();
    LiveBolts.Reset();Super::EndPlay(Reason);
}

