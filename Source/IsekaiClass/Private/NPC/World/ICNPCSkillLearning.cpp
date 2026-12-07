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
