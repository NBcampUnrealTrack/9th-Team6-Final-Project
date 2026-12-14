// 플레이 도중 현재 추적 중인 퀘스트 목표를 화면 한쪽에 표시합니다.
// 목표나 진행률이 바뀌면 UI의 문구와 숫자를 갱신합니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICQuestTrackerWidget.generated.h"

class UBorder;
class UTextBlock;

UCLASS(Blueprintable)
class ISEKAICLASS_API UICQuestTrackerWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

private:
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UTextBlock> QuestText;
    UPROPERTY(meta=(BindWidgetOptional))
    TObjectPtr<UTextBlock> QuestHeading;
    UPROPERTY(meta=(BindWidgetOptional))
    TObjectPtr<UBorder> QuestTitlePlate;
    UPROPERTY(meta=(BindWidgetOptional))
    TObjectPtr<UBorder> QuestObjectiveWash;
    UPROPERTY(meta=(BindWidgetOptional))
    TObjectPtr<UBorder> QuestAdditionalWash;
    UPROPERTY(meta=(BindWidgetOptional))
    TObjectPtr<UTextBlock> QuestAdditionalText;

    UFUNCTION()
    void RefreshQuests();
};
