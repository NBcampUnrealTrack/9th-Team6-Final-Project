// 지도 화면에서 지역을 어떤 이미지·구도로 표시할지 정합니다.
// 맵의 실제 좌표와 화면에 보여 줄 표현을 연결하는 표 형식입니다.

#pragma once
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ICMapPresentationRow.generated.h"

/** Shared by the HUD overview and the clickable travel map. Projection/image live in DT_IC_Map. */
USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICMapPresentationRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FName MapID=TEXT("MAP_OPENWORLD_001");
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="0")) int32 TravelCostGold=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="0.3")) float LoadingSeconds=1.2f;
    /** Test-map convenience. Disable to require visiting each team's Warp Stone first. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bUnlockPlacedPortals=false;
};
