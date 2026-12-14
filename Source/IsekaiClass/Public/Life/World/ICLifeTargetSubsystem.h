// 현재 지역에서 상호작용할 수 있는 생활 대상의 검색을 도와줍니다.
// 등록된 생활 오브젝트를 이용해 근처 후보를 조회하는 데 쓰입니다.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ICLifeTargetSubsystem.generated.h"

class AICLifeActor;

/** Loaded life locations, maintained by actor lifetime rather than repeated world scans. */
UCLASS()
class ISEKAICLASS_API UICLifeTargetSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Register(AICLifeActor* Actor);
    void Unregister(AICLifeActor* Actor);
    const TArray<TWeakObjectPtr<AICLifeActor>>& GetTargets() const { return Targets; }
private:
    TArray<TWeakObjectPtr<AICLifeActor>> Targets;
};
