// 도감에 한 항목을 어떤 분류와 문구로 보여 줄지 정하는 데이터 행입니다.
// 게임에서 쓰는 ID를 도감 화면에서 찾을 수 있는 항목으로 연결합니다.

#pragma once

#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICCodexRow.generated.h"

class UTexture2D;

UENUM(BlueprintType)
enum class EICCodexCategory : uint8 { Item , NPC , Landmark  };

UENUM(BlueprintType)
enum class EICCodexRegistration : uint8 { FirstItemInspectionOrAcquisition , FirstNPCConversation , LandmarkInteraction  };


USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICCodexRow : public FICDefinitionRow
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Codex") EICCodexCategory Category = EICCodexCategory::Item;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Codex") FICDefinitionRef Subject;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Codex") EICCodexRegistration Registration = EICCodexRegistration::FirstItemInspectionOrAcquisition;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Codex") int32 DisplayOrder = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Codex") TSoftObjectPtr<UTexture2D> Image;
};
