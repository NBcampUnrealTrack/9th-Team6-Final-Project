// 날아가는 발사체의 이동을 처리합니다.
// 기본 이동 정보에 맞춰 위치를 갱신하고, 필요한 경우 따라갈 대상이나 방향을 반영합니다.

#include "Combat/Actors/ICProjectileMovementComponent.h"
#include "Debug/ICLog.h"

UProjectileMovementComponent::EHandleBlockingHitResult UICProjectileMovementComponent::HandleBlockingHit(const FHitResult& Hit,float TimeTick,const FVector& MoveDelta,float& SubTickTimeRemaining)
{
    IC_TRACE_FUNCTION();
    auto* Actor=UpdatedComponent?UpdatedComponent->GetOwner():nullptr;
    if(!IsValid(Actor)||Actor->IsActorBeingDestroyed()||!CheckStillInWorld())return EHandleBlockingHitResult::Abort;

    SubTickTimeRemaining=TimeTick*(1.f-Hit.Time);
    return EHandleBlockingHitResult::AdvanceNextSubstep;
}
