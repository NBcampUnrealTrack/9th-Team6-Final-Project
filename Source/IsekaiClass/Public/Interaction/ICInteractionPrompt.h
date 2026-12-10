#pragma once

#include "CoreMinimal.h"

class AActor;
class AICPlayerController;

struct FICInteractionPrompt
{
    FText Label;
    bool bAllowsInput = true;
    bool bSelected = false;
    FText KeyOverride;
    bool bCompact = false;
};

namespace ICInteractionPrompt
{
    FICInteractionPrompt Describe(const AActor& Actor, const AICPlayerController& Player);
}
