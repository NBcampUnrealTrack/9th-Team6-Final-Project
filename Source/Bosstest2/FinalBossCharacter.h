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
    /** 1→2페이즈 전환 기준 HP(절대값). 0 이하이면 페이즈 에셋의 EnterHealthFraction 비율을 쓴다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss",meta=(ClampMin="0"))
    float PhaseTwoEnterHealth=300.f;
    /** 근접 패턴(Cleave·LineSlam·Quake·Worldbreaker)의 선딜레이에 더하는 시간. 예고 표시와 공격 모션도 같이 늘어난다. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Combat",meta=(ClampMin="0",ClampMax="3",Units="s"))
    float MeleeWindupExtraSeconds=0.6f;
    static bool IsMeleeExecution(EFinalBossExecution Execution);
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
    FTransform SpawnTransform;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> OriginalMesh;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInterface>> OriginalMaterials;
    bool bDescending=false;
    FVector DescentTarget=FVector::ZeroVector;
    double DescentEndTime=0;
    float StepSide=1.0f;
    double CombatStepEndTime=0;
};

