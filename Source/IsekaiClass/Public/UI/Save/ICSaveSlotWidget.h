// 저장 목록에서 한 슬롯의 이름, 진행과 미리보기를 표시합니다.
// 클릭한 슬롯 ID를 부모 저장 화면의 동작으로 전달합니다.

#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "World/State/ICWorldStateTypes.h"
#include "ICSaveSlotWidget.generated.h"
class UButton;
class UTextBlock;
class UTexture2D;
class UImage;
class UWidgetSwitcher;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICSlotPicked, int32, SlotIndex);
/** The list owns keyboard and stick navigation; rows remain pointer-clickable. */
UCLASS()
class ISEKAICLASS_API UICSaveRowButton : public UButton
{
    GENERATED_BODY()
public:
    UICSaveRowButton(const FObjectInitializer& Initializer) : Super(Initializer) { InitIsFocusable(false); }
};

UCLASS(Blueprintable)
class ISEKAICLASS_API UICSaveSlotWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    int32 GetSlotIndex() const { IC_TRACE_FUNCTION();return SlotIndex; }
    UPROPERTY(BlueprintAssignable) FICSlotPicked OnSlotPicked;
    void Configure(int32 InSlot, const FText& InLabel);
    void SetSelected(bool bSelected);
    void SetDesignPreviewSelected(bool bSelected) { bDesignPreviewSelected = bSelected; }
    void ConfigureData(const FICSaveSlotInfo& InInfo, const TMap<FName, TObjectPtr<UTexture2D>>& Portraits,
                       UTexture2D* InThumbnail = nullptr);
protected:
    virtual void NativePreConstruct() override;
    virtual void NativeConstruct() override;
    UPROPERTY(EditAnywhere, Category="IC|Designer Preview") bool bDesignPreviewSelected = true;
    UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UWidgetSwitcher> SaveCardLayout;
    UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional)) TObjectPtr<UButton> IC_SaveSlot_Button;
    UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional)) TObjectPtr<UTextBlock> IC_SaveSlot_Label;
    UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional)) TObjectPtr<UImage> IC_SaveSlot_Party0;
    UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional)) TObjectPtr<UImage> IC_SaveSlot_Party1;
    UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional)) TObjectPtr<UImage> IC_SaveSlot_Party2;
    UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional)) TObjectPtr<UImage> IC_SaveSlot_Party3;
    UPROPERTY(EditDefaultsOnly, Category="IC|Slot Images") TObjectPtr<UTexture2D> IC_Load_Slot_Normal;
    UPROPERTY(EditDefaultsOnly, Category="IC|Slot Images") TObjectPtr<UTexture2D> IC_Load_Slot_Hover;
    UPROPERTY(EditDefaultsOnly, Category="IC|Slot Images") TObjectPtr<UTexture2D> IC_Load_Slot_Pressed;
    UPROPERTY(EditDefaultsOnly, Category="IC|Slot Images") TObjectPtr<UTexture2D> IC_Load_Slot_Selected;
    UFUNCTION(BlueprintImplementableEvent) void OnSelectionChanged(bool bSelected);
private:
    int32 SlotIndex = INDEX_NONE;
    FText Label;
    bool bIsSelected = false;
    UPROPERTY() FICSaveSlotInfo Info;
    UPROPERTY() TMap<FName, TObjectPtr<UTexture2D>> PortraitTextures;
    UPROPERTY() TObjectPtr<UTexture2D> Thumbnail;
    void ApplyData();
    void UpdateCard();
    UFUNCTION() void HandleClicked();
};
