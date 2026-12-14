// 체력 변화나 강화 효과처럼 전투 수치를 바꾸는 Unreal 효과를 정의합니다.
// 스탯을 직접 덮어쓰는 대신 정해진 적용 방식으로 변화량을 전달합니다.

#pragma once
#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "ICGameplayEffects.generated.h"

UCLASS()
class ISEKAICLASS_API UICHealthEffect : public UGameplayEffect { GENERATED_BODY() public: UICHealthEffect(); };
UCLASS()
class ISEKAICLASS_API UICManaEffect : public UGameplayEffect { GENERATED_BODY() public: UICManaEffect(); };
UCLASS()
class ISEKAICLASS_API UICSPChangeEffect : public UGameplayEffect { GENERATED_BODY() public: UICSPChangeEffect(); };
UCLASS()
class ISEKAICLASS_API UICStatusGameplayEffect : public UGameplayEffect { GENERATED_BODY() public: UICStatusGameplayEffect(); };
UCLASS()
class ISEKAICLASS_API UICSkillCooldownEffect : public UGameplayEffect { GENERATED_BODY() public: UICSkillCooldownEffect(); };
