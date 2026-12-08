#pragma once

#include "Data/Rows/Common/ICDefinitionTypes.h"

struct FICFishingCatch
{
    FName FishID;
    FICItemAmount Reward;
    FGuid Receipt;
    int32 Grade = 0;
    FName WaterID;
    double SelectedAtGameMinute = 0;
    bool bPerfect = false;
};
