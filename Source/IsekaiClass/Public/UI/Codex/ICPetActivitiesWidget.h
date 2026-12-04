#pragma once

#include "Blueprint/UserWidget.h"
#include "ICPetActivitiesWidget.generated.h"

class UComboBoxString;
class UTextBlock;
class UVerticalBox;
class UButton;
class UEditableTextBox;

enum class EICPetPanel : uint8 { Tracking, Breeding, Skills, Equipment };

UCLASS(Blueprintable)
class ISEKAICLASS_API UICPetActivitiesWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    static UICPetActivitiesWidget* Create(APlayerController* Controller, EICPetPanel Mode);
    void SetFence(FGuid ID);
    void SetCompanion(FName ID);
    void RefreshChoices();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    void ApplyPresentation();
    UFUNCTION() void Primary();
    UFUNCTION() void Secondary();
    UFUNCTION() void Care();
    UFUNCTION() void FarmWork();
    UFUNCTION() void Close();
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
    UPROPERTY(Transient) TObjectPtr<UButton> FarmButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> FarmLabel;
    EICPetPanel Mode = EICPetPanel::Tracking;
    FGuid Fence;
    FName Member;
    TArray<int32> Pets;
    TArray<FName> IDs;
    double NextRefresh = 0;
};
