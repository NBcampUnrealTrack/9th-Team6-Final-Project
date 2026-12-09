#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICDialogueEntryWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICDialogueEntryPressed, FName, EntryID);

UCLASS(Blueprintable)
class ISEKAICLASS_API UICDialogueEntryWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetEntry(FName InEntryID, const FText& InLabel, bool IsEnabled = true, bool bFullSizeRibbon = false);
    UFUNCTION(BlueprintPure, Category="IC|Dialogue") FText GetEntryText() const;
    UFUNCTION(BlueprintCallable, Category="IC|Dialogue") void FocusEntry();
    bool CanSelectEntry() const;
    bool HasEntryFocus() const;
    FName GetEntryID() const { return EntryID; }
    void ActivateEntry();
    void SetSelected(bool Selected, bool bUserNavigated = false);
    UPROPERTY(BlueprintReadOnly, Category="IC|Dialogue") bool bSelected = false;

    UPROPERTY(BlueprintAssignable, Category="IC|Dialogue")
    FICDialogueEntryPressed OnEntryPressed;
    UPROPERTY(BlueprintAssignable, Category="IC|Dialogue") FICDialogueEntryPressed OnEntryFocused;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual void NativeOnAddedToFocusPath(const FFocusEvent& FocusEvent) override;

private:
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UButton> EntryButton;

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UTextBlock> EntryLabel;

    FName EntryID;
    FLinearColor InkColor = FLinearColor::FromSRGBColor(FColor(73, 54, 87));
    FLinearColor HighlightTint = FLinearColor::FromSRGBColor(FColor(135, 118, 161));
    bool bButtonHovered = false;
    bool bButtonPressed = false;
    bool bUserSelected = false;

    void RefreshAppearance();
    UFUNCTION()
    void HandleClicked();
    UFUNCTION() void HandlePressed();
    UFUNCTION() void HandleReleased();
    UFUNCTION() void HandleUnhovered();
};
