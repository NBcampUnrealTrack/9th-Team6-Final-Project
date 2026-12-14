// 낚시가 성공했을 때 잡힌 물고기와 보상 상태를 처리합니다.
// 현재 수역에서 선택된 결과를 실제 획득 기록과 연결합니다.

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
