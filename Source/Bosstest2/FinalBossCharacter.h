// 최종 보스 캐릭터의 공격 패턴과 상태 전환을 실행합니다.
// 등장, 전투 진행, 사망 시 연출을 실제 보스 액터와 연결합니다.

#pragma once

#include "SemiBossCharacter.h"
#include "FinalBossPhaseSet.h"
#include "FinalBossCharacter.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class ACameraActor;
class AFinalBossSoulBolt;
class APlayerController;
class UStaticMeshComponent;
class UParticleSystemComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class USkeletalMesh;

UCLASS(Blueprintable)
class BOSSTEST2_API AFinalBossCharacter : public ASemiBossCharacter
{
    GENERATED_BODY()
public:
    AFinalBossCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer) override;
    virtual bool TryStartAttackPattern(AActor* Target,FName RequestedPattern=NAME_None) override;
    virtual void CancelAttackPattern() override;
    virtual bool IsAttackPatternActive() const override { return bFinalAttackActive || bTransitioning; }
    virtual bool WasLastAttackHit() const override { return bFinalAttackHit; }
    virtual FMonsterCombatDisplayState GetCombatDisplayState() const override;

    UFUNCTION(BlueprintPure,Category="Final Boss")
    TArray<FMonsterCombatDisplayState> GetAttackTelegraphs() const;
    UFUNCTION(BlueprintPure,Category="Final Boss")
    int32 GetCurrentPhase() const { return PhaseIndex+1; }
    UFUNCTION(BlueprintPure,Category="Final Boss")
    bool IsPhaseTransitioning() const { return bTransitioning; }
    UFUNCTION(BlueprintPure,Category="Final Boss")
    FLinearColor GetPhaseColor() const;
    UFUNCTION(BlueprintPure,Category="Final Boss")
    int32 GetResolvedHitCount() const { return ResolvedHits; }
    UFUNCTION(BlueprintPure,Category="Final Boss")
    bool IsAwakeningCameraActive() const { return AwakeningCamera!=nullptr; }
    UFUNCTION(BlueprintPure,Category="Final Boss")
    bool HasAwakenedAppearance() const { return bAwakenedAppearanceApplied; }
    UFUNCTION(BlueprintPure,Category="Final Boss")
    float GetAwakeningVeilCoverage() const { return VeilCoverage; }
    UFUNCTION(BlueprintPure,Category="Final Boss")
    int32 GetActiveWindupEffectCount() const;
    UFUNCTION(BlueprintPure,Category="Final Boss")
    int32 GetSpawnedAttackEffectCount() const { return SpawnedAttackEffects; }
    UFUNCTION(BlueprintPure,Category="Final Boss")
    bool IsAwakeningAbsorptionActive() const;

    UFUNCTION(BlueprintPure,Category="Final Boss")
    bool HasReadyAttackPattern(AActor* Target) const;
    UFUNCTION(BlueprintPure,Category="Final Boss")
    EFinalBossTransitionStage GetTransitionStage() const;
    UFUNCTION(BlueprintPure,Category="Final Boss")
    bool IsCombatRepositioning() const { return bCombatRepositioning; }
    bool TryStartCombatReposition(AActor* Target);

    bool ResolveBoltHit(AActor* Target,float Damage,int32 Serial);

    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Final Boss")
    TSoftObjectPtr<UFinalBossPhaseSet> PhaseSetAsset;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Final Boss")
    TSoftObjectPtr<UMaterialInterface> PhaseOverlayMaterial;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss")
    bool bEnableAwakeningCamera = true;
    /** 페이즈별 최대 HP. 페이즈가 바뀔 때 최대 HP를 이 값으로 바꾸고 가득 채운다(3페이즈는 부활 비율 적용). 0이면 바꾸지 않는다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Health",meta=(ClampMin="0"))
    float Phase1MaxHealth=5000.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Health",meta=(ClampMin="0"))
    float Phase2MaxHealth=7500.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Health",meta=(ClampMin="0"))
    float Phase3MaxHealth=10000.f;
    /** 1→2페이즈 전환 기준: 1페이즈 최대 HP 대비 비율(기존 300/1800). PhaseTwoEnterHealth가 0보다 크면 그 절대값이 우선한다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Health",meta=(ClampMin="0",ClampMax="1"))
    float PhaseTwoEnterFraction=0.1667f;
    /** 1→2페이즈 전환 기준 HP(절대값). 0이면 PhaseTwoEnterFraction, 그것도 0이면 페이즈 에셋의 EnterHealthFraction을 쓴다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss",meta=(ClampMin="0"))
    float PhaseTwoEnterHealth=0.f;
    /** 2페이즈(각성)를 시작할 때 채워 줄 HP. 0 이하이면 최대 HP로 가득 채운다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss",meta=(ClampMin="0"))
    float PhaseTwoStartHealth=0.f;
    /** 근접 패턴(Cleave·LineSlam·Quake·Worldbreaker)의 선딜레이에 더하는 시간. 예고 표시와 공격 모션도 같이 늘어난다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Combat",meta=(ClampMin="0",ClampMax="3",Units="s"))
    float MeleeWindupExtraSeconds=0.6f;
    static bool IsMeleeExecution(EFinalBossExecution Execution);
    /** 이 보스의 모든 공격(직선 돌격 포함) 선딜레이 배율. 예고 표시·모션도 같이 늘어난다. 다른 몬스터에는 영향 없음. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Combat",meta=(ClampMin="0.5",ClampMax="3"))
    float AttackDelayMultiplier=1.1f;
    /** 최종 사망 연출: 마지막 일격 순간 슬로 모션 배율과 길이(실제 초). 1이면 끔. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Death",meta=(ClampMin="0.1",ClampMax="1"))
    float DeathSlowMotionScale=0.35f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Death",meta=(ClampMin="0",ClampMax="3",Units="s"))
    float DeathSlowMotionSeconds=0.9f;
    /** 쓰러지는 모션 재생 속도. 1보다 작으면 묵직하게 쓰러진다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Death",meta=(ClampMin="0.3",ClampMax="2"))
    float DeathAnimationPlayRate=0.8f;
    /** 최종 사망 시 래그돌로 축 늘어지게 쓰러뜨린다(물리 에셋이 없으면 쓰러짐 모션으로 대체). */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Death")
    bool bRagdollOnDeath=true;
    /** 래그돌로 쓰러진 뒤 연기와 함께 사라지기까지의 시간. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Death",meta=(ClampMin="0.5",Units="s"))
    float RagdollSeconds=3.0f;
    /** 연기가 피어오른 뒤 몸이 사라지기까지의 시간. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Death",meta=(ClampMin="0",Units="s"))
    float RagdollVanishDelay=0.6f;
    /** (래그돌이 없을 때) 쓰러진 뒤 시체를 남겨 두는 시간과, 연기와 함께 바닥으로 가라앉아 사라지는 시간. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Death",meta=(ClampMin="0",Units="s"))
    float CorpseHoldSeconds=4.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Death",meta=(ClampMin="0.2",Units="s"))
    float CorpseSinkSeconds=2.5f;
    /** 3페이즈 완화: 선딜레이 추가 배율(AttackDelayMultiplier 위에 곱해진다). 대시 재사용 대기 중에도 피할 시간을 준다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Phase 3",meta=(ClampMin="1",ClampMax="3"))
    float Phase3WindupMultiplier=1.15f;
    /** 3페이즈 완화: 확장 고리·월드브레이커 회전이 진행되는 시간 배율(클수록 느리게 퍼지고 돈다). */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Phase 3",meta=(ClampMin="1",ClampMax="3"))
    float Phase3ActiveSlowdown=1.2f;
    /** 3페이즈 완화: 확장 고리 판정 두께 배율. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Phase 3",meta=(ClampMin="0.3",ClampMax="1"))
    float Phase3RingWidthMultiplier=0.85f;
    /** 3페이즈 완화: 메테오 낙하 간격 배율과 줄일 낙하 횟수(최소 1회는 남김). */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Phase 3",meta=(ClampMin="1",ClampMax="3"))
    float Phase3MeteorIntervalMultiplier=1.2f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Phase 3",meta=(ClampMin="0",ClampMax="5"))
    int32 Phase3MeteorPulseReduction=0;
    /** 3페이즈 완화: 패턴 재사용 대기시간 배율(공격 사이 숨 돌릴 틈). */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Phase 3",meta=(ClampMin="1",ClampMax="3"))
    float Phase3CooldownMultiplier=1.1f;
    /** 동시에 남아 있을 수 있는 피격 이펙트(Cascade) 수. 다단 패턴에서 이펙트가 폭증하는 것을 막는다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Performance",meta=(ClampMin="1",ClampMax="32"))
    int32 MaxConcurrentImpactEffects=6;
    /** 1페이즈 직선 돌격: 예고선을 먼저 깔고(방향·길이 고정) 선딜레이 뒤 그 선을 따라 빠르게 돌진한다. 옆으로 빠지면 피할 수 있다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge")
    bool bPhaseOneCharge=true;
    /** 플레이어가 이 거리 이상 떨어져 있을 때만 돌격을 고른다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge",meta=(ClampMin="0",Units="cm"))
    float ChargeMinDistanceCm=700.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge",meta=(ClampMin="0",Units="cm"))
    float ChargeMaxDistanceCm=2600.f;
    /** 예고 시점의 플레이어 위치보다 더 지나쳐 가는 거리. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge",meta=(ClampMin="0",Units="cm"))
    float ChargeOvershootCm=500.f;
    /** 예고선이 깔린 뒤 실제로 달려 나가기까지의 시간(피할 시간). */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge",meta=(ClampMin="0.2",Units="s"))
    float ChargeWindupSeconds=1.1f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge",meta=(ClampMin="100",Units="cm/s"))
    float ChargeSpeedCmPerSecond=2200.f;
    /** 예고선 반폭이자 판정 반폭. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge",meta=(ClampMin="20",Units="cm"))
    float ChargeHalfWidthCm=160.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge",meta=(ClampMin="0",Units="s"))
    float ChargeRecoverySeconds=0.9f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge",meta=(ClampMin="0",Units="s"))
    float ChargeCooldownSeconds=8.f;
    /** 다른 패턴도 쓸 수 있을 때 돌격을 고를 확률. 다른 패턴이 없으면 항상 돌격한다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge",meta=(ClampMin="0",ClampMax="1"))
    float ChargeChanceWithOtherPatterns=0.4f;
    /** 돌격 피해 = 1페이즈 LineSlam(없으면 Cleave) 패턴 피해 × 이 값. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Charge",meta=(ClampMin="0"))
    float ChargeDamageMultiplier=1.f;
    /** 입구 연출 시작 시 보스가 쓰는 모든 이펙트를 작게 한 번씩 재생해 첫 등장 끊김(로딩·셰이더 준비)을 없앤다. */
    UFUNCTION(BlueprintCallable,Category="Final Boss|Performance")
    void PrewarmEffects();
    /** Enable on encounters controlled by a room entrance sequence. */
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Final Boss|Entrance")
    bool bWaitForRoomReveal=false;
    UFUNCTION(BlueprintPure,Category="Final Boss|Entrance")
    bool IsWaitingForRoomReveal() const { return bWaitForRoomReveal && !bRoomRevealComplete; }
    void CompleteRoomReveal();
    /** 입구 연출이 끝나 활성화되면 왕좌 계단을 걸어 내려온 뒤 전투를 시작한다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Entrance")
    bool bWalkDownOnReveal=true;
    /** 계단 아래 바닥을 찾을 때 앞으로 살펴보는 최대 거리. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Entrance",meta=(ClampMin="200",Units="cm"))
    float DescentMaxDistanceCm=2500.f;
    /** 바닥에 내려선 뒤 더 걸어 나오는 거리. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Entrance",meta=(ClampMin="0",Units="cm"))
    float DescentFloorMarginCm=200.f;
    /** 플레이어 사망·이탈 시 호출: HP·페이즈·외형·위치를 처음 상태로 되돌리고 입구 연출을 다시 기다린다. 처치된 보스는 그대로 둔다. */
    UFUNCTION(BlueprintCallable,Category="Final Boss|Entrance")
    void ResetForRetry();
    UFUNCTION(BlueprintPure,Category="Final Boss|Entrance")
    bool IsDescending() const { return bDescentPending || bDescending; }
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Movement")
    bool bEnablePhaseOneMovement=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Movement",meta=(ClampMin="0.3",ClampMax="3"))
    float CombatStepSeconds=1.3f;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual bool HandleHealthDepleted() override;
    virtual void CompleteCombatDefeat() override;
    virtual void OnCombatHealthChanged(float PreviousHealth,float Health) override;
    virtual bool IsGASDamageProtected() const override { return bTransitioning || IsWaitingForRoomReveal() || IsDescending(); }

private:
    const FFinalBossPhaseDefinition* Phase() const;
    void GatherReadyPatterns(AActor* Target,FName RequestedPattern,TArray<const FFinalBossAttackPattern*>& OutPatterns) const;
    void TickCombatReposition(float DeltaSeconds);
    void BeginDescent();
    void TickDescent(float DeltaSeconds);
    void FinishDescent();
    void StopCombatReposition();
    void ApplyPhaseAppearance();
    void BeginPhaseTransition(int32 NewPhase);
    void TickPhaseTransition();
    void RestoreAwakeningCamera();
    void BeginAwakeningVeil();
    void TickAwakeningVeil(float Progress);
    void ApplyAwakenedAppearance(float Progress);
    void EndAwakeningVeil();
    void DropDefeatedWeapon();
    void StartWindupEffects();
    void StopWindupEffects(bool bImmediate);
    TArray<FMonsterCombatDisplayState> MakeLaneTelegraphs() const;
    FVector GroundEffectLocation(const FVector& Position) const;
    void SpawnImpactEffect(const FVector& Position,const FVector& Direction);
    void SpawnAttackImpactEffects();
    void UpdateActiveEffects();
    UNiagaraComponent* SpawnAbsorption(UNiagaraSystem* System,const FVector& Location,float Radius);
    void ResolveImpact();
    void TickActiveAttack(float DeltaSeconds);
    void FinishFinalAttack();
    bool HasClearPath(AActor* Target,const FVector& From) const;
    bool TargetInLane(const FVector& Point,const FVector& Start,const FVector& Direction,float Length,float HalfWidth) const;
    bool TargetInCurrentArea(AActor* Target) const;
    void ApplyAttackDamage(AActor* Target);
    FMonsterCombatDisplayState MakeTelegraph() const;

    UPROPERTY(Transient) TObjectPtr<UFinalBossPhaseSet> LoadedPhases;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> PhaseMaterials;
    UPROPERTY(VisibleAnywhere,Category="Final Boss") TObjectPtr<UStaticMeshComponent> AwakeningVeil;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> VeilMaterial;
    UPROPERTY(Transient) TObjectPtr<UParticleSystemComponent> AwakeningParticles;
    UPROPERTY(Transient) TObjectPtr<UNiagaraComponent> AwakeningAbsorption;
    UPROPERTY(Transient) TArray<TObjectPtr<UNiagaraComponent>> WindupEffects;
    UPROPERTY(Transient) TArray<TObjectPtr<UNiagaraComponent>> ActiveEffects;
    TArray<TWeakObjectPtr<UNiagaraComponent>> FadingEffects;
    UPROPERTY(Transient) FFinalBossAttackPattern ActiveAttack;
    UPROPERTY(Transient) TObjectPtr<ACameraActor> AwakeningCamera;
    TArray<TWeakObjectPtr<AFinalBossSoulBolt>> LiveBolts;
    TWeakObjectPtr<APlayerController> CinematicController;
    TWeakObjectPtr<AActor> PreviousViewTarget;
    TWeakObjectPtr<AActor> FinalTarget;
    TWeakObjectPtr<AActor> RepositionTarget;
    TMap<FName,double> Cooldowns;
    TArray<FVector> AreaCenters;
    FVector Origin = FVector::ZeroVector;
    FVector Forward = FVector::ForwardVector;
    FVector LastImpactOrigin = FVector::ZeroVector;
    FVector LockedBoltAim = FVector::ZeroVector;
    FVector VeilWorldScale = FVector::OneVector;
    FVector VeilCenter = FVector::ZeroVector;
    FName PreviousPattern;
    double ImpactTime=0,EndTime=0,ActiveStartTime=0,TransitionStartTime=0,TransitionEndTime=0,FlashUntil=0;
    float CurrentRingRadius=0,CurrentSweepAngle=0;
    int32 PhaseIndex=0,WaveIndex=0,ResolvedHits=0,AttackSerial=0;
    int32 SpawnedAttackEffects=0;
    bool bFinalAttackActive=false,bImpactResolved=false,bContinuousActive=false,bFinalAttackHit=false,bTransitioning=false;
    bool bRestartBrainAfterTransition=false,bLockedPlayerInput=false;
    bool bAwakenedAppearanceApplied=false;
    bool bSavedMeshTickOption=false;
    uint8 SavedMeshTickOption=0;
    float VeilCoverage=0;
    bool bVeilStarted=false;
    bool bRoomRevealComplete=false;
    bool bCombatRepositioning=false;
    bool bDescentPending=false;
    bool bEffectsPrewarmed=false;
    bool bPhaseHealthReady=false;
    bool bPhaseHealthAfterInit=false;
    bool bDeathSequence=false;
    bool bDeathSmokeSpawned=false;
    bool bDeathRagdoll=false;
    double DeathSinkStart=0;
    FVector DeathMeshStart=FVector::ZeroVector;
    float DeathSinkDepth=0.f;
    void TickDeathSequence();
    /** 최대 HP(보스 값과 GAS 둘 다)를 해당 페이즈 값으로 바꾼다. 현재 HP는 새 최대값을 넘지 않게만 줄인다. */
    void SetPhaseMaxHealth(int32 Index);
    bool bStraightCharge=false;
    bool bChargeDashing=false;
    float ChargeLengthCm=0.f;
    float ChargeTravelledCm=0.f;
    double NextChargeTime=0;
    float TransitionHealth=-1.f;
    void BeginAwakeningFromPhaseOne();
    const FFinalBossAttackPattern* FindChargeTemplate() const;
    bool CanStraightCharge(AActor* Target) const;
    bool StartStraightCharge(AActor* Target);
    void TickStraightCharge(float DeltaSeconds);
    TArray<TWeakObjectPtr<UParticleSystemComponent>> LiveImpactEffects;
    FTransform SpawnTransform;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> OriginalMesh;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInterface>> OriginalMaterials;
    bool bDescending=false;
    FVector DescentTarget=FVector::ZeroVector;
    double DescentEndTime=0;
    float StepSide=1.0f;
    double CombatStepEndTime=0;
};

