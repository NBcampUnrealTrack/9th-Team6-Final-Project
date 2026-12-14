// 스킬의 설정된 타격 시간과 실제 애니메이션 알림이 맞는지 검사합니다.
// 타이밍 오류로 공격 연출과 판정이 어긋나는 문제를 찾는 자동 테스트입니다.

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Data/Rows/Combat/ICSkillRows.h"
#include "Data/Rows/NPC/ICServiceRow.h"
#include "Data/Validation/ICDefinitionLibrary.h"
#include "Engine/DataTable.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICSkillTimingValidationCheck, "IC.Campaign.SkillTimingValidation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICSkillTimingValidationCheck::RunTest(const FString&)
{
    auto* Table = NewObject<UDataTable>();
    Table->RowStruct = FICSkillRow::StaticStruct();
    FICSkillRow Skill;
    Skill.ID = TEXT("SKL_TIMING_CHECK");
    Skill.CastPlaySeconds = .2;
    Skill.FirstEffectOffsetPlaySeconds = .2;
    Skill.RecoveryPlaySeconds = .1;
    Skill.bUseDataTableTiming = true;
    FICSkillHitDefinition Hit;
    Hit.StartOffsetPlaySeconds = .2;
    Hit.RepeatCount = 3;
    Hit.RepeatIntervalPlaySeconds = .3;
    Skill.Hits.Add(Hit);
    auto HasTimingIssue = [&]()
    {
        Table->AddRow(Skill.ID, Skill);
        FICDefinitionTable Binding;
        Binding.Type = EICDefinitionType::Skill;
        Binding.Table = Table;
        return UICDefinitionLibrary::GetValidationIssues({Binding}, false).ContainsByPredicate(
            [](const FICDefinitionIssue& Issue) { return Issue.Field == TEXT("Hits[0].StartOffsetPlaySeconds"); });
    };
    TestFalse(TEXT("Data timing allows repeated contacts after initial cast"), HasTimingIssue());
    Skill.bUseDataTableTiming = false;
    TestTrue(TEXT("Notify timing still rejects contacts outside its fixed duration"), HasTimingIssue());
    Skill.bUseDataTableTiming = true;
    Skill.Hits[0].StartOffsetPlaySeconds = .1;
    TestTrue(TEXT("Contacts before cost commit remain invalid"), HasTimingIssue());
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICServiceScheduleValidationCheck, "IC.NPC.Service.ScheduleValidation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICServiceScheduleValidationCheck::RunTest(const FString&)
{
    auto* Table = NewObject<UDataTable>();
    Table->RowStruct = FICServiceRow::StaticStruct();
    FICServiceRow Service;
    Service.ID = TEXT("SRV_SCHEDULE_CHECK");
    Service.bRequireWorkSchedule = false;
    auto HasWorkplaceIssue = [&]()
    {
        Table->AddRow(Service.ID, Service);
        FICDefinitionTable Binding;
        Binding.Type = EICDefinitionType::Service;
        Binding.Table = Table;
        return UICDefinitionLibrary::GetValidationIssues({Binding}, true).ContainsByPredicate(
            [](const FICDefinitionIssue& Issue) { return Issue.Field == TEXT("WorkAnchorID") || Issue.Field == TEXT("OpeningHours"); });
    };
    TestFalse(TEXT("Unscheduled services do not require a fixed workplace"), HasWorkplaceIssue());
    Service.bRequireWorkSchedule = true;
    TestTrue(TEXT("Scheduled services still require workplace and opening hours"), HasWorkplaceIssue());
    return !HasAnyErrors();
}
#endif
