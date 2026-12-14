// 체력 변화나 강화 효과처럼 전투 수치를 바꾸는 Unreal 효과를 정의합니다.
// 스탯을 직접 덮어쓰는 대신 정해진 적용 방식으로 변화량을 전달합니다.

#include "Combat/GAS/Effects/ICGameplayEffects.h"
#include "Combat/GAS/Attributes/ICAttributeSets.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "Debug/ICLog.h"

namespace
{
    void AddAmountModifier(UGameplayEffect& Effect, FGameplayAttribute Attribute)
    {
        IC_TRACE_FUNCTION();
        Effect.DurationPolicy = EGameplayEffectDurationType::Instant;
        FGameplayModifierInfo Modifier;
        Modifier.Attribute = Attribute;
        Modifier.ModifierOp = EGameplayModOp::Additive;
        FSetByCallerFloat Amount; Amount.DataTag = ICTags::DataAmount;
        Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Amount);
        Effect.Modifiers.Add(Modifier);
    }
}
UICHealthEffect::UICHealthEffect() { IC_TRACE_FUNCTION(); AddAmountModifier(*this, UICCombatAttributeSet::GetHealthAttribute()); }
UICManaEffect::UICManaEffect() { IC_TRACE_FUNCTION(); AddAmountModifier(*this, UICCombatAttributeSet::GetManaAttribute()); }
UICSPChangeEffect::UICSPChangeEffect() { IC_TRACE_FUNCTION(); AddAmountModifier(*this, UICSurvivalAttributeSet::GetSPAttribute()); }
UICStatusGameplayEffect::UICStatusGameplayEffect() { IC_TRACE_FUNCTION(); DurationPolicy = EGameplayEffectDurationType::Infinite; }
UICSkillCooldownEffect::UICSkillCooldownEffect() { DurationPolicy = EGameplayEffectDurationType::HasDuration; DurationMagnitude = FGameplayEffectModifierMagnitude(1.f); }
