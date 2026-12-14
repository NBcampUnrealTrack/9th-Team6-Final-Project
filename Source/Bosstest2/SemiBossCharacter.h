// 중간 보스의 공격 실행, 피격과 전투 연출을 담당합니다.
// 패턴별 실행 상태와 재사용 시간 등을 저장해 다음 행동과 연결합니다.

#pragma once

#include "CoreMinimal.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "MonsterPatternSet.h"
#include "MonsterCombatDisplayComponent.h"
#include "SemiBossCharacter.generated.h"

class UAnimSequenceBase;

UCLASS(Blueprintable)
class BOSSTEST2_API ASemiBossCharacter : public AICEnemyBase
{
    GENERATED_BODY()
public:
    ASemiBossCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

    UFUNCTION(BlueprintCallable, Category="Semi Boss|Combat")
    virtual bool TryStartAttackPattern(AActor* Target, FName RequestedPattern = NAME_None);
    UFUNCTION(BlueprintCallable, Category="Semi Boss|Combat")
    virtual void CancelAttackPattern();
    UFUNCTION(BlueprintPure, Category="Semi Boss|Combat")
    virtual bool IsAttackPatternActive() const { return bAttackActive; }
    UFUNCTION(BlueprintPure, Category="Semi Boss|Combat")
    bool IsDead() const { return bDead; }
    UFUNCTION(BlueprintPure, Category="Semi Boss|Combat")
    float GetCurrentHealth() const { return CurrentHealth; }
    UFUNCTION(BlueprintPure, Category="Semi Boss|Debug")
    virtual FMonsterCombatDisplayState GetCombatDisplayState() const;
    UFUNCTION(BlueprintPure, Category="Semi Boss|Debug")
    virtual bool WasLastAttackHit() const { return bLastAttackHit; }

    FVector GetHomeLocation() const { return HomeLocation; }
    void SetHomeLocation(const FVector& Location) { HomeLocation=Location; }
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Semi Boss|Combat")
    TSoftObjectPtr<UMonsterPatternSet> PatternSetAsset;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Semi Boss|Combat", meta=(ClampMin="1"))
    float MaxHealth = 600.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Semi Boss|AI")
    float AggroRadius = 2400.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Semi Boss|AI")
    float HomeLeashRadius = 3200.0f;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Semi Boss|Debug")
    TObjectPtr<UMonsterCombatDisplayComponent> CombatDisplay;
protected:
    virtual void PostInitializeComponents() override;
    virtual void BeginPlay() override;
    void PlaySequence(UAnimSequenceBase* Animation, bool bLoop, float PlayRate = 1.0f,bool bHoldLastFrame=false);
    void UpdateLocomotion();
    virtual bool HandleHealthDepleted() { return false; }
    virtual void OnCombatHealthChanged(float PreviousHealth,float Health);
    virtual bool IsGASDamageProtected() const { return false; }
    void RestoreHealthForPhase(float Health);
    virtual void CompleteCombatDefeat();
    bool DealCombatDamage(AActor* Target,float Amount);
    UFUNCTION() void CombatStateChanged();
    bool bSyncingCombatHealth=false;
    bool bBossProtectionApplied=false;
public:
    virtual void HandleZeroHP() override;
    void RefreshGASProtection();
protected:
    /** 공용 몬스터 초기화 감지·보스 메시 크기 유지. 자식 클래스가 Tick을 직접 구현해도 반드시 호출해야 한다. */
    void TickEnemySync(bool bFullSync=true);
    UPROPERTY() TObjectPtr<UAnimSequenceBase> IdleAnimation;
    UPROPERTY() TObjectPtr<UAnimSequenceBase> DeathAnimation;
    UPROPERTY() TObjectPtr<UAnimSequenceBase> MoveAnimation;
private:
    /** AICEnemyBase::InitializeEnemy is not virtual; re-apply boss presentation once DT initialization has run. */
    void SyncAfterEnemyInitialized();
    void ResolveInstantAttack();
    void UpdateCharge(float DeltaSeconds);
    void ApplyHitToTarget();
    void EnterRecovery();
    bool HasClearDamagePath(AActor* Target, const FVector& From) const;
    bool IsTargetInsideStrike(const FVector& Point) const;

    UPROPERTY(Transient) TObjectPtr<UMonsterPatternSet> LoadedPatterns;
    UPROPERTY(Transient) FMonsterAttackPattern ActivePattern;
    TWeakObjectPtr<AActor> ActiveTarget;
    TMap<FName,double> ReadyAt;
    FName LastPatternId;
    FVector HomeLocation;
    FVector AttackOrigin;
    FVector AttackForward;
    FVector ChargeEnd;
    double ImpactAt = 0.0;
    double FinishAt = 0.0;
    double DamageFlashUntil = 0.0;
    float CurrentHealth = 600.0f;
    float ChargeTravelled = 0.0f;
    float ChargeLength = 0.0f;
    bool bAttackActive = false;
    bool bDamageResolved = false;
    bool bChargeActive = false;
    bool bRecovery = false;
    bool bLastAttackHit = false;
    bool bDead = false;
    bool bEnemySyncDone = false;
    FTransform AuthoredMeshTransform;
};
