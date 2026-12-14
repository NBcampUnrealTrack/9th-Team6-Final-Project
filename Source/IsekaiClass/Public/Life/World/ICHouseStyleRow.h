// 지붕·패널·정원 구성 같은 건축 스타일을 데이터로 저장합니다.
// 건축 메뉴에서 어떤 에셋과 품목을 사용할지 해당 스타일 ID로 조회합니다.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Life/World/ICHouseBuildTypes.h"
#include "ICHouseStyleRow.generated.h"

class UMaterialInterface;
class UStaticMesh;

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICHouseStyleRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Theme;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) EICHousePiece Kind = EICHousePiece::Floor;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName ItemID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName ThemePlanItem;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName WallpaperItemID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftClassPtr<AActor> PlacementClass;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UStaticMesh> Mesh;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UStaticMesh> AccessoryMesh;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UMaterialInterface> Finish;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bReverseStairMesh = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float StairTreadRatio = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) uint8 WidthCells = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) uint8 LengthCells = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bFullWallPanel = false;
    /** Keep existing saved structures renderable, but remove this part from new construction. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bRetiredFromConstruction = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1", ClampMax="999")) int32 MaximumOwnedCount = 999;

    static const UDataTable* GetTable();
    static const FICHouseStyleRow* Find(const FICHousePiece& Piece);
};
