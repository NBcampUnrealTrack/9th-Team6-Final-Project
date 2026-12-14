// NPC 관련 마을 납부 요청과 비용을 보여 주는 화면입니다.
// 사용자가 확정하면 실제 거래 처리에 요청을 전달합니다.

#pragma once

#include "Blueprint/UserWidget.h"
#include "ICNPCVillagePaymentWidget.generated.h"

class UButton;
class UTextBlock;
struct FICWorldState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICNPCVillagePaymentClosed, const FText&, Message);

UCLASS(Abstract, Blueprintable)
class ISEKAICLASS_API UICNPCVillagePaymentWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(bool bRepayLoan, int32 PlotTier);
    void FocusCancel();
    UPROPERTY() FICNPCVillagePaymentClosed OnClosed;

protected:
    virtual void NativeOnInitialized() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> PaymentTitle;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> PaymentBalance;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> PaymentAmount;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> PaymentNotice;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> PaymentSubmitLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> PaymentLess;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> PaymentMore;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> PaymentSubmit;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> PaymentCancel;

    bool bLoan = false;
    bool bBusy = false;
    bool bFinished = false;
    int32 ExpectedTier = INDEX_NONE;
    int32 ChosenAmount = 0;

    static int32 GetMaximumRepayment(const FICWorldState& World);
    void ChangeAmount(int32 Direction);
    void RefreshPayment();
    UFUNCTION() void DecreaseAmount();
    UFUNCTION() void IncreaseAmount();
    UFUNCTION() void Submit();
    UFUNCTION() void Cancel();
};
