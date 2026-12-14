// 퀘스트 제목, 목표와 진행 상태를 UI에 표시할 형태로 정리합니다.
// 같은 퀘스트 데이터가 목록과 추적기에서 일관되게 보이게 합니다.

#pragma once

#include "CoreMinimal.h"

class UICQuestSubsystem;
struct FICQuestObjectiveDefinition;
struct FICQuestState;
struct FICWorldState;

class FICQuestDisplay
{
public:
    static void GetActiveQuestIDs(const FICWorldState& World, TArray<FName>& QuestIDs);
    static FText FormatObjective(const FText& Description, const FICQuestObjectiveDefinition& Objective,
        const FICQuestState& Quest, const FICWorldState& World, const UICQuestSubsystem* Quests);
};
