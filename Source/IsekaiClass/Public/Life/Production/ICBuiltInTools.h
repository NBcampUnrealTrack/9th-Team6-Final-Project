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
