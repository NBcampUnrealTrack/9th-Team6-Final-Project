// 패드 입력과 UI 탐색을 공통으로 연결합니다.
// 화면에서 포커스를 바꾸거나 커서를 쓸 때 게임플레이 입력과 구분해 처리합니다.

#pragma once

#include "CoreMinimal.h"
#include "Input/CommonUIActionRouterBase.h"
#include "ICUIActionRouter.generated.h"

/** Preserve the physical pointer while keyboard/gamepad focus navigates our menus. */
UCLASS()
class ISEKAICLASS_API UICUIActionRouter : public UCommonUIActionRouterBase
{
    GENERATED_BODY()
protected:
    virtual TSharedRef<FCommonAnalogCursor> MakeAnalogCursor() const override;
};
