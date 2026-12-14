// 집에 설치할 작업대의 품목과 사용할 기능을 정의합니다.
// 건축으로 배치한 작업대가 실제 제작이나 서비스 메뉴와 연결되는 기준입니다.

#pragma once

#include "Engine/DataTable.h"
#include "Life/World/ICHouseBuildTypes.h"
#include "ICHouseWorkshopRow.generated.h"

class AICInteractionActor;

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICHouseWorkshopRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EICHousePiece Piece = EICHousePiece::Aquarium;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ItemID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftClassPtr<AICInteractionActor> ActorClass;
};
