// 상황에 따라 알려 줄 도움말 문구와 연결 조건의 형식을 정의합니다.
// 플레이어가 어디서 어떤 안내를 받을지 해당 ID로 찾아 보여 줄 수 있습니다.

#pragma once

#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICHintRow.generated.h"

class UTexture2D;

UENUM(BlueprintType)
enum class EICFirstHintTrigger : uint8 { Movement , Combat , Item , StatGrowth , Production , Gift , Recruit , Sleep  };


USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICHintRow : public FICDefinitionRow
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hint") EICFirstHintTrigger Trigger = EICFirstHintTrigger::Movement;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hint") FGameplayTag ActionPromptTag;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hint") int32 DisplayOrder = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hint") TSoftObjectPtr<UTexture2D> Illustration;
};
