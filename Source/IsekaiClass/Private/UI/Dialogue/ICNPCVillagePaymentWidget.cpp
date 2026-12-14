// NPC 관련 마을 납부 요청과 비용을 보여 주는 화면입니다.
// 사용자가 확정하면 실제 거래 처리에 요청을 전달합니다.

#include "UI/Dialogue/ICNPCVillagePaymentWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Core/Controller/ICPlayerController.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Life/World/ICPlayerHouse.h"
#include "Quest/ICQuestSubsystem.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "UI/Framework/ICText.h"
#include "World/State/ICWorldStateSubsystem.h"

void UICNPCVillagePaymentWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetIsFocusable(true);
    PaymentLess->OnClicked.AddUniqueDynamic(this, &ThisClass::DecreaseAmount);
    PaymentMore->OnClicked.AddUniqueDynamic(this, &ThisClass::IncreaseAmount);
    PaymentSubmit->OnClicked.AddUniqueDynamic(this, &ThisClass::Submit);
    PaymentCancel->OnClicked.AddUniqueDynamic(this, &ThisClass::Cancel);
}

void UICNPCVillagePaymentWidget::Configure(bool bRepayLoan, int32 PlotTier)
{
    bLoan = bRepayLoan;
    ExpectedTier = PlotTier;
    ChosenAmount = bLoan ? UICQuestSubsystem::VillageLoanInstallment : AICPlayerHouse::PlotExpansionGold;
    PaymentTitle->SetText(ICText::Get(bLoan ? TEXT("VillagePaymentLoan")
        : ExpectedTier == 1 ? TEXT("VillagePaymentPlotFirst") : TEXT("VillagePaymentPlotSecond")));
    PaymentSubmitLabel->SetText(ICText::Get(bLoan ? TEXT("VillagePaymentSubmit") : TEXT("VillagePaymentBuild")));
    const auto AdjustVisibility = bLoan ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
    PaymentLess->SetVisibility(AdjustVisibility);
    PaymentMore->SetVisibility(AdjustVisibility);
    PaymentBalance->SetVisibility(bLoan ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    RefreshPayment();
}

int32 UICNPCVillagePaymentWidget::GetMaximumRepayment(const FICWorldState& World)
{
    constexpr int32 Step = UICQuestSubsystem::VillageLoanInstallment;
    return FMath::Clamp(World.Gold, 0, UICQuestSubsystem::GetVillageLoanBalance(World)) / Step * Step;
}

void UICNPCVillagePaymentWidget::RefreshPayment()
{
    const auto* Player = Cast<AICPlayerController>(GetOwningPlayer());
    const auto* State = Player ? Player->GetWorldState() : nullptr;
    const FICWorldState World = State ? State->ExportState() : FICWorldState();
    const int32 Balance = UICQuestSubsystem::GetVillageLoanBalance(World);
    const int32 Maximum = bLoan ? GetMaximumRepayment(World) : AICPlayerHouse::PlotExpansionGold;
    constexpr int32 Step = UICQuestSubsystem::VillageLoanInstallment;
    if (bLoan)
    {
        ChosenAmount = FMath::Clamp(ChosenAmount, Step, FMath::Max(Step, Maximum));
        PaymentBalance->SetText(FText::Format(ICText::Get(TEXT("VillagePaymentBalance")), FText::AsNumber(Balance)));
    }
    PaymentAmount->SetText(FText::Format(ICText::Get(TEXT("VillagePaymentAmount")), FText::AsNumber(ChosenAmount)));
    PaymentLess->SetIsEnabled(bLoan && ChosenAmount > Step);
    PaymentMore->SetIsEnabled(bLoan && ChosenAmount < Maximum);

    const bool bCurrent = State && World.bPlayerCreated && (bLoan ? Balance > 0
        : Balance == 0 && World.PlayerHouse.PlotTier == ExpectedTier && ExpectedTier < FICHouseBuildState::MaxPlotTier);
    const bool bEnoughGold = World.Gold >= ChosenAmount;
    PaymentSubmit->SetIsEnabled(bCurrent && bEnoughGold);
    PaymentNotice->SetText(bCurrent && !bEnoughGold
        ? FText::Format(ICText::Get(TEXT("VillagePaymentInsufficient")), FText::AsNumber(ChosenAmount))
        : FText::GetEmpty());
}

void UICNPCVillagePaymentWidget::FocusCancel()
{
    if (auto* Player = GetOwningPlayer()) PaymentCancel->SetUserFocus(Player);
}

void UICNPCVillagePaymentWidget::ChangeAmount(int32 Direction)
{
    if (!bLoan || bBusy || bFinished) return;
    ChosenAmount += Direction * UICQuestSubsystem::VillageLoanInstallment;
    RefreshPayment();
}

void UICNPCVillagePaymentWidget::DecreaseAmount() { ChangeAmount(-1); }
void UICNPCVillagePaymentWidget::IncreaseAmount() { ChangeAmount(1); }

void UICNPCVillagePaymentWidget::Submit()
{
    if (bBusy || bFinished || !PaymentSubmit->GetIsEnabled()) return;
    auto* Player = Cast<AICPlayerController>(GetOwningPlayer());
    if (!Player) return;
    TGuardValue<bool> Guard(bBusy, true);
    bool bPaid = false;
    if (bLoan)
    {
        if (auto* Quests = GetGameInstance()->GetSubsystem<UICQuestSubsystem>())
            bPaid = Quests->PayVillageLoan(*Player, ChosenAmount);
    }
    else
    {
        for (TActorIterator<AICPlayerHouse> House(GetWorld()); House; ++House)
        {
            bPaid = House->PurchasePlotTier(*Player, ExpectedTier);
            break;
        }
    }
    if (bPaid)
    {
        bFinished = true;
        OnClosed.Broadcast(Player->NoticeDisplayText);
        return;
    }
    RefreshPayment();
    if (PaymentNotice->GetText().IsEmpty()) PaymentNotice->SetText(ICText::Get(TEXT("VillagePaymentUnavailable")));
}

void UICNPCVillagePaymentWidget::Cancel()
{
    if (bBusy || bFinished) return;
    bFinished = true;
    OnClosed.Broadcast(FText::GetEmpty());
}

FReply UICNPCVillagePaymentWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    const FKey Key = Event.GetKey();
    if (Key == EKeys::Escape || UICGameUserSettings::IsGamepadBackKey(Key))
    {
        if (!Event.IsRepeat()) Cancel();
        return FReply::Handled();
    }
    if (bLoan && (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left ||
                  Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right))
    {
        if (!Event.IsRepeat()) ChangeAmount(Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left ? -1 : 1);
        return FReply::Handled();
    }
    if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up ||
        Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down)
    {
        if (auto* Player = GetOwningPlayer())
        {
            const bool bUp = Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up;
            (bUp && PaymentSubmit->GetIsEnabled() ? PaymentSubmit : PaymentCancel)->SetUserFocus(Player);
        }
        return FReply::Handled();
    }
    if (Key == EKeys::Enter || Key == EKeys::F || Key == EKeys::G || UICGameUserSettings::IsGamepadAcceptKey(Key))
    {
        auto* Player = GetOwningPlayer();
        if (!Event.IsRepeat() && Player)
        {
            if (PaymentSubmit->HasUserFocus(Player)) Submit();
            else if (PaymentLess->HasUserFocus(Player) && PaymentLess->GetIsEnabled()) DecreaseAmount();
            else if (PaymentMore->HasUserFocus(Player) && PaymentMore->GetIsEnabled()) IncreaseAmount();
            else Cancel();
        }
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry, Event);
}
