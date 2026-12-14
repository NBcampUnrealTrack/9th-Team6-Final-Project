// 중간 보스의 표적과 다음 행동을 선택하는 AI입니다.
// 사용 가능한 패턴과 전투 거리·재사용 상태를 살펴 공격을 정합니다.

#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "SemiBossAIController.generated.h"
class UBehaviorTree;
UCLASS()
class BOSSTEST2_API ASemiBossAIController : public AAIController
{
    GENERATED_BODY()
public:
    ASemiBossAIController();
    UPROPERTY(EditDefaultsOnly,Category="Semi Boss|AI")
    TSoftObjectPtr<UBehaviorTree> BehaviorTreeAsset;
protected:
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;
};
