#pragma once
#include "CoreMinimal.h"
#include "Interaction/ICInteractionActor.h"
#include "ICPetEssenceCombiner.generated.h"
UCLASS(Blueprintable)
class ISEKAICLASS_API AICPetEssenceCombiner : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICPetEssenceCombiner();
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
    bool CanAccess(const AICPlayerController* Controller) const;
};
