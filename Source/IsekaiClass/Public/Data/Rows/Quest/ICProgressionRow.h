// 레벨이나 성장 단계에서 사용할 조건·수치를 저장합니다.
// 성장 전후의 보상과 능력치를 데이터 기준으로 계산할 때 참조합니다.

#pragma once

#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICProgressionRow.generated.h"

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICProgressionStageDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stage")
    FName StageID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stage")
    FString DescriptionKey;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stage")
    TArray<FICConditionGroup> EntryConditions;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stage")
    TArray<FName> QuestIDs;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stage")
    TArray<FICConditionGroup> CompletionConditions;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stage")
    TArray<FName> NextStageIDs;
};


USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICProgressionRow : public FICDefinitionRow
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Progression")
    FName InitialStageID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Progression")
    TArray<FICProgressionStageDefinition> Stages;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FinalBoss")
    FName FinalBossID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FinalBoss")
    FName EndingQuestID;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FinalBoss")
    TArray<FICConditionGroup> FinalBossUnlockConditions;
};
