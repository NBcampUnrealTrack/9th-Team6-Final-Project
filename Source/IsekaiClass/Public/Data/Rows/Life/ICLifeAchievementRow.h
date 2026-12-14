// 생활 업적의 달성 대상과 요구 조건을 입력하는 표 형식입니다.
// 채집·제작 등 플레이 기록을 요구 목표와 비교할 때 사용합니다.

#pragma once

#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "Engine/DataTable.h"
#include "ICLifeAchievementRow.generated.h"

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICLifeAchievementRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Title;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Track;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TargetActions = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> NeededItems;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> NeededRecipes;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICItemAmount> Rewards;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Gold = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName AchievementID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Description;
    /** Versioned recursive sum/distinct/max/streak/all condition, authored by the atlas. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString ConditionJSON;
};
