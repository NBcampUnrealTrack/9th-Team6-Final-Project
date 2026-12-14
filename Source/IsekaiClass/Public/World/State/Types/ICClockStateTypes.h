// 게임 속 날짜와 시간 진행을 저장하는 형식입니다.
// 게임을 다시 열어도 NPC 일정과 생활 작업이 올바른 시각에 이어지게 합니다.

#pragma once
#include "CoreMinimal.h"
#include "Debug/ICLog.h"
#include "ICClockStateTypes.generated.h"

USTRUCT(BlueprintType)
struct FICClockState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, SaveGame) double GameMinute = 480;
    UPROPERTY(BlueprintReadOnly, SaveGame) double PlaySecond = 0;
    bool IsValid() const { IC_TRACE_FUNCTION(); return FMath::IsFinite(GameMinute) && GameMinute >= 0 && FMath::IsFinite(PlaySecond) && PlaySecond >= 0; }
};
