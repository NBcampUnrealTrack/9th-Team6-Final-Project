#pragma once

#include "CoreMinimal.h"

// 초기 R01의 열한 가지 BP 중 일곱 종류가 다른 지역으로 옮겨졌습니다.
// 같은 BP를 쓰는 현행 행을 연결하며, 이미 지역별 ID를 가진 배치는 그대로 둡니다.
namespace ICMonsterLayout
{
inline FName ActiveID(FName Preset)
{
    static const TMap<FName, FName> Moved = {
        {TEXT("MON_R01_004"), TEXT("MON_R07_002")}, {TEXT("MON_R01_005"), TEXT("MON_R07_003")},
        {TEXT("MON_R01_006"), TEXT("MON_R08_001")}, {TEXT("MON_R01_007"), TEXT("MON_R05_001")},
        {TEXT("MON_R01_008"), TEXT("MON_R02_001")}, {TEXT("MON_R01_009"), TEXT("MON_R02_002")},
        {TEXT("MON_R01_010"), TEXT("MON_R02_003")}
    };
    const FName* Replacement = Moved.Find(Preset);
    return Replacement ? *Replacement : Preset;
}
}
