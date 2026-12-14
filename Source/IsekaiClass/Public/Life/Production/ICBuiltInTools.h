// 생활 도구를 게임 코드에서 찾는 데 쓰는 공통 경로와 설정을 제공합니다.
// 작업의 도구가 필요할 때 관련 에셋을 일정한 기준으로 선택하게 합니다.

#pragma once
#include "CoreMinimal.h"

/** Life-action props are permanent capabilities, never inventory/crafting items. */
namespace ICBuiltInTools
{
inline bool IsTool(FName ID)
{
    return ID==TEXT("ITM_NEW_AXE")||ID==TEXT("ITM_NEW_PICKAXE")||ID==TEXT("ITM_R01_FISH_ROD");
}
}
