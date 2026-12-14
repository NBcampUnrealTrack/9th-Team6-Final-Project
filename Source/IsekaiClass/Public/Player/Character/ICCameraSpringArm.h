// 캐릭터를 따라가는 카메라의 거리와 위치 보정을 담당합니다.
// 팔 길이나 충돌 상태에 따라 카메라 위치가 조정되도록 엔진의 카메라 지지대를 확장합니다.

#pragma once
#include "GameFramework/SpringArmComponent.h"
#include "ICCameraSpringArm.generated.h"

UCLASS()
class ISEKAICLASS_API UICCameraSpringArm : public USpringArmComponent
{
    GENERATED_BODY()
protected:
    virtual FVector BlendLocations(const FVector& DesiredArmLocation,const FVector& TraceHitLocation,bool bHitSomething,float DeltaTime) override;
private:
    float PreviousDistance=-1.f;
};
