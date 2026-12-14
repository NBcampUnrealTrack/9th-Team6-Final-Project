// 일반 몬스터가 데이터를 바탕으로 공격하고 피격되는 방식을 구현합니다.
// 정의된 행동 패턴과 스킬의 실행 시점, 재사용 정보를 관리합니다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MonsterPatternSet.h"
#include "MonsterCombatDisplayComponent.h"
#include "OrdinaryMonsterCharacter.generated.h"

class UAnimSequenceBase;
class UBehaviorTree;
class AOrdinaryMonsterAIController;

UCLASS(Blueprintable)
class BOSSTEST2_API AOrdinaryMonsterCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AOrdinaryMonsterCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

    UFUNCTION(BlueprintPure, Category="Monster|Debug")
    FMonsterCombatDisplayState GetCombatDisplayState() const;

    bool TryStartAttackPattern(AActor* Target);
    float GetAttackRange() const;
    bool IsAttackPatternActive() const { return bAttackPatternActive; }
    void CancelAttackPattern();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Monster|Combat")
    TObjectPtr<UMonsterPatternSet> PatternSet;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Monster|Combat", meta=(ClampMin="1.0"))
    float MaxHealth = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Monster|Movement", meta=(ClampMin="0.0"))
    float HomeLeashRadius = 2500.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Monster|Combat", meta=(ClampMin="0.0", Units="Centimeters"))
    float BasicAttackRange = 420.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Monster|Combat", meta=(ClampMin="0.0"))
    float BasicAttackDamage = 12.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Monster|Combat", meta=(ClampMin="0.0", Units="Seconds"))
    float BasicAttackCooldown = 1.8f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Monster|Combat", meta=(ClampMin="0.0", Units="Seconds"))
    float BasicAttackWindup = 0.45f;

protected:
    virtual void BeginPlay() override;

private:
    void UpdateLocomotionAnimation();
    void ApplyPatternDamage();
    void FinishAttackPattern();

    UPROPERTY(VisibleAnywhere, Category="Monster|Debug")
    TObjectPtr<UMonsterCombatDisplayComponent> CombatDisplay;

    UPROPERTY()
    TObjectPtr<UAnimSequenceBase> IdleAnimation;

    UPROPERTY()
    TObjectPtr<UAnimSequenceBase> MoveAnimation;

    UPROPERTY()
    TObjectPtr<UAnimSequenceBase> DeathAnimation;

    UPROPERTY()
    TObjectPtr<UAnimSequenceBase> BasicAttackAnimation;

    TMap<FName, double> PatternReadyAtSeconds;
    FMonsterAttackPattern ActivePattern;
    TWeakObjectPtr<AActor> ActiveTarget;
    FTimerHandle DamageTimerHandle;
    float CurrentHealth = 100.0f;
    FVector AttackFacing=FVector::ForwardVector;
    double PatternFinishAtSeconds = 0.0;
    double PatternImpactAtSeconds = 0.0;
    bool bAttackPatternActive = false;
    bool bDead = false;
    bool bDamageResolved = false;
    double DamageFlashUntil = 0.0;
};






