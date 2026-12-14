// 퀘스트 제목, 목표와 진행 상태를 UI에 표시할 형태로 정리합니다.
// 같은 퀘스트 데이터가 목록과 추적기에서 일관되게 보이게 합니다.

#include "UI/Quest/ICQuestDisplay.h"
#include "UI/Framework/ICText.h"

#include "Quest/ICQuestSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"

void FICQuestDisplay::GetActiveQuestIDs(const FICWorldState& World, TArray<FName>& QuestIDs)
{
    QuestIDs.Reset();
    const FName Tracked = UICQuestSubsystem::GetTrackedQuestID(World);
    if (!Tracked.IsNone()) QuestIDs.Add(Tracked);
}

FText FICQuestDisplay::FormatObjective(const FText& Description, const FICQuestObjectiveDefinition& Objective,
    const FICQuestState& Quest, const FICWorldState& World, const UICQuestSubsystem* Quests)
{
    int32 CurrentCount = 0;
    if (!Quests || !Quests->GetObjectiveProgress(Objective, Quest, World, CurrentCount))
    {
        return Description;
    }

    return FText::Format(ICText::Get(TEXT("Native_516e57ce9608")),
        Description, FText::AsNumber(CurrentCount), FText::AsNumber(Objective.RequiredCount));
}
