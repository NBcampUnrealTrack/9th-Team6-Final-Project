// 플레이어가 지형에 끼었을 때 복귀 위치를 선택하고 요청하는 화면입니다.
// 이동이 준비될 때 로딩 표시를 갱신하고 완료 후 플레이 화면으로 돌아갑니다.

#include "UI/Settings/ICUnstuckWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Text/ICLocalization.h"
#include "Debug/ICLog.h"
#include "Engine/LocalPlayer.h"
#include "HAL/PlatformTime.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "World/Warp/ICPartyWarpComponent.h"
#include "World/Streaming/ICDestinationStreaming.h"

namespace
{
constexpr int32 CountdownSeconds = 10;
constexpr double MinLoadingSeconds = .45;
constexpr double DestinationTimeoutSeconds = 30.0;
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
    CountdownTicker = FTSTicker::GetCoreTicker().AddTicker(
        FTickerDelegate::CreateUObject(this, &ThisClass::UpdateCountdown));
}

void UICUnstuckWidget::NativeDestruct()
{
    FTSTicker::RemoveTicker(CountdownTicker);
    CountdownTicker.Reset();
    ClearDestination();
    Super::NativeDestruct();
}

bool UICUnstuckWidget::UpdateCountdown(float)
{
    auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    if (!PC || PC->Menu != TEXT("Settings") || PC->IsDead() || !GetParent())
    {
        Cancel();
        return false;
    }
    if (Deadline <= 0.0) return false;

    const double Now = FPlatformTime::Seconds();
    const double Remaining = Deadline - Now;
    SetCountdown(FMath::Clamp(FMath::CeilToInt(Remaining), 0, CountdownSeconds));
    if (auto* Progress = Cast<UProgressBar>(GetWidgetFromName(TEXT("BAR_Unstuck"))))
        Progress->SetPercent(FMath::Clamp(Remaining / CountdownSeconds, 0.0, 1.0));
    if (Remaining > 0.0) return true;

    auto* Player = Cast<AICPlayerCharacter>(PC->GetPawn());
    FString Reason;
    auto* Warp = Player ? Player->PartyWarp.Get() : nullptr;
    if (!Warp)
    {
        ShowFailure(TEXT("Player warp component unavailable"));
        return false;
    }
    if (LoadingStartedAt <= 0.0)
    {
        if (GetWorld()->IsPartitionedWorld())
        {
            FVector Location;
            if (!Warp->GetHomeRecoveryLocation(Location))
            {
                ShowFailure(TEXT("Home recovery destination unavailable"));
                return false;
            }
            Destination = MakeShared<FICDestinationStreaming>(GetWorld(), Location, false);
            if (auto* Local = GetOwningLocalPlayer())
                Local->GetSubsystem<UICUIManagerSubsystem>()->SetScreenPreparingWorld(this, true);
        }
        LoadingStartedAt = Now;
        LoadingShownFrame = GFrameCounter;
        SetLoadingVisible(true);
        return true;
    }
    // Give Slate time to show the loading cover, including when the home cells are already active.
    if (Now - LoadingStartedAt < MinLoadingSeconds || GFrameCounter - LoadingShownFrame < 2) return true;
    if (Destination && !Destination->IsReady())
    {
        if (Now - LoadingStartedAt < DestinationTimeoutSeconds) return true;
        ShowFailure(TEXT("Home recovery destination streaming timed out"));
        return false;
    }
    if (!Warp->RecoverToHome(Reason, Destination.IsValid()))
    {
        ShowFailure(Reason);
        return false;
    }

    Cancel();
    PC->SetMenu(TEXT(""));
    PC->AutoSavePlayer();
    return false;
}

void UICUnstuckWidget::ClearDestination()
{
    Destination.Reset();
    LoadingStartedAt = 0.0;
    if (auto* Local = GetOwningLocalPlayer())
        Local->GetSubsystem<UICUIManagerSubsystem>()->SetScreenPreparingWorld(this, false);
}

void UICUnstuckWidget::SetLoadingVisible(bool bLoading)
{
    if (auto* Loading = Cast<UBorder>(GetWidgetFromName(TEXT("UnstuckLoading"))))
    {
        if (bLoading && !Loading->GetContent())
        {
            auto* LoadingClass = LoadClass<UUserWidget>(nullptr,
                TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_LoadingMovie.WBP_IC_LoadingMovie_C"));
            if (auto* Cover = LoadingClass ? CreateWidget<UUserWidget>(GetOwningPlayer(), LoadingClass) : nullptr)
            {
                Loading->SetContent(Cover);
                if (auto* Status = Cast<UTextBlock>(Cover->GetWidgetFromName(TEXT("TXT_Loading"))))
                    Status->SetText(ICLocalization::Localize(ICFrontendLayout::Text(TEXT("UnstuckPreparing"))));
            }
        }
        Loading->SetVisibility(bLoading ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        if (auto* Countdown = GetWidgetFromName(TEXT("UnstuckCountdown")))
            Countdown->SetVisibility(bLoading ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    }
}

void UICUnstuckWidget::ShowFailure(const FString& Reason)
{
    Deadline = 0.0;
    ClearDestination();
    SetLoadingVisible(false);
    UE_LOG(LogICWorldState, Warning, TEXT("[Warp.HomeRecoveryFailed] %s"), *Reason);
    if (auto* Message = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_UnstuckDestination"))))
        Message->SetText(ICFrontendLayout::Text(TEXT("UnstuckFailed")));
    if (auto* Progress = GetWidgetFromName(TEXT("BAR_Unstuck"))) Progress->SetVisibility(ESlateVisibility::Collapsed);
    if (auto* Time = GetWidgetFromName(TEXT("TXT_UnstuckSeconds"))) Time->SetVisibility(ESlateVisibility::Collapsed);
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
    ClearDestination();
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
    auto* Overlay = Tree->ConstructWidget<UOverlay>();
    Tree->RootWidget = Overlay;
    auto* Shade = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("UnstuckCountdown"));
    Shade->SetBrushColor(FLinearColor(.007f, .013f, .024f, .83f));
    Shade->SetHorizontalAlignment(HAlign_Center);
    Shade->SetVerticalAlignment(VAlign_Center);
    auto* ShadeSlot = Overlay->AddChildToOverlay(Shade);
    ShadeSlot->SetHorizontalAlignment(HAlign_Fill);
    ShadeSlot->SetVerticalAlignment(VAlign_Fill);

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

    auto* Loading = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("UnstuckLoading"));
    Loading->SetBrushColor(FLinearColor::Black);
    Loading->SetPadding(FMargin(0));
    Loading->SetHorizontalAlignment(HAlign_Fill);
    Loading->SetVerticalAlignment(VAlign_Fill);
    Loading->SetVisibility(ESlateVisibility::Collapsed);
    auto* LoadingSlot = Overlay->AddChildToOverlay(Loading);
    LoadingSlot->SetHorizontalAlignment(HAlign_Fill);
    LoadingSlot->SetVerticalAlignment(VAlign_Fill);
}
