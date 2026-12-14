// 기본 입력 위에 눌림·유지 등 프로젝트에서 필요한 실행 조건을 적용합니다.
// 입력값이 들어왔다고 매번 동작을 호출하지 않도록 조건을 판정합니다.

#include "Input/ICInputTriggers.h"
#include "EnhancedPlayerInput.h"
#include "InputCoreTypes.h"

ETriggerState UICInputTriggerControl::UpdateState_Implementation(const UEnhancedPlayerInput* PlayerInput,
    FInputActionValue ModifiedValue,float DeltaTime)
{
    return PlayerInput&&ModifiedValue.IsNonZero()&&
        (PlayerInput->IsPressed(EKeys::LeftControl)||PlayerInput->IsPressed(EKeys::RightControl))
        ?ETriggerState::Triggered:ETriggerState::None;
}
