// 프로젝트 화면이 공통으로 사용하는 위젯 기반입니다.
// 화면을 열고 닫을 때의 기본 처리와 UI 탐색에 필요한 연결을 제공합니다.

#include "UI/Framework/ICScreenWidget.h"
#include "World/Warp/Settings/ICGameUserSettings.h"

FReply UICScreenWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (Event.GetKey() == EKeys::Escape || UICGameUserSettings::IsGamepadBackKey(Event.GetKey()))
    {
        if (!Event.IsRepeat())
            GoBack();
        return FReply::Handled();
    }
    return Super::NativeOnKeyDown(Geometry, Event);
}

bool UICScreenWidget::NativeOnHandleBackAction()
{
    GoBack();
    return true;
}
void UICScreenWidget::GoBack()
{
}
