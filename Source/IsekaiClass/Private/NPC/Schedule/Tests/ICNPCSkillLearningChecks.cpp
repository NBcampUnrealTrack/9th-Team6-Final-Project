// NPC의 스킬 학습 조건과 지급 결과를 확인하는 자동 테스트입니다.
// 호감도나 진행 조건을 바꿔서 배울 수 있는지 비교합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "NPC/World/ICNPCSkillLearning.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNPCSkillLearningCheck,"IC.NPC.SkillLearning.AffinityAndStoryGate",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICNPCSkillLearningCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();auto* Catalog=NewObject<UICDefinitionCatalog>(GI);
    auto Add=[&]<class T>(EICDefinitionType Kind,const T& Row)
    {
        auto* Table=NewObject<UDataTable>(GI);Table->RowStruct=T::StaticStruct();Table->AddRow(Row.ID,Row);
        FICDefinitionBinding Binding;Binding.Type=Kind;Binding.RowStruct=T::StaticStruct();Binding.Table=Table;Catalog->Tables.Add(Binding);
    };
    FICNPCRow NPC;NPC.ID=TEXT("NPC_R05_222");NPC.RecruitCombatID=TEXT("RCB_TEST_LEARNING");NPC.RoutineUnlockQuestID=TEXT("QST_TEST_REUNION");
    FICRecruitCombatRow Combat;Combat.ID=NPC.RecruitCombatID;Combat.NPCID=NPC.ID;Combat.UniqueSkillID=TEXT("SKL_TEST_MENTOR");
    FICSkillRow Skill;Skill.ID=Combat.UniqueSkillID;Skill.OwnerType=EICSkillOwner::RecruitUnique;Skill.NPCID=NPC.ID;Skill.LearnAffinity=200;
    Add(EICDefinitionType::NPC,NPC);Add(EICDefinitionType::RecruitCombat,Combat);Add(EICDefinitionType::Skill,Skill);Definitions->ConfigureCatalog(Catalog);
    FICWorldState State;FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;State.Characters.Add(Player.CharacterId,Player);
    FICCharacterState Mentor;Mentor.CharacterId=NPC.ID;Mentor.Kind=EICCharacterKind::Recruitable;Mentor.Affinity=200;State.Characters.Add(Mentor.CharacterId,Mentor);
    TestFalse(TEXT("Discovery/cinematic gate precedes affinity learning"),ICNPCSkillLearning::Apply(State,Definitions));
    State.Quests.Add(NPC.RoutineUnlockQuestID).bCompleted=true;
    State.Characters.FindChecked(NPC.ID).Affinity=199;
    TestFalse(TEXT("199 does not satisfy 200"),ICNPCSkillLearning::Apply(State,Definitions));
    State.Characters.FindChecked(NPC.ID).Affinity=200;
    TestTrue(TEXT("Exact affinity threshold learns one skill"),ICNPCSkillLearning::Apply(State,Definitions));
    TestEqual(TEXT("Exactly the mentor skill"),State.Characters.FindChecked(Player.CharacterId).UnlockedSkillIDs.Num(),1);
    TestFalse(TEXT("Repeated reward/load does not duplicate"),ICNPCSkillLearning::Apply(State,Definitions));
    State.Characters.FindChecked(NPC.ID).Affinity=0;
    ICNPCSkillLearning::Apply(State,Definitions);
    TestTrue(TEXT("Already learned skill is permanent"),State.Characters.FindChecked(Player.CharacterId).UnlockedSkillIDs.Contains(Skill.ID));
    GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return !HasAnyErrors();
}
#endif
