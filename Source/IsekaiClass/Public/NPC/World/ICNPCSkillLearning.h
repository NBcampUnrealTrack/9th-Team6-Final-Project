// 호감도나 동료 상태에 따라 플레이어가 NPC 스킬을 얻는 조건을 처리합니다.
// 요구 조건을 충족했을 때 획득한 스킬을 저장 상태에 기록합니다.

#pragma once
#include "CoreMinimal.h"
struct FICWorldState;
class UICDefinitionSubsystem;

namespace ICNPCSkillLearning
{
    /** Shared by gifts, quest rewards, loaded saves, and direct affinity updates. */
    ISEKAICLASS_API bool Apply(FICWorldState& World, UICDefinitionSubsystem* Definitions);
}
