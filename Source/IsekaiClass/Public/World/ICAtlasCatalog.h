// 프로젝트의 지역별 콘텐츠 자료를 게임이 조회하기 쉽게 정리합니다.
// 지역과 ID로 월드·생활 등의 현재 정의를 찾는 데 사용됩니다.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ICAtlasCatalog.generated.h"

struct FICWorldState;
struct FICRewardRow;

UENUM(BlueprintType)
enum class EICTreasureType : uint8 { A, B, C, D };

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICAtlasRegionRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName RegionID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Order = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName WarpID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FVector2D LabelUV = FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FVector2D> AreaUV;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FVector2D FeatureUV = FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FName> FogSeparations;

    FText GetDisplayName() const;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICTreasureChestRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName RegionID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) EICTreasureType Type = EICTreasureType::A;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName RewardID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 DisplayOrder = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Hint;
};

namespace ICAtlas
{
    ISEKAICLASS_API TArray<FName> RegionIDs();
    ISEKAICLASS_API const FICAtlasRegionRow* Region(FName ID);
    ISEKAICLASS_API const FICAtlasRegionRow* RegionForWarp(FName WarpID);
    ISEKAICLASS_API bool IsWarpOpen(const FICAtlasRegionRow& Region, const FICWorldState& State);
    ISEKAICLASS_API bool IsRegionKnown(FName ID, const FICWorldState& State);
    ISEKAICLASS_API TArray<FName> ChestIDs(FName RegionID);
    ISEKAICLASS_API const FICTreasureChestRow* Chest(FName ID);
    ISEKAICLASS_API const FICRewardRow* ChestReward(FName ID);
    ISEKAICLASS_API FText ChestTypeName(EICTreasureType Type);
}
