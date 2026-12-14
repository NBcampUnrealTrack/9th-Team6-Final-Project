// 플레이어가 보고 있는 대상에 맞는 상호작용 안내를 선택합니다.
// 대상의 종류와 상태를 보고 열기, 대화, 채집처럼 알맞은 문구를 HUD에 제공하는 경로입니다.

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
