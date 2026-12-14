// 호감도나 동료 상태에 따라 플레이어가 NPC 스킬을 얻는 조건을 처리합니다.
// 요구 조건을 충족했을 때 획득한 스킬을 저장 상태에 기록합니다.

#include "NPC/World/ICNPCSkillLearning.h"
#include "NPC/World/ICNPCStoryGate.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"

bool ICNPCSkillLearning::Apply(FICWorldState& World, UICDefinitionSubsystem* Definitions)
{
    auto* Player=World.Characters.Find(UICWorldStateSubsystem::PlayerId());
    if(!Player || !Definitions)return false;
    const int32 Before=Player->UnlockedSkillIDs.Num();FICDefinitionResult Result;
    for(const auto& Pair:World.Characters)
    {
        if(Pair.Value.Kind!=EICCharacterKind::Recruitable)continue;
        const auto* NPC=Definitions->Find<FICNPCRow>(Pair.Key,Result);
        if(!NPC || NPC->bDeprecated || !ICNPCStoryGate::CanRunRoutine(*NPC,World))continue;
        const auto* Combat=Definitions->Find<FICRecruitCombatRow>(NPC->RecruitCombatID,Result);
        const auto* Skill=Combat?Definitions->Find<FICSkillRow>(Combat->UniqueSkillID,Result):nullptr;
        if(Skill && !Skill->bDeprecated && Skill->OwnerType==EICSkillOwner::RecruitUnique
            && Skill->NPCID==Pair.Key && Pair.Value.Affinity>=Skill->LearnAffinity)
            Player->UnlockedSkillIDs.Add(Skill->ID);
    }
    return Player->UnlockedSkillIDs.Num()!=Before;
}
