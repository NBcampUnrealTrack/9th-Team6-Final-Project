#pragma once

#include "Data/Rows/Common/ICDefinitionTypes.h"

struct FICFishingCatch
{
    FName FishID;
    FICItemAmount Reward;
    FGuid Receipt;
};
