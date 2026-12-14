// 수면 시간 선택과 결과 알림을 보여 주는 위젯을 구현합니다.
// 시간을 선택한 뒤 생활 시스템으로 요청을 보내고 회복 결과 등을 표시합니다.

#include "UI/Life/ICLifeWidgets.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Core/Controller/ICPlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "UI/Management/ICUIManagerSubsystem.h"

namespace ICSleepUI
{
const FLinearColor SleepInk(FColor::FromHex(TEXT("30243E")));
const FLinearColor SleepMutedInk(FColor::FromHex(TEXT("605374")));
const FVector2D Design(1600, 900);
constexpr int32 Durations[] = {240, 360, 480};
const FName DurationButtons[] = {TEXT("BTN_Sleep4"), TEXT("BTN_Sleep6"), TEXT("BTN_Sleep8")};
const FName WakeLabels[] = {TEXT("TXT_Wake4"), TEXT("TXT_Wake6"), TEXT("TXT_Wake8")};

FText Clock(double GameMinute)
{
    const int32 Minute = FMath::FloorToInt(FMath::Fmod(FMath::Max(0., GameMinute), 1440.));
    return FText::AsCultureInvariant(FString::Printf(TEXT("%02d:%02d"), Minute / 60, Minute % 60));
}

void SetText(UUserWidget& Widget, FName Name, const FText& Text)
{
    if (auto* Label = Cast<UTextBlock>(Widget.GetWidgetFromName(Name))) Label->SetText(Text);
}

UCanvasPanelSlot* Place(UCanvasPanel& Canvas, UWidget* Widget, FVector2D Position, FVector2D Size)
{
    auto* Slot = Canvas.AddChildToCanvas(Widget);
    Slot->SetPosition(Position);
    Slot->SetSize(Size);
    return Slot;
}

UCanvasPanel* Screen(UWidgetTree& Tree, bool bShade)
{
    auto* Root = Tree.ConstructWidget<UOverlay>();
    Tree.RootWidget = Root;
    auto* Shade = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SleepScreenShade"));
    Shade->SetBrushColor(bShade ? FLinearColor(0.017f, 0.012f, 0.035f, .44f) : FLinearColor::Black);
    auto* ShadeSlot = Root->AddChildToOverlay(Shade);
    ShadeSlot->SetHorizontalAlignment(HAlign_Fill);
    ShadeSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Fit = Tree.ConstructWidget<UScaleBox>();
    Fit->SetStretch(EStretch::ScaleToFit);
    auto* FitSlot = Root->AddChildToOverlay(Fit);
    FitSlot->SetHorizontalAlignment(HAlign_Fill);
    FitSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Reference = Tree.ConstructWidget<USizeBox>();
    Reference->SetWidthOverride(Design.X);
    Reference->SetHeightOverride(Design.Y);
    Fit->SetContent(Reference);
    auto* ReferenceSlot = CastChecked<UScaleBoxSlot>(Reference->Slot);
    ReferenceSlot->SetHorizontalAlignment(HAlign_Center);
    ReferenceSlot->SetVerticalAlignment(VAlign_Center);
    auto* Canvas = Tree.ConstructWidget<UCanvasPanel>();
    Reference->SetContent(Canvas);
    return Canvas;
}

UImage* Image(UWidgetTree& Tree, FName Name, const TCHAR* TexturePath)
{
    auto* Art = Tree.ConstructWidget<UImage>(UImage::StaticClass(), Name);
    Art->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr, TexturePath));
    Art->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Art;
}

UTextBlock* Caption(UWidgetTree& Tree, FName Name, const FText& Value, int32 Size,
                    FLinearColor Color, bool bBold = true)
{
    auto* Label = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Label->SetText(Value);
    Label->SetFont(ICFrontendLayout::StoryFont(Size, bBold));
    Label->SetColorAndOpacity(Color);
    Label->SetJustification(ETextJustify::Center);
    Label->SetVisibility(ESlateVisibility::HitTestInvisible);
    Label->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    return Label;
}

void PaintDialog(UWidgetTree& Tree, UCanvasPanel& Canvas, FVector2D Position, FVector2D Size, float MoonTop)
{
    Place(Canvas, Image(Tree, TEXT("IMG_SleepPaper"),
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Sleep/T_IC_SleepPaper.T_IC_SleepPaper")), Position, Size);
    Place(Canvas, Image(Tree, TEXT("IMG_SleepMoon"),
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Sleep/T_IC_SleepMoon.T_IC_SleepMoon")), {774, MoonTop}, {52, 52});
}

UButton* Button(UWidgetTree& Tree, FName Name, bool bPrimary)
{
    auto* Button = Tree.ConstructWidget<UButton>(UButton::StaticClass(), Name);
    FButtonStyle Style;
    const auto Border = FLinearColor(FColor::FromHex(TEXT("B7A5C6")));
    const auto Normal = FLinearColor(FColor::FromHex(bPrimary ? TEXT("D9CAF0") : TEXT("F9F3F8")));
    const auto Hovered = FLinearColor(FColor::FromHex(TEXT("D9C9EE")));
    const auto Pressed = FLinearColor(FColor::FromHex(TEXT("C9B5E7")));
    Style.SetNormal(FSlateRoundedBoxBrush(Normal, 11.f, Border, 1.1f))
        .SetHovered(FSlateRoundedBoxBrush(Hovered, 11.f, FLinearColor(FColor::FromHex(TEXT("8975AF"))), 1.6f))
        .SetPressed(FSlateRoundedBoxBrush(Pressed, 11.f, Border, 1.1f))
        .SetNormalPadding(FMargin(4)).SetPressedPadding(FMargin(4, 5, 4, 3));
    Button->SetStyle(Style);
    return Button;
}

void AddSingleAction(UWidgetTree& Tree, UCanvasPanel& Canvas, FName Name, const FText& Value,
                     FVector2D Position, FVector2D Size, bool bPrimary = false)
{
    auto* Button = ICSleepUI::Button(Tree, Name, bPrimary);
    auto* ContentSlot = CastChecked<UButtonSlot>(Button->AddChild(Caption(Tree, NAME_None, Value, 20, SleepInk)));
    ContentSlot->SetHorizontalAlignment(HAlign_Fill);
    ContentSlot->SetVerticalAlignment(VAlign_Center);
    Place(Canvas, Button, Position, Size);
}

UICUIManagerSubsystem* UI(UUserWidget& Widget)
{
    return Widget.GetOwningLocalPlayer() ? Widget.GetOwningLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>() : nullptr;
}
}

bool UICSleepFadeWidget::BuildLayout(UWidgetTree* Tree)
{
    if (!Tree) return false;
    auto* Canvas = ICSleepUI::Screen(*Tree, false);
    ICSleepUI::Place(*Canvas, ICSleepUI::Image(*Tree, TEXT("IMG_SleepLoadingArtwork"),
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_LoadingWatercolor.T_IC_LoadingWatercolor")), {0, 0}, ICSleepUI::Design);
    ICSleepUI::Place(*Canvas, ICSleepUI::Image(*Tree, TEXT("IMG_SleepLoadingMoon"),
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Sleep/T_IC_SleepMoon.T_IC_SleepMoon")), {770, 424}, {60, 60});
    ICSleepUI::Place(*Canvas, ICSleepUI::Caption(*Tree, TEXT("TXT_SleepLoading"), ICText::Get(TEXT("Sleep_Loading")),
        28, FLinearColor(FColor::FromHex(TEXT("FFF8EB")))), {570, 495}, {460, 45});
    return true;
}

void UICSleepFadeWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    ICSleepUI::SetText(*this, TEXT("TXT_SleepLoading"), ICText::Get(TEXT("Sleep_Loading")));
}

void UICSleepChoiceWidget::BuildChoiceLayout(UWidgetTree& Tree)
{
    using namespace ICSleepUI;
    auto* Canvas = Screen(Tree, true);
    auto* Pages = Tree.ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("SleepPages"));
    Place(*Canvas, Pages, {0, 0}, Design);
    auto* Choices = Tree.ConstructWidget<UCanvasPanel>();
    Pages->AddChild(Choices);
    PaintDialog(Tree, *Choices, {468, 232}, {664, 436}, 290);
    Place(*Choices, Caption(Tree, TEXT("TXT_SleepTitle"), ICText::Get(TEXT("Sleep_ChooseHours")), 34, SleepInk), {530, 351}, {540, 48});
    Place(*Choices, Caption(Tree, TEXT("TXT_SleepCurrent"), ICText::FormatText(TEXT("Sleep_CurrentTime"), Clock(1350)), 19, SleepMutedInk, false),
        {530, 401}, {540, 29});
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Durations); ++Index)
    {
        auto* Button = ICSleepUI::Button(Tree, DurationButtons[Index], false);
        auto* Labels = Tree.ConstructWidget<UVerticalBox>();
        auto* ContentSlot = CastChecked<UButtonSlot>(Button->AddChild(Labels));
        ContentSlot->SetHorizontalAlignment(HAlign_Fill);
        ContentSlot->SetVerticalAlignment(VAlign_Center);
        ContentSlot->SetPadding(FMargin(2, 0, 2, 10));
        auto* Duration = Caption(Tree, NAME_None, ICText::FormatText(TEXT("Sleep_Hours"), Durations[Index] / 60), 24, SleepInk);
        Labels->AddChildToVerticalBox(Duration)->SetPadding(FMargin(0, 0, 0, 1));
        Labels->AddChildToVerticalBox(Caption(Tree, WakeLabels[Index],
            ICText::FormatText(TEXT("Sleep_WakeTime"), Clock(1350 + Durations[Index])), 16, SleepMutedInk, false));
        Place(*Choices, Button, {565. + 160. * Index, 440}, {150, 88});
    }
    AddSingleAction(Tree, *Choices, TEXT("BTN_SleepCancel"), ICText::Get(TEXT("Save_Cancel")), {747, 544}, {106, 47});
    const auto* Path = TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_SleepConfirm.WBP_IC_SleepConfirm_C");
    if (auto* Class = LoadClass<UUserWidget>(nullptr, Path))
        Pages->AddChild(Tree.ConstructWidget<UUserWidget>(Class, TEXT("SleepConfirmation")));
}

void UICSleepChoiceWidget::BuildConfirmLayout(UWidgetTree& Tree)
{
    using namespace ICSleepUI;
    auto* Canvas = Tree.ConstructWidget<UCanvasPanel>();
    Tree.RootWidget = Canvas;
    PaintDialog(Tree, *Canvas, {511, 269}, {578, 362}, 318);
    Place(*Canvas, Caption(Tree, TEXT("TXT_SleepQuestion"), ICText::FormatText(TEXT("Sleep_ConfirmHours"), 8), 32, SleepInk),
        {528, 385}, {544, 45});
    Place(*Canvas, Caption(Tree, TEXT("TXT_SleepConfirmWake"), ICText::FormatText(TEXT("Sleep_ExpectedWake"), Clock(390)), 19, SleepMutedInk, false),
        {528, 433}, {544, 30});
    AddSingleAction(Tree, *Canvas, TEXT("BTN_SleepConfirm"), ICText::Get(TEXT("Menu_Confirm")), {675, 480}, {118, 47}, true);
    AddSingleAction(Tree, *Canvas, TEXT("BTN_SleepBack"), ICText::Get(TEXT("Save_Cancel")), {807, 480}, {118, 47});
}

UICSleepChoiceWidget* UICSleepChoiceWidget::Open(AICPlayerController& Player, TFunction<void(int32)> Callback)
{
    const auto* Path = TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_SleepChoice.WBP_IC_SleepChoice_C");
    auto* Type = LoadClass<UICSleepChoiceWidget>(nullptr, Path);
    auto* Widget = Type ? CreateWidget<UICSleepChoiceWidget>(&Player, Type) : nullptr;
    auto* Manager = Widget ? ICSleepUI::UI(*Widget) : nullptr;
    if (!Manager || !Widget->GetWidgetFromName(TEXT("SleepConfirmation"))) return nullptr;
    Widget->SetIsFocusable(true);
    Widget->RefreshTimes();
    if (!Manager->OpenScreen(Widget, true, 180)) return nullptr;
    Widget->OnFinished = MoveTemp(Callback);
    Widget->SetConfirmationVisible(false);
    return Widget;
}

void UICSleepChoiceWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Sleep4"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::ChooseFourHours);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Sleep6"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::ChooseSixHours);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Sleep8"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::ChooseEightHours);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_SleepCancel"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::CancelChoice);
    if (auto* Panel = Cast<UUserWidget>(GetWidgetFromName(TEXT("SleepConfirmation"))))
    {
        if (auto* Button = Cast<UButton>(Panel->GetWidgetFromName(TEXT("BTN_SleepConfirm"))))
            Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Confirm);
        if (auto* Button = Cast<UButton>(Panel->GetWidgetFromName(TEXT("BTN_SleepBack"))))
            Button->OnClicked.AddUniqueDynamic(this, &ThisClass::BackToChoices);
    }
}

void UICSleepChoiceWidget::RefreshTimes()
{
    using namespace ICSleepUI;
    const auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    const auto* Time = PC ? PC->GetTime() : nullptr;
    const double Now = Time ? Time->GetClock().GameMinute : 0.;
    SetText(*this, TEXT("TXT_SleepCurrent"), ICText::FormatText(TEXT("Sleep_CurrentTime"), Clock(Now)));
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Durations); ++Index)
        SetText(*this, WakeLabels[Index], ICText::FormatText(TEXT("Sleep_WakeTime"), Clock(Now + Durations[Index])));
    if (auto* Panel = Cast<UUserWidget>(GetWidgetFromName(TEXT("SleepConfirmation"))))
    {
        SetText(*Panel, TEXT("TXT_SleepQuestion"), ICText::FormatText(TEXT("Sleep_ConfirmHours"), SelectedMinutes / 60));
        SetText(*Panel, TEXT("TXT_SleepConfirmWake"), ICText::FormatText(TEXT("Sleep_ExpectedWake"), Clock(Now + SelectedMinutes)));
    }
}

void UICSleepChoiceWidget::SetConfirmationVisible(bool bConfirm)
{
    if (auto* Switcher = Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("SleepPages"))))
        Switcher->SetActiveWidgetIndex(bConfirm ? 1 : 0);
    auto* Panel = bConfirm ? Cast<UUserWidget>(GetWidgetFromName(TEXT("SleepConfirmation"))) : this;
    const int32 PreviousChoice = SelectedMinutes == 240 ? 0 : SelectedMinutes == 480 ? 2 : 1;
    const FName FocusName = bConfirm ? FName(TEXT("BTN_SleepConfirm")) : ICSleepUI::DurationButtons[PreviousChoice];
    if (auto* Focus = Panel ? Panel->GetWidgetFromName(FocusName) : nullptr)
        Focus->SetUserFocus(GetOwningPlayer());
}

void UICSleepChoiceWidget::Choose(int32 Minutes)
{
    if (!OnFinished || SelectedMinutes != 0 || (Minutes != 240 && Minutes != 360 && Minutes != 480)) return;
    SelectedMinutes = Minutes;
    RefreshTimes();
    SetConfirmationVisible(true);
}

void UICSleepChoiceWidget::BackToChoices()
{
    if (!OnFinished || SelectedMinutes == 0) return;
    SetConfirmationVisible(false);
    SelectedMinutes = 0;
    RefreshTimes();
}

void UICSleepChoiceWidget::Confirm()
{
    if (SelectedMinutes > 0) Finish(SelectedMinutes);
}

void UICSleepChoiceWidget::Close()
{
    Finish(0);
}

void UICSleepChoiceWidget::Finish(int32 Minutes)
{
    if (!OnFinished) return;
    auto Finished = MoveTemp(OnFinished);
    if (auto* Manager = ICSleepUI::UI(*this)) Manager->CloseScreen(this);
    Finished(Minutes);
}

void UICSleepChoiceWidget::NativeDestruct()
{
    if (auto Finished = MoveTemp(OnFinished)) Finished(0);
    Super::NativeDestruct();
}

FReply UICSleepChoiceWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (!Event.IsRepeat() && (Event.GetKey() == EKeys::Escape || UICGameUserSettings::IsGamepadBackKey(Event.GetKey())))
    {
        if (SelectedMinutes > 0) BackToChoices();
        else Close();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry, Event);
}
