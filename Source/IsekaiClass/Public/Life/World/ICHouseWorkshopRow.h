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
