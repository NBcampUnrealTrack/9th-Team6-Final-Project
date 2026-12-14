// 집 건축과 가구 배치 화면에서 품목 선택 및 배치 조작을 관리합니다.
// 플레이어가 고른 부품·위치를 실제 집 건축 시스템에 요청하고 미리보기를 표시합니다.

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Life/World/ICHouseBuildTypes.h"
#include "UI/Framework/ICScreenWidget.h"
#include "ICPlayerHouseWidget.generated.h"

class AICPlayerHouse;
class UButton;
class UComboBoxString;
class UTextBlock;
class UWidgetTree;
class UImage;
class USceneCaptureComponent2D;
class UStaticMeshComponent;
class UTexture2D;
class UTextureRenderTarget2D;
class FICHouseMovementInput;

UCLASS()
class UICHouseCatalogButton : public UButton
{
    GENERATED_BODY()

public:
    void InitializeClick();
    FSimpleDelegate Click;
    UPROPERTY() TObjectPtr<UImage> Icon;
    UPROPERTY() TObjectPtr<UTextBlock> Caption;
    UPROPERTY() TObjectPtr<UTextBlock> Quantity;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Thumbnail;

private:
    UFUNCTION() void ForwardClick();
};

UCLASS(Blueprintable)
class ISEKAICLASS_API UICPlayerHouseWidget : public UICScreenWidget
{
    GENERATED_BODY()

public:
    UICPlayerHouseWidget();
    static void BuildLayout(UWidgetTree& Tree, bool bPastelDraft = false);
    static bool MoveTitleToCatalog(UWidgetTree& Tree);
    void Configure(AICPlayerHouse* InHouse);
    bool HandleBuildKey(const FKey& Key);

    // Keys are House Style row names. Built-in furniture uses the piece name (Bed or StorageChest).
    // The same illustration is used in the construction grid and its selection details.
    UPROPERTY(EditDefaultsOnly, Category="Construction", meta=(DisplayName="Construction Catalog Icons"))
    TMap<FName, TSoftObjectPtr<UTexture2D>> CatalogIcons;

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
    friend class UICBlueprintMaintenanceLibrary;
    enum class ETool : uint8 { Place, Remove, Move };

    void ApplyAtAim(const FVector2D& PointerPosition);
    bool IsOverTools(const FVector2D& ScreenPoint);
    UFUNCTION() void Rotate();
    UFUNCTION() void ChangeTool(FString Value, ESelectInfo::Type SelectInfo);
    UFUNCTION() void ChangeStorey(FString Value, ESelectInfo::Type SelectInfo);
    UFUNCTION() void ChangeTheme(FString Value, ESelectInfo::Type SelectInfo);
    void SelectTool(int32 Index);
    void CycleTheme();
    static void BuildCatalogLayout(UWidgetTree& Tree, bool bPastelDraft);
    void InitializeCatalog();
    void RefreshCatalog();
    void SelectCatalogEntry(int32 Slot);
    void SelectCategory(int32 Category);
    void ChangeCatalogPage(int32 Delta);
    void RenderCatalogIcon();
    void UpdateCutaway();
    UFUNCTION() void PreviewTierTwo();
    UFUNCTION() void PreviewTierThree();
    UFUNCTION() void ReturnToActualPlot();
    void SelectPlotPreview(int32 Tier);
    void UpdateHint();
    void UpdatePlotLabel();
    UFUNCTION() void ToggleGardenUI();
    bool bGardenUIHidden = false;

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
    TArray<FName> ThemeOptions;
    struct FCatalogEntry
    {
        EICHousePiece Kind;
        FName Variant;
        FText Label;
    };
    TArray<FCatalogEntry> Catalog;
    TArray<int32> FilteredCatalog;
    UPROPERTY() TArray<TObjectPtr<UICHouseCatalogButton>> CatalogButtons;
    UPROPERTY() TArray<TObjectPtr<UICHouseCatalogButton>> CategoryButtons;
    UPROPERTY() TObjectPtr<UWidget> CatalogPanel;
    UPROPERTY() TObjectPtr<UTextBlock> CatalogSelection;
    UPROPERTY() TObjectPtr<UTextBlock> PageLabel;
    UPROPERTY() TObjectPtr<UButton> PreviousPage;
    UPROPERTY() TObjectPtr<UButton> NextPage;
    UPROPERTY() TObjectPtr<AActor> IconStage;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> IconMesh;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> IconCapture;
    UPROPERTY() TArray<TObjectPtr<UICHouseCatalogButton>> ActionButtons;
    UPROPERTY() TObjectPtr<UTextBlock> ThemeCycleLabel;
    UPROPERTY() TMap<FName, TObjectPtr<UTextureRenderTarget2D>> IconCache;
    float PreviewElapsed = 0;
    int32 CatalogCategory = 0;
    int32 CatalogPage = 0;
    int32 NextIcon = 0;
    bool bCutaway = false;
    FGuid Moving;
    ETool Tool = ETool::Place;
    EICHousePiece Kind = EICHousePiece::FarmPlot;
    uint8 Rotation = 0;
    uint8 Storey = 0;
    FName Variant;
    FName Theme;
    int32 ShownPlotTier = 0;
    bool bDraggingCamera = false;
    bool bSentKeyboardMovement = false;
    TSharedPtr<FICHouseMovementInput> MovementInput;
};
