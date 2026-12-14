// 지역 보스가 등장할 조건과 시간을 관리합니다.
// 보스 상태를 월드 시간 및 저장 데이터와 비교해 등장 예약을 판단합니다.

#include "Enemy/Patterns/ICRegionalBossScheduler.h"

bool FICRegionalBossScheduler::Begin(double Now, const TArray<FICRegionalBossSkillTiming>& InSkills)
{
    Reset();
    if (!FMath::IsFinite(Now) || InSkills.Num() != SkillCount) return false;
    for (const auto& Skill : InSkills)
        if (!FMath::IsFinite(Skill.InitialDelay) || Skill.InitialDelay < 0 ||
            !FMath::IsFinite(Skill.Cooldown) || Skill.Cooldown < 0 ||
            !FMath::IsFinite(Skill.MaximumHPRatio) || Skill.MaximumHPRatio < 0 || Skill.MaximumHPRatio > 1)
            return false;
    Skills = InSkills;
    for (const auto& Skill : Skills) ReadyAt.Add(Now + Skill.InitialDelay);
    bActive = true;
    return true;
}

void FICRegionalBossScheduler::Reset()
{
    Skills.Reset();
    ReadyAt.Reset();
    LastCommitted = INDEX_NONE;
    bActive = false;
}

int32 FICRegionalBossScheduler::Select(double Now, double HPRatio, const TArray<bool>& Eligible) const
{
    if (!bActive || !FMath::IsFinite(Now) || !FMath::IsFinite(HPRatio) || Eligible.Num() != SkillCount)
        return INDEX_NONE;
    // Atlas priority is skill 4, 2, 1, 3. Repeat only if no other skill qualifies.
    constexpr int32 Priority[] = {3, 1, 0, 2};
    int32 Repeat = INDEX_NONE;
    for (const int32 Index : Priority)
    {
        if (!Eligible[Index] || HPRatio > Skills[Index].MaximumHPRatio || Now < ReadyAt[Index]) continue;
        if (Index != LastCommitted) return Index;
        Repeat = Index;
    }
    return Repeat;
}

bool FICRegionalBossScheduler::Commit(int32 Index, double Now)
{
    if (!bActive || !Skills.IsValidIndex(Index) || !FMath::IsFinite(Now) || Now < ReadyAt[Index]) return false;
    ReadyAt[Index] = Now + Skills[Index].Cooldown;
    LastCommitted = Index;
    return true;
}

double FICRegionalBossScheduler::ReadyTime(int32 Index) const
{
    return ReadyAt.IsValidIndex(Index) ? ReadyAt[Index] : -1.0;
}
