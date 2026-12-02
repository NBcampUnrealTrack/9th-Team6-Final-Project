#pragma once

#include "CoreMinimal.h"
#include "Components/ComboBoxString.h"
#include "Life/World/ICHouseBuildTypes.h"
#include "UI/Framework/ICScreenWidget.h"
#include "ICPlayerHouseWidget.generated.h"

class AICPlayerHouse;
class UButton;
class UComboBoxString;
class UTextBlock;
class UWidgetTree;
class FICHouseMovementInput;

UCLASS(Blueprintable)
class ISEKAICLASS_API UICPlayerHouseWidget : public UICScreenWidget
{
    GENERATED_BODY()

public:
    UICPlayerHouseWidget();
    static void BuildLayout(UWidgetTree& Tree);
    void Configure(AICPlayerHouse* InHouse);
    bool HandleBuildKey(const FKey& Key);

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& Event) override;
    UFUNCTION() virtual void GoBack() override;

private:
    enum class ETool : uint8 { Place, Remove, Move, Bed, WallFinish };

    void ApplyAtAim(const FVector2D& PointerPosition);
    bool IsOverTools(const FVector2D& ScreenPoint);
    UFUNCTION() void Rotate();
    UFUNCTION() void ChangeTool(FString Value, ESelectInfo::Type SelectInfo);
    UFUNCTION() void ChangePiece(FString Value, ESelectInfo::Type SelectInfo);
    UFUNCTION() void ChangeStorey(FString Value, ESelectInfo::Type SelectInfo);
    UFUNCTION() void ChangeTheme(FString Value, ESelectInfo::Type SelectInfo);
    UFUNCTION() void ChangeVariant(FString Value, ESelectInfo::Type SelectInfo);
    void UpdateVariants();
    UFUNCTION() void PreviewTierTwo();
    UFUNCTION() void PreviewTierThree();
    UFUNCTION() void ReturnToActualPlot();
    void SelectPlotPreview(int32 Tier);
    void UpdateHint();
    void UpdatePlotLabel();

    UPROPERTY() TObjectPtr<AICPlayerHouse> House;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> RotateButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> CloseButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UComboBoxString> ToolPicker;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UComboBoxString> PiecePicker;
    UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UComboBoxString> StoreyPicker;
    UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UComboBoxString> ThemePicker;
    UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UComboBoxString> VariantPicker;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UComboBoxString> BedPicker;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> HouseStatus;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> HouseHint;
    UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UTextBlock> AimLabel;
    UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UButton> PreviewTierTwoButton;
    UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UButton> PreviewTierThreeButton;
    UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UButton> ActualPlotButton;
    TArray<FName> NPCOptions;
    TArray<FName> VariantOptions;
    TArray<FName> ThemeOptions;
    FGuid Moving;
    ETool Tool = ETool::Place;
    EICHousePiece Kind = EICHousePiece::Floor;
    uint8 Rotation = 0;
    uint8 Storey = 0;
    FName Variant;
    FName Theme;
    int32 ShownPlotTier = 0;
    bool bDraggingCamera = false;
    bool bSentKeyboardMovement = false;
    TSharedPtr<FICHouseMovementInput> MovementInput;
};
