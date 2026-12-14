// 스토리 진행에 따라 NPC의 등장이나 상호작용 조건을 결정합니다.
// 현재 퀘스트 상태를 확인해 아직 열리지 않은 대화나 등장 경로를 구분합니다.

#pragma once

#include "Data/Rows/NPC/ICNPCRow.h"
#include "World/State/ICWorldStateTypes.h"

/** Read the same saved checkpoints for loaded NPCs, offline routines and stock. */
namespace ICNPCStoryGate
{
    inline bool QuestCompleted(FName QuestID, const TMap<FName, FICQuestState>& Quests)
    {
        if (QuestID.IsNone()) return true;
        const FICQuestState* Quest = Quests.Find(QuestID);
        return Quest && Quest->bCompleted;
    }
    inline bool CanSpawn(const FICNPCRow& NPC, const TMap<FName, FICQuestState>& Quests)
    {
        return QuestCompleted(NPC.SpawnAfterQuestID, Quests);
    }
    inline bool CanRunRoutine(const FICNPCRow& NPC, const TMap<FName, FICQuestState>& Quests)
    {
        return CanSpawn(NPC, Quests) && QuestCompleted(NPC.RoutineUnlockQuestID, Quests);
    }
    inline FName InitialAnchor(const FICNPCRow& NPC, const TMap<FName, FICQuestState>& Quests)
    {
        return !CanRunRoutine(NPC, Quests) && !NPC.IntroductionAnchorID.IsNone()
            ? NPC.IntroductionAnchorID : NPC.InitialAnchorID;
    }
    inline bool CanSpawn(const FICNPCRow& NPC, const FICWorldState& World) { return CanSpawn(NPC, World.Quests); }
    inline bool CanRunRoutine(const FICNPCRow& NPC, const FICWorldState& World) { return CanRunRoutine(NPC, World.Quests); }
    inline FName InitialAnchor(const FICNPCRow& NPC, const FICWorldState& World) { return InitialAnchor(NPC, World.Quests); }
}
