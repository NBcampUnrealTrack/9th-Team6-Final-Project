// 현재 지역에서 상호작용할 수 있는 생활 대상의 검색을 도와줍니다.
// 등록된 생활 오브젝트를 이용해 근처 후보를 조회하는 데 쓰입니다.

#include "Life/World/ICLifeTargetSubsystem.h"
#include "Life/World/ICLifeActor.h"

void UICLifeTargetSubsystem::Register(AICLifeActor* Actor)
{
    if (IsValid(Actor)) Targets.AddUnique(Actor);
}

void UICLifeTargetSubsystem::Unregister(AICLifeActor* Actor)
{
    Targets.RemoveAll([Actor](const TWeakObjectPtr<AICLifeActor>& Entry)
    {
        return !Entry.IsValid() || Entry.Get() == Actor;
    });
}
