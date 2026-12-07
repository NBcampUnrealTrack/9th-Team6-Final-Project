#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "CombatMotionAnimInstance.generated.h"

// Shared NPC locomotion inputs; the editable AnimGraph owns pose blending and slots.
UCLASS(Transient,Blueprintable)
class BOSSTEST2_API UCombatMotionAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
public:
    virtual void NativeInitializeAnimation() override;
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Locomotion")
    bool bDirectional=true;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Locomotion",meta=(ClampMin="1"))
    float ReferenceSpeed=310;
    UPROPERTY(BlueprintReadOnly,Category="Locomotion")
    float MotionX=0;
    UPROPERTY(BlueprintReadOnly,Category="Locomotion")
    float MotionY=0;
    UPROPERTY(BlueprintReadOnly,Category="Locomotion")
    float LocomotionRate=1;
private:
    FVector PreviousLocation=FVector::ZeroVector;
    bool bHasPreviousLocation=false;
};
