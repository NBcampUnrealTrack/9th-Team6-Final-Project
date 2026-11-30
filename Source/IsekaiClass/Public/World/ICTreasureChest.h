#pragma once

#include "Interaction/ICInteractionActor.h"
#include "World/ICAtlasCatalog.h"
#include "ICTreasureChest.generated.h"

UCLASS(Blueprintable)
class ISEKAICLASS_API AICTreasureChest : public AICInteractionActor
{
    GENERATED_BODY()

public:
    AICTreasureChest();

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="IC|Treasure") FName ChestID;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="IC|Treasure") EICTreasureType ChestType = EICTreasureType::A;

    UFUNCTION(BlueprintPure, Category="IC|Treasure") bool IsOpened() const;
    UFUNCTION(BlueprintImplementableEvent, Category="IC|Treasure") void OnChestOpened();

    virtual FText GetInteractionText() const override;
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
};
