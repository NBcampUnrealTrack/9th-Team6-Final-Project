// 플레이 도중 현재 추적 중인 퀘스트 목표를 화면 한쪽에 표시합니다.
// 목표나 진행률이 바뀌면 UI의 문구와 숫자를 갱신합니다.

#include "UI/Quest/ICQuestTrackerWidget.h"
#include "UI/Framework/ICText.h"

#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICTextLibrary.h"
#include "Quest/ICQuestSubsystem.h"
#include "UI/Quest/ICQuestDisplay.h"
#include "World/State/ICWorldStateSubsystem.h"

void UICQuestTrackerWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (IsDesignTime() || !GetGameInstance()) return;

    if (UICWorldStateSubsystem* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>())
    {
        State->OnInventoryChanged.AddUniqueDynamic(this, &ThisClass::RefreshQuests);
        State->OnWorldRestored.AddUniqueDynamic(this, &ThisClass::RefreshQuests);
    }
    RefreshQuests();
}

void UICQuestTrackerWidget::NativeDestruct()
{
    if (UICWorldStateSubsystem* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr)
    {
        State->OnInventoryChanged.RemoveDynamic(this, &ThisClass::RefreshQuests);
        State->OnWorldRestored.RemoveDynamic(this, &ThisClass::RefreshQuests);
    }
    Super::NativeDestruct();
}

void UICQuestTrackerWidget::RefreshQuests()
{
    if (!GetGameInstance() || !QuestText) return;
    UICWorldStateSubsystem* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    UICDefinitionSubsystem* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    UICQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<UICQuestSubsystem>();
    if (!State || !Definitions || !Quests)
    {
        SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    const FICWorldState Snapshot = State->ExportState();
    TArray<FName> QuestIDs;
    FICQuestDisplay::GetActiveQuestIDs(Snapshot, QuestIDs);

    FText Title;
    TArray<FText> Lines;
    if (UICQuestSubsystem::IsVillageLoanBlockingStory(Snapshot))
        Lines.Add(ICText::Get(TEXT("VillageLoanStoryBlocked")));
    for (const FName QuestID : QuestIDs)
    {
        FICQuestRow Definition;
        if (!Definitions->GetQuest(QuestID, Definition).bSuccess)
        {
            continue;
        }

        const FICTextLookupResult Name = UICTextLibrary::ResolveQuestText(Definition.NameKey);
        const FICQuestState& Quest = Snapshot.Quests.FindChecked(QuestID);
        if (Name.bSuccess) Title = Name.Text;
        for (const FICQuestObjectiveGroup& Group : Definition.ObjectiveGroups)
        {
            for (const FICQuestObjectiveDefinition& Objective : Group.Objectives)
            {
                const FICTextLookupResult Description = UICTextLibrary::ResolveQuestText(Objective.DescriptionKey);
                if (Description.bSuccess)
                {
                    Lines.Add(FICQuestDisplay::FormatObjective(Description.Text, Objective, Quest, Snapshot, Quests));
                }
            }
        }
    }

    if (QuestHeading) QuestHeading->SetText(Title);
    else if (!Title.IsEmpty()) Lines.Insert(Title, 0);
    constexpr int32 MaxHUDLines = 2;
    if (Lines.Num() > MaxHUDLines)
    {
        const int32 Hidden = Lines.Num() - (MaxHUDLines - 1);
        Lines.SetNum(MaxHUDLines - 1);
        Lines.Add(FText::Format(NSLOCTEXT("ICQuest", "HUDMoreLines", "… 외 {0}개 항목"), FText::AsNumber(Hidden)));
    }

    if (QuestAdditionalWash && QuestAdditionalText)
    {
        const bool bHasAdditionalLine = Lines.IsValidIndex(1);
        QuestText->SetText(Lines.IsEmpty() ? FText::GetEmpty() : Lines[0]);
        QuestAdditionalText->SetText(bHasAdditionalLine ? Lines[1] : FText::GetEmpty());
        QuestAdditionalWash->SetVisibility(bHasAdditionalLine ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    }
    else
    {
        QuestText->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
    }
    if (QuestTitlePlate)
        QuestTitlePlate->SetVisibility(Title.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
    if (QuestObjectiveWash)
        QuestObjectiveWash->SetVisibility(Lines.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
    SetVisibility(Title.IsEmpty() && Lines.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}
