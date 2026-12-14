// 쿠폰 사용에 필요한 ID와 교환 정보를 지정하는 표 형식입니다.
// 보상과 아이템 사용 코드가 쿠폰을 인식할 때 참조합니다.

#pragma once

#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "Engine/DataTable.h"
#include "ICCouponRow.generated.h"

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICCouponRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Code;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bEnabled = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString ExpiresAtUtc;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICItemAmount> Items;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) int32 Gold = 0;
};
