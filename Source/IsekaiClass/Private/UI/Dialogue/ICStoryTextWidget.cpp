// 스크립트 순서대로 스토리 문장과 진행 안내를 보여 주는 위젯입니다.
// 입력에 따라 다음 페이지로 넘기거나 화면을 닫는 흐름을 구성합니다.

#include "UI/Dialogue/ICStoryTextWidget.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"

void UICStoryTextWidget::BuildLayout(UWidgetTree* Tree)
{
    auto* Root=Tree->ConstructWidget<UCanvasPanel>();Tree->RootWidget=Root;
    auto* Shade=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("StoryBackground"));
    Shade->SetBrushColor(FLinearColor(.015f,.03f,.015f,1.f));
    auto* BackgroundSlot=Root->AddChildToCanvas(Shade);BackgroundSlot->SetAnchors(FAnchors(0,0,1,1));BackgroundSlot->SetOffsets(FMargin(0));
    auto* Column=Tree->ConstructWidget<UVerticalBox>();auto* ColumnSlot=Root->AddChildToCanvas(Column);
    ColumnSlot->SetAnchors(FAnchors(.16f,.13f,.84f,.87f));ColumnSlot->SetOffsets(FMargin(0));
    const auto Text=[Tree](const TCHAR* Name,int32 Size,FLinearColor Color)
    {
        auto* Label=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);
        Label->SetFont(ICFrontendLayout::StoryFont(Size,Size>=28));Label->SetColorAndOpacity(Color);Label->SetAutoWrapText(true);return Label;
    };
    Column->AddChildToVerticalBox(Text(TEXT("StoryTitle"),22,FLinearColor(.72f,.63f,.43f)))->SetPadding(FMargin(0,0,0,28));
    Column->AddChildToVerticalBox(Text(TEXT("StorySpeaker"),32,FLinearColor(.97f,.94f,.86f)))->SetPadding(FMargin(0,0,0,20));
    auto* Scroll=Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("StoryScroll"));
    Column->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Body=Text(TEXT("StoryBody"),26,FLinearColor(.92f,.90f,.84f));Body->SetLineHeightPercentage(1.5f);Scroll->AddChild(Body);
    Column->AddChildToVerticalBox(Text(TEXT("StoryPage"),16,FLinearColor(.68f,.75f,.62f)))->SetPadding(FMargin(0,24,0,20));
    auto* Buttons=Tree->ConstructWidget<UHorizontalBox>();Column->AddChildToVerticalBox(Buttons);
    auto* Exit=Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("StoryAbortButton"));
    auto* ExitLabel=Text(TEXT("StoryAbort"),19,FLinearColor(.9f,.89f,.82f));ExitLabel->SetText(ICText::Get(TEXT("StoryTextAbort")));Exit->AddChild(ExitLabel);
    Buttons->AddChildToHorizontalBox(Exit)->SetPadding(FMargin(0,0,24,0));
    auto* Next=Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("StoryAdvanceButton"));
    Next->AddChild(Text(TEXT("StoryAdvance"),21,FLinearColor(1,.94f,.79f)));Buttons->AddChildToHorizontalBox(Next);
}

void UICStoryTextWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetIsFocusable(true);
    TitleText=Cast<UTextBlock>(GetWidgetFromName(TEXT("StoryTitle")));SpeakerText=Cast<UTextBlock>(GetWidgetFromName(TEXT("StorySpeaker")));
    BodyText=Cast<UTextBlock>(GetWidgetFromName(TEXT("StoryBody")));PageText=Cast<UTextBlock>(GetWidgetFromName(TEXT("StoryPage")));
    AdvanceText=Cast<UTextBlock>(GetWidgetFromName(TEXT("StoryAdvance")));BodyScroll=Cast<UScrollBox>(GetWidgetFromName(TEXT("StoryScroll")));
    AbortButton=Cast<UButton>(GetWidgetFromName(TEXT("StoryAbortButton")));
    if(AbortButton)AbortButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Abort);
    if(auto* Next=Cast<UButton>(GetWidgetFromName(TEXT("StoryAdvanceButton"))))Next->OnClicked.AddUniqueDynamic(this,&ThisClass::Advance);
}

void UICStoryTextWidget::Present(const FText& Title,const FText& Speaker,const FText& Body,const FText& Label,int32 Page,int32 Total)
{
    TakeWidget();
    if(!ensure(TitleText&&SpeakerText&&BodyText&&AdvanceText&&PageText&&BodyScroll))return;
    TitleText->SetText(Title);SpeakerText->SetText(Speaker);BodyText->SetText(Body);AdvanceText->SetText(Label);
    PageText->SetText(ICText::FormatText(TEXT("StoryTextPage"),Page,Total));
    BodyScroll->ScrollToStart();SetKeyboardFocus();
}
void UICStoryTextWidget::Advance(){OnAdvance.Broadcast();}
void UICStoryTextWidget::Abort(){if(bAllowAbort)OnAbort.Broadcast();}
void UICStoryTextWidget::SetAllowAbort(bool bAllowed){bAllowAbort=bAllowed;if(AbortButton)AbortButton->SetVisibility(bAllowed?ESlateVisibility::Visible:ESlateVisibility::Collapsed);}
FReply UICStoryTextWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    const auto Key=Event.GetKey();
    if(Key==EKeys::Escape||UICGameUserSettings::IsGamepadBackKey(Key))
    {if(!Event.IsRepeat())Abort();return FReply::Handled();}
    if(Key==EKeys::Enter||Key==EKeys::SpaceBar||Key==EKeys::F||Key==EKeys::G||UICGameUserSettings::IsGamepadAcceptKey(Key))
    {if(!Event.IsRepeat())Advance();return FReply::Handled();}
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
