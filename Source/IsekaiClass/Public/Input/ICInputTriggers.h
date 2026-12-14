// 기본 입력 위에 눌림·유지 등 프로젝트에서 필요한 실행 조건을 적용합니다.
// 입력값이 들어왔다고 매번 동작을 호출하지 않도록 조건을 판정합니다.

#pragma once
#include "CoreMinimal.h"
#include "InputTriggers.h"
#include "ICInputTriggers.generated.h"

// A modifier gate that leaves ordinary WASD movement active while roll is reserved.
UCLASS(meta=(DisplayName="Control Held"))
class ISEKAICLASS_API UICInputTriggerControl : public UInputTrigger
{
    GENERATED_BODY()
protected:
    virtual ETriggerType GetTriggerType_Implementation() const override { return ETriggerType::Implicit; }
    virtual bool IsBlocking(ETriggerState State) const override { return State!=ETriggerState::Triggered; }
    virtual ETriggerState UpdateState_Implementation(const UEnhancedPlayerInput* PlayerInput,
        FInputActionValue ModifiedValue, float DeltaTime) override;
};
