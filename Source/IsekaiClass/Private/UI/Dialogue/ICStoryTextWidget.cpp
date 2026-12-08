#include "UI/Dialogue/ICStoryTextWidget.h"
#include "UI/Framework/ICText.h"
#include "Settings/ICGameUserSettings.h"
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

TSharedRef<SWidget> UICStoryTextWidget::RebuildWidget()
{
    SetIsFocusable(true);
    if (!WidgetTree->RootWidget)
    {
        auto* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
        WidgetTree->RootWidget = Root;
        auto* Shade = WidgetTree->ConstructWidget<UBorder>();
        Shade->SetBrushColor(FLinearColor(.012f,.020f,.032f,1.f));
        auto* BackgroundSlot = Root->AddChildToCanvas(Shade);
        BackgroundSlot->SetAnchors(FAnchors(0,0,1,1)); BackgroundSlot->SetOffsets(FMargin(0));
        auto* Column = WidgetTree->ConstructWidget<UVerticalBox>();
        auto* ColumnSlot = Root->AddChildToCanvas(Column);
        ColumnSlot->SetAnchors(FAnchors(.16f,.13f,.84f,.87f)); ColumnSlot->SetOffsets(FMargin(0));
        auto Text = [&](const TCHAR* Name, int32 Size, FLinearColor Color)
        {
            auto* Label=WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);
            auto Font=Label->GetFont();Font.Size=Size;Label->SetFont(Font);
            Label->SetColorAndOpacity(Color);Label->SetAutoWrapText(true);
            return Label;
        };
        TitleText=Text(TEXT("StoryTitle"),22,FLinearColor(.72f,.63f,.43f));
        Column->AddChildToVerticalBox(TitleText)->SetPadding(FMargin(0,0,0,28));
        SpeakerText=Text(TEXT("StorySpeaker"),32,FLinearColor(.97f,.94f,.86f));
        Column->AddChildToVerticalBox(SpeakerText)->SetPadding(FMargin(0,0,0,20));
        BodyScroll=WidgetTree->ConstructWidget<UScrollBox>();
        auto* ScrollSlot=Column->AddChildToVerticalBox(BodyScroll);ScrollSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        BodyText=Text(TEXT("StoryBody"),26,FLinearColor(.85f,.88f,.91f));
        BodyText->SetLineHeightPercentage(1.5f);BodyScroll->AddChild(BodyText);
        PageText=Text(TEXT("StoryPage"),16,FLinearColor(.52f,.61f,.69f));
        Column->AddChildToVerticalBox(PageText)->SetPadding(FMargin(0,24,0,20));
        auto* Buttons=WidgetTree->ConstructWidget<UHorizontalBox>();Column->AddChildToVerticalBox(Buttons);
        auto* Exit=WidgetTree->ConstructWidget<UButton>();AbortButton=Exit;Exit->SetBackgroundColor(FLinearColor(.08f,.11f,.15f));
        auto* ExitLabel=Text(TEXT("StoryAbort"),19,FLinearColor(.75f,.78f,.82f));
        ExitLabel->SetText(ICText::Get(TEXT("StoryTextAbort")));Exit->AddChild(ExitLabel);
        Buttons->AddChildToHorizontalBox(Exit)->SetPadding(FMargin(0,0,24,0));Exit->OnClicked.AddUniqueDynamic(this,&ThisClass::Abort);
        auto* Next=WidgetTree->ConstructWidget<UButton>();Next->SetBackgroundColor(FLinearColor(.24f,.21f,.15f));
        AdvanceText=Text(TEXT("StoryAdvance"),21,FLinearColor(1,.94f,.79f));Next->AddChild(AdvanceText);
        Buttons->AddChildToHorizontalBox(Next);Next->OnClicked.AddUniqueDynamic(this,&ThisClass::Advance);
    }
    return Super::RebuildWidget();
}

void UICStoryTextWidget::Present(const FText& Title,const FText& Speaker,const FText& Body,const FText& Label,int32 Page,int32 Total)
{
    TakeWidget();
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
