#pragma once

#include "Interaction/ICInteractionActor.h"
#include "Engine/TimerHandle.h"
#include "ICPetFence.generated.h"

class USkeletalMeshComponent;
struct FICMonsterRow;

UCLASS(Blueprintable)
class ISEKAICLASS_API AICPetFence : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICPetFence();
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
    void SetFenceMesh(UStaticMesh* Mesh);
    FGuid PieceID;
protected:
    virtual void BeginPlay() override;
private:
    void RefreshPets();
    void PresentPet(int32 Slot, const FICMonsterRow* Pet);
    UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> Visuals;
    FTimerHandle RefreshTimer;
    int32 ShownA = INDEX_NONE;
    int32 ShownB = INDEX_NONE;
    bool bShownHatch = false;
};
