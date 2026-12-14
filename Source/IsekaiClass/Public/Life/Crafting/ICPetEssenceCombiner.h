// 펫 정수 조합을 시작하고 필요한 재료와 결과를 처리합니다.
// 조합 데이터의 조건을 확인하고 가방과 펫 시스템에 결과를 반영하는 경로입니다.

#pragma once
#include "CoreMinimal.h"
#include "Interaction/ICInteractionActor.h"
#include "ICPetEssenceCombiner.generated.h"
UCLASS(Blueprintable)
class ISEKAICLASS_API AICPetEssenceCombiner : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICPetEssenceCombiner();
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
    bool CanAccess(const AICPlayerController* Controller) const;
};
