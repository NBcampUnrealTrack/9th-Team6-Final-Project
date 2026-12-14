// 여러 화면에서 쓰는 공통 버튼의 동작과 표시 상태를 연결합니다.
// 마우스와 패드로 포커스·확정을 할 때 같은 버튼 처리가 적용되도록 합니다.

#include "UI/Framework/ICActionButtonWidget.h"
#include "UI/Framework/ICUITheme.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Components/TextBlock.h"

void UICActionButtonWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetIsFocusable(true);
    if(BTN_Select)BTN_Select->OnClicked.AddUniqueDynamic(this,&ThisClass::Clicked);
}
void UICActionButtonWidget::SetCaption(const FText& Text){if(TXT_Label)TXT_Label->SetText(Text);}
void UICActionButtonWidget::SetSelected(bool Value){ICUITheme::SetSelected(BTN_Select,Value);}
void UICActionButtonWidget::NativeOnAddedToFocusPath(const FFocusEvent& Event)
{Super::NativeOnAddedToFocusPath(Event);ICUITheme::SetSelected(BTN_Select,true);}
void UICActionButtonWidget::NativeOnRemovedFromFocusPath(const FFocusEvent& Event)
{Super::NativeOnRemovedFromFocusPath(Event);ICUITheme::SetSelected(BTN_Select,false);}
FReply UICActionButtonWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    if(UICGameUserSettings::MenuKey(Event.GetKey())==EKeys::Enter)
    {if(!Event.IsRepeat())Clicked();return FReply::Handled();}
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
