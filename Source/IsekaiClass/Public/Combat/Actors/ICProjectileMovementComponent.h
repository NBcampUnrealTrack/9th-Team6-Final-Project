// 날아가는 발사체의 이동을 처리합니다.
// 기본 이동 정보에 맞춰 위치를 갱신하고, 필요한 경우 따라갈 대상이나 방향을 반영합니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "ICProjectileMovementComponent.generated.h"

UCLASS()
class ISEKAICLASS_API UICProjectileMovementComponent : public UProjectileMovementComponent
{
    GENERATED_BODY()
protected:
    virtual EHandleBlockingHitResult HandleBlockingHit(const FHitResult& Hit,float TimeTick,const FVector& MoveDelta,float& SubTickTimeRemaining) override;
};
