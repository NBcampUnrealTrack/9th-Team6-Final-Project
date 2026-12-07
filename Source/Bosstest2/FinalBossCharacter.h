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
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Movement")
    bool bEnablePhaseOneMovement=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Final Boss|Movement",meta=(ClampMin="0.3",ClampMax="3"))
    float CombatStepSeconds=1.3f;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual bool HandleHealthDepleted() override;
    virtual void OnCombatHealthChanged(float PreviousHealth,float Health) override;
    virtual bool IsGASDamageProtected() const override { return bTransitioning; }

private:
    const FFinalBossPhaseDefinition* Phase() const;
    void GatherReadyPatterns(AActor* Target,FName RequestedPattern,TArray<const FFinalBossAttackPattern*>& OutPatterns) const;
    void TickCombatReposition(float DeltaSeconds);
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
    bool bCombatRepositioning=false;
    float StepSide=1.0f;
    double CombatStepEndTime=0;
};

