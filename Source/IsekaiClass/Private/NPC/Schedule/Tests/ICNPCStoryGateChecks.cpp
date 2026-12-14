// 스토리 진행 단계에 따라 NPC의 등장과 대화 조건이 바뀌는지 검사합니다.
// 같은 NPC를 서로 다른 퀘스트 상태에서 조회해 결과를 비교합니다.

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "NPC/World/ICNPCStoryGate.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNPCIntroductionGateCheck, "IC.NPC.Story.EndingDiscoveryReunionRoutine",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICNPCIntroductionGateCheck::RunTest(const FString& Parameters)
{
    FICNPCRow NPC;
    NPC.SpawnAfterQuestID = TEXT("QST_ENDING");
    NPC.RoutineUnlockQuestID = TEXT("QST_REUNION_CINEMATIC");
    NPC.InitialAnchorID = TEXT("ANC_RESIDENTIAL_HOME");
    NPC.IntroductionAnchorID = TEXT("ANC_REUNION_WAIT");
    FICWorldState World;
    TestFalse(TEXT("No epilogue NPC before ending"), ICNPCStoryGate::CanSpawn(NPC, World));
    auto& Ending = World.Quests.Add(NPC.SpawnAfterQuestID);
    Ending.bCompleted = true;
    TestTrue(TEXT("Ending permits discovery"), ICNPCStoryGate::CanSpawn(NPC, World));
    TestFalse(TEXT("Ending alone does not start life"), ICNPCStoryGate::CanRunRoutine(NPC, World));
    TestEqual(TEXT("Before reunion they wait at the discovery site"), ICNPCStoryGate::InitialAnchor(NPC, World), NPC.IntroductionAnchorID);
    World.Quests.Add(TEXT("QST_DISCOVER_FRIENDS")).bCompleted = true;
    TestFalse(TEXT("Discovery alone does not start life"), ICNPCStoryGate::CanRunRoutine(NPC, World));
    World.Quests.Add(NPC.RoutineUnlockQuestID).bAccepted = true;
    TestFalse(TEXT("Starting the cinematic is not completion"), ICNPCStoryGate::CanRunRoutine(NPC, World));
    World.Quests.FindChecked(NPC.RoutineUnlockQuestID).bCompleted = true;
    TestTrue(TEXT("Completed reunion unlocks residential routine"), ICNPCStoryGate::CanRunRoutine(NPC, World));
    TestEqual(TEXT("New spawns use the residential home"), ICNPCStoryGate::InitialAnchor(NPC, World), NPC.InitialAnchorID);
    const FICWorldState Restored = World;
    TestTrue(TEXT("Saved completion remains unlocked on load"), ICNPCStoryGate::CanRunRoutine(NPC, Restored));
    NPC = FICNPCRow();
    TestTrue(TEXT("Ordinary residents keep their existing behavior"), ICNPCStoryGate::CanRunRoutine(NPC, FICWorldState()));
    return !HasAnyErrors();
}
#endif
