// 프로젝트 화면이 공통으로 사용하는 위젯 기반입니다.
// 화면을 열고 닫을 때의 기본 처리와 UI 탐색에 필요한 연결을 제공합니다.

#pragma once
#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "ICScreenWidget.generated.h"

UCLASS(Abstract, Blueprintable)
class ISEKAICLASS_API UICScreenWidget : public UCommonActivatableWidget
{
    GENERATED_BODY()
public:
    virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override
    {
        return FUIInputConfig(ECommonInputMode::All, EMouseCaptureMode::NoCapture, EMouseLockMode::DoNotLock, false);
    }

protected:
    virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual bool NativeOnHandleBackAction() override;
    virtual void GoBack();
};
