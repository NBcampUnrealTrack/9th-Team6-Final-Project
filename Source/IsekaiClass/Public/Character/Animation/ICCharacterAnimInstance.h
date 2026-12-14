// 플레이어와 NPC의 상태를 뼈대 자세에 반영합니다.
// 이동과 공격·생활 애니메이션을 섞고, 들고 있는 무기에 맞춰 손가락을 쥐는 정도를 조절합니다.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "ICCharacterAnimInstance.generated.h"

class UICCharacterAnimationProfile;
class UBlendSpace;
class UAnimSequence;

UENUM(BlueprintType)
enum class EICAirAnimationState : uint8 { Grounded, JumpStart, Rising, Falling, Landing };

/** Shared native animation graph: locomotion -> airborne -> sleep -> DefaultSlot. */
UCLASS(Transient, Blueprintable)
class ISEKAICLASS_API UICCharacterAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
public:
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
    void ResetForLoad(){PreviousHP=-1;bHasPreviousPosition=false;bAirStateInitialized=false;StopAllMontages(0.f);}

    UPROPERTY(Transient, BlueprintReadOnly) TObjectPtr<UBlendSpace> Locomotion;
    UPROPERTY(Transient, BlueprintReadOnly) TObjectPtr<UBlendSpace> CombatLocomotion;
    UPROPERTY(Transient, BlueprintReadOnly) FVector LocalMoveVelocity=FVector::ZeroVector;
    UPROPERTY(Transient, BlueprintReadOnly) bool bCombatMovement=false;
    UPROPERTY(Transient, BlueprintReadOnly) TObjectPtr<UAnimSequence> Jump;
    UPROPERTY(Transient, BlueprintReadOnly) TObjectPtr<UAnimSequence> JumpStart;
    UPROPERTY(Transient, BlueprintReadOnly) TObjectPtr<UAnimSequence> FallLoop;
    UPROPERTY(Transient, BlueprintReadOnly) TObjectPtr<UAnimSequence> Land;
    UPROPERTY(Transient, BlueprintReadOnly) float JumpStartPlayRate=1.f;
    UPROPERTY(Transient, BlueprintReadOnly) float LandingPlayRate=1.f;
    UPROPERTY(Transient, BlueprintReadOnly) EICAirAnimationState AirState=EICAirAnimationState::Grounded;
    UPROPERTY(Transient, BlueprintReadOnly) TObjectPtr<UAnimSequence> Sprint;
    UPROPERTY(Transient, BlueprintReadOnly) bool bSprinting = false;
    UPROPERTY(Transient, BlueprintReadOnly) TObjectPtr<UAnimSequence> Sleep;
    UPROPERTY(Transient, BlueprintReadOnly) float Speed = 0;
    UPROPERTY(Transient, BlueprintReadOnly) bool bAirborne = false;
    UPROPERTY(Transient, BlueprintReadOnly) bool bSleeping = false;
private:
    float AirStateSeconds=0.f;
    float AirborneSeconds=0.f;
    bool bWasAirborne=false;
    bool bAirStateInitialized=false;
    float PreviousHP = -1;
    FVector PreviousPosition = FVector::ZeroVector;
    bool bHasPreviousPosition = false;
};
