#pragma once
#include "CoreMinimal.h"
struct FICWorldState;
class UICDefinitionSubsystem;

namespace ICNPCSkillLearning
{
    /** Shared by gifts, quest rewards, loaded saves, and direct affinity updates. */
    ISEKAICLASS_API bool Apply(FICWorldState& World, UICDefinitionSubsystem* Definitions);
}
