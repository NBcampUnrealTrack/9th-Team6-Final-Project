// 가방에서 NPC에게 줄 선물을 고르는 위젯입니다.
// 선택한 품목을 실제 선물 처리에 전달하고 결과나 사용 불가 조건을 보여 줍니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICNPCGiftWidget.generated.h"

class AICNPCBase;
class UICInventorySlotWidget;
class UICWorldStateSubsystem;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICGiftPickerClosed, const FText&, Message);

/** Inventory grid for choosing a gift and confirming before consumption. */
UCLASS(Blueprintable)
class ISEKAICLASS_API UICNPCGiftWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    static constexpr int32 GridColumns = 5;
    static constexpr int32 SlotsPerPage = 10;
    void OpenForNPC(AICNPCBase* InNPC);
    UFUNCTION(BlueprintCallable, Category="IC|Dialogue") void ClosePicker();
    UFUNCTION(BlueprintPure, Category="IC|Dialogue") FName GetSelectedItemID() const { return SelectedID; }
    UPROPERTY(BlueprintReadOnly, Category="IC|Dialogue") bool bConfirming=false;
    UPROPERTY(BlueprintAssignable, Category="IC|Dialogue") FICGiftPickerClosed OnClosed;
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaSeconds) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
private:
    UPROPERTY(Transient) TObjectPtr<AICNPCBase> NPC;
    UPROPERTY(Transient) TObjectPtr<UICWorldStateSubsystem> BoundState;
    UPROPERTY(Transient) TArray<TObjectPtr<UICInventorySlotWidget>> Cells;
    TArray<FName> ItemIDs;
    TMap<FName,int32> Counts;
    FName SelectedID;
    FName PendingID,PendingNPC;
    int32 SelectedIndex=0;
    int32 PageIndex=0;
    bool bFocusPending=false,bSubmitting=false,bClosed=false;
    bool bShowingReceipt=false;
    int32 GetPageCount() const;
    void ChangePage(int32 Direction);
    void Select(int32 Index);
    void MoveSelection(int32 Horizontal,int32 Vertical);
    void RefreshPresentation();
    void Finish(const FText& Message);
    UFUNCTION() void RefreshItems();
    UFUNCTION() void ItemPicked(int32 Index);
    UFUNCTION() void PreviousPage();
    UFUNCTION() void NextPage();
    UFUNCTION() void ConfirmSelection();
    UFUNCTION() void ResolveGift(bool Accept);
    UFUNCTION() void AcknowledgeGiftReceipt(bool bAccepted);
};
