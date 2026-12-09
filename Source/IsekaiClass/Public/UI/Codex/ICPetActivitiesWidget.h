#pragma once

#include "Blueprint/UserWidget.h"
#include "ICPetActivitiesWidget.generated.h"

class UComboBoxString;
class UTextBlock;
class UVerticalBox;
class UButton;
class UEditableTextBox;
class UImage;
class UBorder;
class AICPetEssenceCombiner;
class UWidgetTree;

enum class EICPetPanel : uint8 { Tracking, Breeding, Skills, Equipment, Synthesis };

UCLASS(Blueprintable)
class ISEKAICLASS_API UICPetActivitiesWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    static void BuildLayout(UWidgetTree* Tree);
    static UICPetActivitiesWidget* Create(APlayerController* Controller, EICPetPanel Mode);
    void SetFence(FGuid ID);
    void SetCompanion(FName ID);
    void RefreshChoices();
    void SetCombiner(AICPetEssenceCombiner* Actor);

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    void ApplyPresentation();
    void PresentFrame();
    bool CanUseRanch() const;
    void OpenRanchPage(EICPetPanel Page);
    UFUNCTION() void Primary();
    UFUNCTION() void Secondary();
    UFUNCTION() void Care();
    UFUNCTION() void FarmWork();
    UFUNCTION() void Close();
    UFUNCTION() void Release();
    UFUNCTION() void ConfirmRelease();
    UFUNCTION() void DismissNotice();
    void ShowNotice(FText Message,bool bConfirm=false);
    UFUNCTION() UWidget* ChoiceLabel(FString Value);
    FText Text(const TCHAR* Korean) const;

    UPROPERTY(Transient) TObjectPtr<UTextBlock> Heading;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Detail;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Feedback;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PrimaryLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SecondaryLabel;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> First;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> Second;
    UPROPERTY(Transient) TObjectPtr<UEditableTextBox> NameBox;
    UPROPERTY(Transient) TObjectPtr<UButton> PrimaryButton;
    UPROPERTY(Transient) TObjectPtr<UButton> SecondaryButton;
    UPROPERTY(Transient) TObjectPtr<UButton> CloseButton;
    UPROPERTY(Transient) TObjectPtr<UButton> CareButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> CareLabel;
    UPROPERTY(Transient) TObjectPtr<UButton> FarmButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> FarmLabel;
    UPROPERTY(Transient) TObjectPtr<UButton> ReleaseButton;
    UPROPERTY(Transient) TObjectPtr<UButton> ConfirmButton;
    UPROPERTY(Transient) TObjectPtr<UBorder> Notice;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> NoticeText;
    UPROPERTY(Transient) TObjectPtr<UImage> Portrait;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> RosterCount;
    UPROPERTY(Transient) TWeakObjectPtr<AICPetEssenceCombiner> Combiner;
    int32 PendingRelease=INDEX_NONE;
    EICPetPanel Mode = EICPetPanel::Tracking;
    FGuid Fence;
    FName Member;
    TArray<int32> Pets;
    TArray<FName> IDs;
    double NextRefresh = 0;
};
