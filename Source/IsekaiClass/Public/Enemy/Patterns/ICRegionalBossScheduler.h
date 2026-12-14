// 지역 보스가 등장할 조건과 시간을 관리합니다.
// 보스 상태를 월드 시간 및 저장 데이터와 비교해 등장 예약을 판단합니다.

#pragma once

#include "CoreMinimal.h"

/** Timing for one regional-boss action, measured in unpaused play seconds. */
struct ISEKAICLASS_API FICRegionalBossSkillTiming
{
    double InitialDelay = 0.0;
    double Cooldown = 0.0;
    double MaximumHPRatio = 1.0;
};

/** Pure encounter timing. This does not select targets, execute abilities or alter the world. */
class ISEKAICLASS_API FICRegionalBossScheduler
{
public:
    static constexpr int32 SkillCount = 4;

    bool Begin(double Now, const TArray<FICRegionalBossSkillTiming>& InSkills);
    void Reset();
    bool IsActive() const { return bActive; }
    int32 Select(double Now, double HPRatio, const TArray<bool>& Eligible) const;
    bool Commit(int32 Index, double Now);
    double ReadyTime(int32 Index) const;

private:
    TArray<FICRegionalBossSkillTiming> Skills;
    TArray<double> ReadyAt;
    int32 LastCommitted = INDEX_NONE;
    bool bActive = false;
};
