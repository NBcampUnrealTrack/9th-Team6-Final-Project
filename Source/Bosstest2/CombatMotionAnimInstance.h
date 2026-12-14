// 보스 및 몬스터의 전투 움직임이 애니메이션에 반영되도록 합니다.
// 이동 속도와 공격 상태 등 게임 값을 애니메이션 그래프에 넘깁니다.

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
