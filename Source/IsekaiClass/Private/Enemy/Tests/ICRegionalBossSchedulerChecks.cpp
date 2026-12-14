// 지역 보스가 설정된 조건에서 맞는 시간에 등장하는지 검증합니다.
// 월드 시간을 진행시켜 일정이 충족되거나 되돌아왔을 때의 상태를 확인합니다.

#include "Enemy/Patterns/ICRegionalBossScheduler.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICRegionalBossSchedulerCheck,
    "IC.Enemy.RegionalBoss.Timing", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICRegionalBossSchedulerCheck::RunTest(const FString&)
{
    FICRegionalBossScheduler Scheduler;
    const TArray<FICRegionalBossSkillTiming> Skills = {{10,14,1}, {20,23,1}, {30,33,1}, {25,36,.7}};
    const TArray<bool> All = {true, true, true, true};
    TestTrue(TEXT("Encounter starts"), Scheduler.Begin(100, Skills));
    TestEqual(TEXT("No opening skill before initial delay"), Scheduler.Select(109.9, 1, All), INDEX_NONE);
    TestEqual(TEXT("First skill opens after ten seconds"), Scheduler.Select(110, 1, All), 0);
    TestTrue(TEXT("Successful use starts its own cooldown"), Scheduler.Commit(0, 110));
    TestEqual(TEXT("Independent second skill becomes ready"), Scheduler.Select(120, 1, All), 1);
    TestTrue(TEXT("Second skill committed"), Scheduler.Commit(1, 120));
    TestEqual(TEXT("Phase-gated fourth skill is unavailable at full HP"), Scheduler.Select(125, 1, All), 0);
    TestEqual(TEXT("Fourth skill has priority below the threshold"), Scheduler.Select(125, .7, All), 3);
    TestTrue(TEXT("Fourth skill committed"), Scheduler.Commit(3, 125));
    TestEqual(TEXT("Phase changes do not reset cooldown"), Scheduler.ReadyTime(3), 161.0);
    TestEqual(TEXT("Other eligible skills precede the previous skill"), Scheduler.Select(160, .3, All), 1);
    Scheduler.Reset();
    TestEqual(TEXT("No selection outside combat"), Scheduler.Select(999, .3, All), INDEX_NONE);
    TestTrue(TEXT("A new encounter resets initial delays"), Scheduler.Begin(200, Skills));
    TestEqual(TEXT("Initial delay is relative to the new encounter"), Scheduler.ReadyTime(0), 210.0);
    TestFalse(TEXT("Incomplete profile is rejected"), Scheduler.Begin(0, {{1,2,1}}));
    return true;
}
#endif
