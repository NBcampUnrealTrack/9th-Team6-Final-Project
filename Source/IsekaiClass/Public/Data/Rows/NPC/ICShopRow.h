// 상점 종류와 상품 거래 정보를 입력하는 형식입니다.
// NPC 상점에서 살 수 있는 품목과 거래 조건을 데이터로 조정할 수 있게 합니다.

#pragma once

#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICShopRow.generated.h"

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICShopEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shop") FName ItemID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shop") int32 DisplayOrder = 0;
    /** Regional seeds enter the catalogue after that region has been discovered. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shop") FName RequiredRegionID;
};


USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICShopRow : public FICDefinitionRow
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shop") FName ServiceID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shop") TArray<FICShopEntry> Entries;
};
