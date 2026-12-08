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
