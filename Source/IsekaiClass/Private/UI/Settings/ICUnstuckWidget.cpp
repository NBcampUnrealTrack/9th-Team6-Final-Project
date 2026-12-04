#include "UI/Settings/ICUnstuckWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/Controller/ICPlayerController.h"
#include "Debug/ICLog.h"
#include "Engine/LocalPlayer.h"
#include "HAL/PlatformTime.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Settings/ICGameUserSettings.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "World/Warp/ICPartyWarpComponent.h"

namespace
{
constexpr int32 CountdownSeconds = 10;
}

void UICUnstuckWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetIsFocusable(true);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_UnstuckCancel"))))
        Button->OnClicked.AddDynamic(this, &ThisClass::Cancel);
}

void UICUnstuckWidget::NativeConstruct()
{
    Super::NativeConstruct();
    Deadline = FPlatformTime::Seconds() + CountdownSeconds;
    SetCountdown(CountdownSeconds);
}

void UICUnstuckWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
    Super::NativeTick(Geometry, DeltaSeconds);
    auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    if (!PC || PC->Menu != TEXT("Settings") || PC->IsDead())
    {
        Cancel();
        return;
    }
    if (Deadline <= 0.0) return;

    const double Remaining = Deadline - FPlatformTime::Seconds();
    SetCountdown(FMath::Clamp(FMath::CeilToInt(Remaining), 0, CountdownSeconds));
    if (auto* Progress = Cast<UProgressBar>(GetWidgetFromName(TEXT("BAR_Unstuck"))))
        Progress->SetPercent(FMath::Clamp(Remaining / CountdownSeconds, 0.0, 1.0));
    if (Remaining > 0.0) return;

    auto* Player = Cast<AICPlayerCharacter>(PC->GetPawn());
    FString Reason;
    if (!Player || !Player->PartyWarp || !Player->PartyWarp->RecoverToHome(Reason))
    {
        Deadline = 0.0;
        UE_LOG(LogICWorldState, Warning, TEXT("[Warp.HomeRecoveryFailed] %s"), *Reason);
        if (auto* Message = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_UnstuckDestination"))))
            Message->SetText(ICFrontendLayout::Text(TEXT("UnstuckFailed")));
        if (auto* Progress = GetWidgetFromName(TEXT("BAR_Unstuck"))) Progress->SetVisibility(ESlateVisibility::Collapsed);
        if (auto* Time = GetWidgetFromName(TEXT("TXT_UnstuckSeconds"))) Time->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    Cancel();
    PC->SetMenu(TEXT(""));
    PC->AutoSavePlayer();
}

FReply UICUnstuckWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    const FKey Key = Event.GetKey();
    if (!Event.IsRepeat() && (Key == EKeys::Escape || Key == EKeys::Enter || Key == EKeys::F ||
        UICGameUserSettings::IsGamepadBackKey(Key) || UICGameUserSettings::IsGamepadAcceptKey(Key)))
        Cancel();
    return FReply::Handled();
}

void UICUnstuckWidget::Cancel()
{
    Deadline = 0.0;
    if (auto* LocalPlayer = GetOwningLocalPlayer())
        if (auto* UI = LocalPlayer->GetSubsystem<UICUIManagerSubsystem>())
            UI->CloseScreen(this);
}

void UICUnstuckWidget::SetCountdown(int32 Seconds)
{
    if (ShownSeconds == Seconds) return;
    ShownSeconds = Seconds;
    if (auto* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_UnstuckSeconds"))))
        Text->SetText(FText::Format(ICFrontendLayout::Text(TEXT("UnstuckSeconds")), FText::AsNumber(Seconds)));
}

void UICUnstuckWidget::BuildLayout(UWidgetTree* Tree)
{
    auto* Shade = Tree->ConstructWidget<UBorder>();
    Shade->SetBrushColor(FLinearColor(.007f, .013f, .024f, .83f));
    Shade->SetHorizontalAlignment(HAlign_Center);
    Shade->SetVerticalAlignment(VAlign_Center);
    Tree->RootWidget = Shade;

    auto* Width = Tree->ConstructWidget<USizeBox>();
    Width->SetWidthOverride(480);
    Shade->SetContent(Width);
    auto* Card = Tree->ConstructWidget<UBorder>();
    Card->SetBrush(ICUITheme::PanelBrush());
    Card->SetBrushColor(FLinearColor(.021f, .036f, .053f));
    Card->SetPadding(FMargin(36));
    Width->SetContent(Card);
    auto* Content = Tree->ConstructWidget<UVerticalBox>();
    Card->SetContent(Content);

    const auto MakeLabel = [Tree](FName Name, const FText& Value, int32 Size, FLinearColor Color)
    {
        auto* Label = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
        Label->SetText(Value);
        Label->SetFont(ICFrontendLayout::Font(Size, Size >= 26));
        Label->SetColorAndOpacity(Color);
        Label->SetJustification(ETextJustify::Center);
        Label->SetAutoWrapText(true);
        return Label;
    };
    Content->AddChildToVerticalBox(MakeLabel(TEXT("TXT_UnstuckTitle"), ICFrontendLayout::Text(TEXT("Unstuck")), 28, FLinearColor(.92f, .94f, .96f)));
    Content->AddChildToVerticalBox(MakeLabel(TEXT("TXT_UnstuckDestination"), ICFrontendLayout::Text(TEXT("UnstuckDestination")), 16,
        FLinearColor(.58f, .69f, .76f)))->SetPadding(FMargin(0, 8, 0, 18));
    const FText InitialTime = FText::Format(ICFrontendLayout::Text(TEXT("UnstuckSeconds")), FText::AsNumber(CountdownSeconds));
    Content->AddChildToVerticalBox(MakeLabel(TEXT("TXT_UnstuckSeconds"), InitialTime, 48,
        FLinearColor(.58f, .9f, 1.f)))->SetPadding(FMargin(0, 0, 0, 10));

    auto* Progress = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("BAR_Unstuck"));
    Progress->SetPercent(1.f);
    Progress->SetFillColorAndOpacity(FLinearColor(.42f, .81f, .95f));
    Content->AddChildToVerticalBox(Progress)->SetPadding(FMargin(0, 0, 0, 24));

    auto* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_UnstuckCancel"));
    Button->AddChild(MakeLabel(TEXT("TXT_UnstuckCancel"), ICFrontendLayout::Text(TEXT("UnstuckCancel")), 18, FLinearColor(.92f, .94f, .96f)));
    auto* Slot = Content->AddChildToVerticalBox(Button);
    Slot->SetHorizontalAlignment(HAlign_Center);
}
