// 제작과 생활 기능에 쓰는 여러 위젯·버튼의 화면 동작을 구현합니다.
// 생활 시스템의 상태를 화면에 반영하고 사용자의 선택을 실제 요청으로 연결합니다.

#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "UI/Framework/ICActionButtonWidget.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICLifeWidgets.generated.h"
class UWidgetTree;
class AICPlayerController;
class AICLifeActor;
struct FICSleepSummary;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICLifeChoice,int32,Index);

UCLASS()
class ISEKAICLASS_API UICLifeChoiceButton : public UICActionButtonWidget
{
    GENERATED_BODY()
public:
    int32 Choice=0;
    UPROPERTY() FICLifeChoice OnChoice;
    void Configure(int32 Index,FText Caption);
    UFUNCTION() void Choose(){OnChoice.Broadcast(Choice);}
};
UCLASS(Blueprintable)
class ISEKAICLASS_API UICSleepFadeWidget : public UUserWidget
{
    GENERATED_BODY()
public: static bool BuildLayout(UWidgetTree* Tree);
protected: virtual void NativeOnInitialized() override;
};

UCLASS(Blueprintable)
class ISEKAICLASS_API UICSleepSummaryWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    static void BuildLayout(UWidgetTree* Tree);
    static UICSleepSummaryWidget* Show(AICPlayerController& Player, const FICSleepSummary& Summary);
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
private:
    double DismissAt = 0;
};
UCLASS(Blueprintable)
class ISEKAICLASS_API UICSleepChoiceWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    static UICSleepChoiceWidget* Open(AICPlayerController& Player, TFunction<void(int32)> Callback);
    static void BuildChoiceLayout(UWidgetTree& Tree);
    static void BuildConfirmLayout(UWidgetTree& Tree);
    void Close();
    UFUNCTION(BlueprintCallable, Category="Sleep") void Choose(int32 Minutes);
    UFUNCTION(BlueprintCallable, Category="Sleep") void Confirm();
    UFUNCTION(BlueprintCallable, Category="Sleep") void BackToChoices();
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeDestruct() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
private:
    TFunction<void(int32)> OnFinished;
    int32 SelectedMinutes = 0;
    void RefreshTimes();
    void SetConfirmationVisible(bool bConfirm);
    void Finish(int32 Minutes);
    UFUNCTION() void ChooseFourHours() { Choose(240); }
    UFUNCTION() void ChooseSixHours() { Choose(360); }
    UFUNCTION() void ChooseEightHours() { Choose(480); }
    UFUNCTION() void CancelChoice() { Close(); }
};
UCLASS(Blueprintable)
class ISEKAICLASS_API UICSeedPickerWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    static bool Open(AICPlayerController* Player,AICLifeActor* Plot);
    static bool BuildLayout(UWidgetTree* Tree);
    UFUNCTION(BlueprintCallable) void PickSeed(int32 Index);
    UFUNCTION(BlueprintCallable) void ClosePicker();
protected:
    virtual void NativeOnInitialized() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
private:
    TWeakObjectPtr<AICLifeActor> Target;
    TArray<FName> CropIDs;
    int32 Selected=0;
    void Refresh();
};
UCLASS(Blueprintable)
class ISEKAICLASS_API UICShopWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    static bool Open(AICPlayerController* Player,FName ServiceID);
    static bool BuildLayout(UWidgetTree* Tree);
    static bool BuildItemRowLayout(UWidgetTree& Tree);
    UFUNCTION(BlueprintCallable) void SelectTab(bool Sell);
    UFUNCTION(BlueprintCallable) void ItemPicked(int32 Index);
    UFUNCTION(BlueprintCallable) bool SubmitCart();
    UFUNCTION(BlueprintCallable) void CloseShop();
    UPROPERTY(BlueprintReadOnly) TArray<FICItemAmount> Cart;
    UPROPERTY(BlueprintReadOnly) bool bSelling=false;
protected:
    virtual void NativeOnInitialized() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
private:
    // WBP_IC_Shop의 Class Defaults. 행 내부는 WBP_IC_ShopItemRow의 Designer에서 수정한다.
    UPROPERTY(EditDefaultsOnly, Category="IC|Shop|Layout")
    FMargin EntryPadding = FMargin(0, 0, 5, 5);
    FName Service;
    TArray<FName> Items;
    TMap<FName,int32> Prices;
    int32 Selected=0;
    bool bSubmitting=false;
    void Refresh();
    UFUNCTION() void BuyTab(){SelectTab(false);}
    UFUNCTION() void SellTab(){SelectTab(true);}
    UFUNCTION() void Checkout(){SubmitCart();}
};
