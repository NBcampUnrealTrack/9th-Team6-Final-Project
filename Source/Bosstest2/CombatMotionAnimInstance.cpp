// 보스 및 몬스터의 전투 움직임이 애니메이션에 반영되도록 합니다.
// 이동 속도와 공격 상태 등 게임 값을 애니메이션 그래프에 넘깁니다.

#include "CombatMotionAnimInstance.h"
#include "GameFramework/Pawn.h"

void UCombatMotionAnimInstance::NativeInitializeAnimation()
{
    Super::NativeInitializeAnimation();bHasPreviousLocation=false;
}

void UCombatMotionAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);
    const APawn* Pawn=TryGetPawnOwner();
    if(!Pawn) return;
    FVector Velocity=Pawn->GetVelocity();
    const FVector Position=Pawn->GetActorLocation();
    if(bHasPreviousLocation && DeltaSeconds>SMALL_NUMBER && Velocity.SizeSquared2D()<1)
    {
        const FVector Observed=(Position-PreviousLocation)/DeltaSeconds;
        // Swept charge motion does not write CharacterMovement velocity. Ignore teleports.
        if(Observed.Size2D()<ReferenceSpeed*6) Velocity=Observed;
    }
    PreviousLocation=Position;bHasPreviousLocation=true;
    const float Speed=Velocity.Size2D();
    const float Reference=FMath::Max(1.0f,ReferenceSpeed);
    const float X=bDirectional ? FVector::DotProduct(Velocity,Pawn->GetActorForwardVector())/Reference : Speed/Reference;
    const float Y=bDirectional ? FVector::DotProduct(Velocity,Pawn->GetActorRightVector())/Reference : 0;
    MotionX=FMath::FInterpTo(MotionX,FMath::Clamp(X,-1.0f,1.0f),DeltaSeconds,12);
    MotionY=FMath::FInterpTo(MotionY,FMath::Clamp(Y,-1.0f,1.0f),DeltaSeconds,12);
    LocomotionRate=FMath::FInterpTo(LocomotionRate,Speed>Reference ? FMath::Clamp(Speed/Reference,1.0f,1.5f) : 1.0f,DeltaSeconds,8);
}
