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
