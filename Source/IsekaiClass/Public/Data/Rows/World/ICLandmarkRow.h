// 지도에서 이름을 표시할 랜드마크의 ID와 위치를 지정합니다.
// 같은 지점을 지역 데이터와 지도 화면에서 일관되게 찾을 수 있게 합니다.

#pragma once

#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICLandmarkRow.generated.h"

class UTexture2D;


USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICLandmarkRow : public FICDefinitionRow
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") FName RegionID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") FName AnchorID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") FName CodexID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") TSoftObjectPtr<UTexture2D> Photo;
};
