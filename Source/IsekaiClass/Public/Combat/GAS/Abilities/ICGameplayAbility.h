// Unreal의 전투 능력과 이 프로젝트의 스킬 실행 규칙을 연결합니다.
// 능력을 시작하고 종료하는 시점에 프로젝트 전투 컴포넌트와 상태를 주고받습니다.

#pragma once
#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "ICGameplayAbility.generated.h"

class UAbilityTask_WaitGameplayEvent;

UCLASS()
class ISEKAICLASS_API UICGameplayAbility : public UGameplayAbility
{
    GENERATED_BODY()
public:
    UICGameplayAbility();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
    void Finish(bool Cancelled);
private:
    UPROPERTY(Transient) TObjectPtr<UAbilityTask_WaitGameplayEvent> CombatEventTask;
    UFUNCTION() void OnCombatGameplayEvent(FGameplayEventData Payload);
};

UCLASS()
class ISEKAICLASS_API UICSkillGameplayAbility : public UICGameplayAbility
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="IC|Skill") FName SkillID;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="IC|Skill") FGameplayTag CooldownTag;
    virtual const FGameplayTagContainer* GetCooldownTags() const override;
private:
    mutable FGameplayTagContainer CachedCooldownTags;
};
