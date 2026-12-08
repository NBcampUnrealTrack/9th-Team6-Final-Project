#include "UI/Life/ICPlayerHouseWidget.h"
#include "UI/Framework/ICText.h"

#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SizeBox.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICLocalization.h"
#include "Data/Text/ICTextLibrary.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Internationalization/StringTable.h"
#include "Life/World/ICPlayerHouse.h"
#include "Life/World/ICHouseStyleRow.h"
#include "Life/Production/ICConstructionCapacity.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "Settings/ICGameUserSettings.h"
#include "UObject/UnrealType.h"
#include "World/State/ICWorldStateSubsystem.h"

class FICHouseMovementInput final : public IInputProcessor
{
public:
    explicit FICHouseMovementInput(AICPlayerController& InController) : Controller(&InController) {}

    FVector2D GetAxis() const
    {
        return FVector2D(int32(Held.Contains(EKeys::D)) - int32(Held.Contains(EKeys::A)),
            int32(Held.Contains(EKeys::W)) - int32(Held.Contains(EKeys::S)));
    }

    void ClearOnDeactivation(bool bActive)
    {
        if (!bActive) Held.Reset();
    }

    virtual void Tick(const float DeltaTime, FSlateApplication& Slate, TSharedRef<ICursor> Cursor) override
    {
        if (!OwnsActiveWindow(Slate)) Held.Reset();
    }

    virtual bool HandleKeyDownEvent(FSlateApplication& Slate, const FKeyEvent& Event) override
    {
        const FKey Key = Event.GetKey();
        if (!IsMovementKey(Key) || Event.GetUserIndex() != 0 || Event.IsControlDown() || Event.IsAltDown() ||
            !OwnsActiveWindow(Slate))
            return false;
        Held.Add(Key);
        return true;
    }

    virtual bool HandleKeyUpEvent(FSlateApplication& Slate, const FKeyEvent& Event) override
    {
        return Event.GetUserIndex() == 0 && Held.Remove(Event.GetKey()) > 0;
    }

private:
    static bool IsMovementKey(FKey Key)
    {
        return Key == EKeys::W || Key == EKeys::A || Key == EKeys::S || Key == EKeys::D;
    }

    bool OwnsActiveWindow(FSlateApplication& Slate) const
    {
        const auto* PC = Controller.Get();
        const auto* Player = PC ? PC->GetLocalPlayer() : nullptr;
        const auto ViewportWindow = Player && Player->ViewportClient ? Player->ViewportClient->GetWindow() : nullptr;
        const auto ActiveWindow = Slate.GetActiveTopLevelWindow();
        return PC && PC->IsAimingHouseBuild() && ViewportWindow && (!ActiveWindow || ActiveWindow == ViewportWindow);
    }

    TWeakObjectPtr<AICPlayerController> Controller;
    TSet<FKey> Held;
};

namespace
{
const FLinearColor ReadyTint(.24f, 1.f, .56f);
const FLinearColor DemolishTint(1.f, .06f, .055f);
const FLinearColor BlockedTint(1.f, .47f, .12f);
constexpr int32 CatalogPageSize = 6;
constexpr EICHousePiece LightKinds[] = {EICHousePiece::Lamp, EICHousePiece::WallLamp, EICHousePiece::CeilingLamp};

int32 HouseCategory(EICHousePiece Kind)
{
    FICHousePiece Part;
    Part.Kind = Kind;
    if (Part.IsLight()) return 2;
    if (Part.IsWorkshopPiece()) return 4;
    if (Part.OccupiesGround() && !Part.IsFloorSurface()) return 3;
    if (Part.IsWall() || Part.IsFloorSurface() || Kind == EICHousePiece::Roof ||
        Kind == EICHousePiece::Stairs || Kind == EICHousePiece::Railing || Kind == EICHousePiece::CornerPost) return 0;
    return 1;
}

UTextBlock* Label(UWidgetTree& Tree, const TCHAR* Name, const TCHAR* Body, int32 Size, FLinearColor Color)
{
    auto* Text = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name ? FName(Name) : NAME_None);
    Text->SetFont(ICFrontendLayout::Font(Size, Size >= 24));
    Text->SetText(FText::FromString(Body));
    Text->SetColorAndOpacity(FSlateColor(Color));
    Text->SetAutoWrapText(true);
    Text->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Text;
}

FText Notice(const TCHAR* Text)
{
    return FText::FromString(Text);
}

FText BuildHint(const TCHAR* Key)
{
    return ICLocalization::Localize(FText::FromStringTable(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.ST_IC_UI"), Key));
}

void UsePointerFocus(UWidget& Widget, const TCHAR* FocusProperty)
{
    if (const auto* Property = FindFProperty<FBoolProperty>(Widget.GetClass(), FocusProperty))
        Property->SetPropertyValue_InContainer(&Widget, false);
    if (auto* Button = Cast<UButton>(&Widget))
    {
        auto Style = Button->GetStyle();
        const auto Flat = [](FLinearColor Tint)
        {
            FSlateBrush Brush; Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
            Brush.TintColor = Tint;
            Brush.OutlineSettings.CornerRadii = FVector4(5,5,5,5);
            Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
            return Brush;
        };
        Style.Normal = Flat(FLinearColor(.12f,.19f,.16f,1));
        Style.Hovered = Flat(FLinearColor(.23f,.35f,.26f,1));
        Style.Pressed = Flat(FLinearColor(.28f,.44f,.32f,1));
        Style.Disabled = Flat(FLinearColor(.07f,.10f,.09f,1));
        Style.NormalPadding = FMargin(7,5); Style.PressedPadding = FMargin(7,6,7,4);
        Button->SetStyle(Style);
    }
}

bool ToViewport(const AICPlayerController& PC, const FVector2D& Absolute, FVector2D& Screen)
{
    const FGeometry Geometry = UWidgetLayoutLibrary::GetViewportWidgetGeometry(&PC);
    const FVector2D Size = Geometry.GetLocalSize();
    int32 Width = 0;
    int32 Height = 0;
    PC.GetViewportSize(Width, Height);
    if (Size.X <= 0 || Size.Y <= 0 || Width <= 0 || Height <= 0 || !Geometry.IsUnderLocation(Absolute))
        return false;
    const FVector2D Local = Geometry.AbsoluteToLocal(Absolute);
    Screen = FVector2D(Local.X * Width / Size.X, Local.Y * Height / Size.Y);
    return true;
}
}

UICPlayerHouseWidget::UICPlayerHouseWidget()
{
    // Keep movement keys on the viewport while build tools accept mouse input.
    bSupportsActivationFocus = false;
}

void UICHouseCatalogButton::InitializeClick()
{
    OnClicked.AddDynamic(this, &ThisClass::ForwardClick);
}

void UICHouseCatalogButton::ForwardClick()
{
    Click.ExecuteIfBound();
}

void UICPlayerHouseWidget::BuildLayout(UWidgetTree& Tree)
{
    const FLinearColor Body(.91f, .90f, .84f);
    const FLinearColor Accent(.80f, .86f, .65f);
    auto* Root = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HouseRoot"));
    Tree.RootWidget = Root;
    Root->SetVisibility(ESlateVisibility::Visible);
    Root->SetCursor(EMouseCursor::Crosshairs);

    auto* Backplate = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HouseBackplate"));
    Backplate->SetBrushColor(FLinearColor(.016f, .027f, .03f, .94f));
    Backplate->SetCursor(EMouseCursor::Default);
    auto* Close = Tree.ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CloseButton"));
    UsePointerFocus(*Close, TEXT("IsFocusable"));
    auto* BackLabel = Label(Tree, TEXT("CloseLabel"), TEXT("Esc  ‹  뒤로가기"), 20, Body);
    BackLabel->SetAutoWrapText(false);
    BackLabel->SetJustification(ETextJustify::Center);
    Close->AddChild(BackLabel);
    Backplate->SetContent(Close);
    auto* BackSlot = Root->AddChildToCanvas(Backplate);
    BackSlot->SetPosition({26, 24});
    BackSlot->SetSize({230, 52});

    auto* Panel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HousePanel"));
    Panel->SetBrushColor(FLinearColor(.055f, .083f, .066f, .96f));
    Panel->SetPadding(FMargin(18));
    Panel->SetCursor(EMouseCursor::Default);
    auto* Area = Root->AddChildToCanvas(Panel);
    Area->SetAnchors(FAnchors(0, 1));
    Area->SetAlignment({0, 1});
    Area->SetPosition({26, -28});
    Area->SetAutoSize(true);

    auto* Width = Tree.ConstructWidget<USizeBox>();
    Width->SetWidthOverride(244.f);
    Panel->SetContent(Width);
    auto* List = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HouseTools"));
    Width->SetContent(List);
    const auto Add = [List](UWidget* Widget, float Gap)
    {
        List->AddChildToVerticalBox(Widget)->SetPadding(FMargin(0, 0, 0, Gap));
    };
    const auto Picker = [&Tree](const TCHAR* Name)
    {
        auto* Widget = Tree.ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), FName(Name));
        UsePointerFocus(*Widget, TEXT("bIsFocusable"));
        return Widget;
    };
    Add(Label(Tree, TEXT("HouseTitle"), TEXT("건축"), 26, Body), 9);
    auto* PlotLabel = Label(Tree, TEXT("HousePlotLabel"), TEXT(""), 17, Accent);
    const auto StarterBounds = FICHouseBuildState::GetBuildBoundsForTier(1);
    PlotLabel->SetText(FText::Format(Notice(TEXT("{0}단계 · {1} × {2} m")), 1,
        StarterBounds.Width()*2, StarterBounds.Height()*2));
    Add(PlotLabel, 12);
#if !UE_BUILD_SHIPPING
    Add(Label(Tree, TEXT("PlotPreviewLabel"), TEXT("확장 미리보기"), 13, Accent), 4);
    auto* PreviewRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PlotPreviewRow"));
    const auto AddPreviewButton = [&Tree, PreviewRow, Body](const TCHAR* Name, const TCHAR* Caption)
    {
        auto* Button = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName(Name));
        UsePointerFocus(*Button, TEXT("IsFocusable"));
        auto* Text = Label(Tree, *FString::Printf(TEXT("%sLabel"), Name), Caption, 15, Body);
        Text->SetAutoWrapText(false);
        Text->SetJustification(ETextJustify::Center);
        Button->SetContent(Text);
        auto* Slot = PreviewRow->AddChildToHorizontalBox(Button);
        Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Slot->SetPadding(FMargin(0, 0, 4, 0));
    };
    AddPreviewButton(TEXT("PreviewTierTwoButton"), TEXT("2단계"));
    AddPreviewButton(TEXT("PreviewTierThreeButton"), TEXT("3단계"));
    AddPreviewButton(TEXT("ActualPlotButton"), TEXT("실제 부지"));
    Add(PreviewRow, 12);
#endif
    // Keep legacy bindings for saved widget blueprints; the player uses the compact buttons.
    for (const TCHAR* Name : {TEXT("ToolPicker"), TEXT("PiecePicker"), TEXT("VariantPicker"), TEXT("ThemePicker")})
    {
        auto* Hidden = Picker(Name);
        Hidden->SetVisibility(ESlateVisibility::Collapsed);
        Add(Hidden, 0);
    }
    auto* Automatic = Label(Tree, TEXT("AutomaticStoreyLabel"), TEXT(""), 13, Accent);
    Automatic->SetText(BuildHint(TEXT("HouseAutomaticHeight")));
    Add(Automatic, 8);
    const TCHAR* Names[] = {TEXT("MoveToolButton"), TEXT("RemoveToolButton")};
    const TCHAR* Keys[] = {TEXT("HouseActionMove"), TEXT("HouseActionRemove")};
    for (int32 Row = 0; Row < 1; ++Row)
    {
        auto* Actions = Tree.ConstructWidget<UHorizontalBox>();
        Add(Actions, 6);
        for (int32 Column = 0; Column < 2; ++Column)
        {
            const int32 Index = Row * 2 + Column;
            auto* Button = Tree.ConstructWidget<UICHouseCatalogButton>(UICHouseCatalogButton::StaticClass(), Names[Index]);
            UsePointerFocus(*Button, TEXT("IsFocusable"));
            auto* Size = Tree.ConstructWidget<USizeBox>();
            Size->SetHeightOverride(38);
            auto* Text = Label(Tree, nullptr, TEXT(""), 15, Body);
            Text->SetText(BuildHint(Keys[Index]));
            Text->SetJustification(ETextJustify::Center);
            Size->SetContent(Text);
            Button->SetContent(Size);
            auto* Slot = Actions->AddChildToHorizontalBox(Button);
            Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
            Slot->SetPadding(FMargin(0,0,Column == 0 ? 6 : 0,0));
        }
    }
    auto* LegacyBedPicker = Picker(TEXT("BedPicker"));
    LegacyBedPicker->SetVisibility(ESlateVisibility::Collapsed);
    Add(LegacyBedPicker, 0);

    auto* RotateTool = Tree.ConstructWidget<UButton>(UButton::StaticClass(), TEXT("RotateButton"));
    UsePointerFocus(*RotateTool, TEXT("IsFocusable"));
    RotateTool->AddChild(Label(Tree, TEXT("RotateLabel"), TEXT("회전 · R"), 15, Body));
    Add(RotateTool, 10);
    Add(Label(Tree, TEXT("BuildControls"), TEXT("WASD 시점 이동 · 우클릭 드래그로 회전\n휠 확대·축소 · X 철거"), 14, Body), 9);
    Add(Label(Tree, TEXT("HouseHint"), TEXT(""), 14, Body), 5);
    Add(Label(Tree, TEXT("AimLabel"), TEXT(""), 14, Accent), 4);
    Add(Label(Tree, TEXT("HouseStatus"), TEXT(""), 13, Body), 0);
    BuildCatalogLayout(Tree);
}

void UICPlayerHouseWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!ToolPicker || !PiecePicker || !BedPicker || !HouseStatus || !HouseHint || !RotateButton || !CloseButton)
        return;
    if (WidgetTree)
        WidgetTree->ForEachWidget([](UWidget* Widget)
        {
            if (auto* Label = Cast<UTextBlock>(Widget))
            {
                const int32 FontSize = FMath::RoundToInt(Label->GetFont().Size);
                Label->SetFont(ICFrontendLayout::Font(FontSize, FontSize >= 24));
            }
        });
    SetIsFocusable(true);
    if (auto* Controls = Cast<UTextBlock>(GetWidgetFromName(TEXT("BuildControls"))))
        Controls->SetText(ICLocalization::Localize(Notice(TEXT("WASD 시점 이동 · 우클릭 드래그로 회전\n휠 확대·축소 · X 철거"))));
    ToolPicker->ClearOptions();
    for (const TCHAR* Value : {TEXT("설치"), TEXT("철거"), TEXT("가구 이동")})
        ToolPicker->AddOption(ICLocalization::Localize(Notice(Value)).ToString());
    for (const TCHAR* Value : {TEXT("바닥"), TEXT("벽"), TEXT("문틀"), TEXT("NPC 침대"), TEXT("의자"), TEXT("주방"), TEXT("텃밭"), TEXT("펫 울타리"),
        TEXT("물고기 어항"),TEXT("제작대 I"),TEXT("제작대 II"),TEXT("제작대 III"),TEXT("재봉틀 I"),TEXT("재봉틀 II"),TEXT("재봉틀 III"),
        TEXT("주방 I"),TEXT("주방 II"),TEXT("주방 III"),TEXT("목공대 I"),TEXT("목공대 II"),TEXT("공예대"),
        TEXT("창문"),TEXT("지붕"),TEXT("계단"),TEXT("소파"),TEXT("서랍장"),TEXT("책장"),TEXT("옷장"),
        TEXT("책상"),TEXT("커튼"),TEXT("장식"),TEXT("지지 보")})
        PiecePicker->AddOption(ICLocalization::Localize(Notice(Value)).ToString());
    PiecePicker->AddOption(BuildHint(TEXT("HouseRailing")).ToString());
    for (const TCHAR* Key : {TEXT("HouseCatalogFloorLamp"), TEXT("HousePieceDoll"), TEXT("HousePieceBath"),
        TEXT("HousePieceGardenTree"), TEXT("HouseCatalogWallLamp"), TEXT("HouseCatalogCeilingLamp"),
        TEXT("HouseCatalogCornerPost"), TEXT("HouseCatalogFoundation"), TEXT("HouseCatalogStorageChest")})
        PiecePicker->AddOption(BuildHint(Key).ToString());
    ToolPicker->SetSelectedIndex(0);
    PiecePicker->SetSelectedIndex(0);
    RotateButton->OnClicked.AddDynamic(this, &ThisClass::Rotate);
    CloseButton->OnClicked.AddDynamic(this, &ThisClass::GoBack);
#if UE_BUILD_SHIPPING
    for (const FName Name : {FName(TEXT("PlotPreviewLabel")), FName(TEXT("PlotPreviewRow"))})
        if (auto* PreviewControl = GetWidgetFromName(Name)) PreviewControl->SetVisibility(ESlateVisibility::Collapsed);
#else
    if (PreviewTierTwoButton) PreviewTierTwoButton->OnClicked.AddDynamic(this, &ThisClass::PreviewTierTwo);
    if (PreviewTierThreeButton) PreviewTierThreeButton->OnClicked.AddDynamic(this, &ThisClass::PreviewTierThree);
    if (ActualPlotButton) ActualPlotButton->OnClicked.AddDynamic(this, &ThisClass::ReturnToActualPlot);
#endif
    ToolPicker->OnSelectionChanged.AddDynamic(this, &ThisClass::ChangeTool);
    if (StoreyPicker)
    {
        StoreyPicker->SetVisibility(ESlateVisibility::Collapsed);
        if (auto* Label=GetWidgetFromName(TEXT("StoreyLabel"))) Label->SetVisibility(ESlateVisibility::Collapsed);
        StoreyPicker->AddOption(ICLocalization::Localize(Notice(TEXT("1층"))).ToString());
        StoreyPicker->AddOption(ICLocalization::Localize(Notice(TEXT("2층"))).ToString());
        StoreyPicker->SetSelectedIndex(0);
        StoreyPicker->OnSelectionChanged.AddDynamic(this,&ThisClass::ChangeStorey);
    }
    if (ThemePicker)
    {
        ThemeOptions.Add(NAME_None);
        ThemePicker->AddOption(BuildHint(TEXT("HouseThemeAll")).ToString());
        if (const auto* Table = FICHouseStyleRow::GetTable())
        {
            auto Rows = Table->GetRowNames();
            Rows.Sort(FNameLexicalLess());
            for (FName Row : Rows)
            {
                const auto* Style = Table->FindRow<FICHouseStyleRow>(Row,TEXT("House theme picker"),false);
                if (!Style || ThemeOptions.Contains(Style->Theme)) continue;
                const FString Full = ICLocalization::Localize(Style->DisplayName).ToString();
                FString Title = Full.Left(Full.Find(TEXT(" · ")) == INDEX_NONE ? Full.Len() : Full.Find(TEXT(" · ")));
                if (Style->Theme == TEXT("Original")) Title = BuildHint(TEXT("HouseThemeOriginal")).ToString();
                if (Style->Theme == TEXT("StarterCottage")) Title = BuildHint(TEXT("HouseThemeStarterCottage")).ToString();
                if (Style->Theme == TEXT("Garden")) Title = BuildHint(TEXT("HouseThemeGarden")).ToString();
                ThemeOptions.Add(Style->Theme);
                ThemePicker->AddOption(Title);
            }
        }
        ThemePicker->SetSelectedIndex(0);
        ThemePicker->OnSelectionChanged.AddDynamic(this,&ThisClass::ChangeTheme);
    }
    for (const FName Name : {FName(TEXT("PieceLabel")), FName(TEXT("VariantLabel"))})
        if (auto* Legacy = GetWidgetFromName(Name)) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    PiecePicker->SetVisibility(ESlateVisibility::Collapsed);
    if (VariantPicker) VariantPicker->SetVisibility(ESlateVisibility::Collapsed);
    for (const TCHAR* Name : {TEXT("FinishToolButton"), TEXT("BedToolButton"), TEXT("BedLabel")})
        if (auto* Legacy = GetWidgetFromName(Name)) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    BedPicker->SetVisibility(ESlateVisibility::Collapsed);
    const TCHAR* ActionNames[] = {TEXT("MoveToolButton"), TEXT("RemoveToolButton")};
    const ETool Actions[] = {ETool::Move, ETool::Remove};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(ActionNames); ++Index)
        if (auto* Button = Cast<UICHouseCatalogButton>(GetWidgetFromName(ActionNames[Index])))
        {
            Button->InitializeClick();
            Button->Click.BindUObject(this, &ThisClass::SelectTool, static_cast<int32>(Actions[Index]));
            ActionButtons.Add(Button);
        }
    InitializeCatalog();
    UpdateHint();
}

void UICPlayerHouseWidget::NativeConstruct()
{
    Super::NativeConstruct();
    auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    if (PC && !MovementInput && FSlateApplication::IsInitialized())
    {
        auto& Slate = FSlateApplication::Get();
        MovementInput = MakeShared<FICHouseMovementInput>(*PC);
        Slate.RegisterInputPreProcessor(MovementInput, 0);
        Slate.OnApplicationActivationStateChanged().AddSP(MovementInput.ToSharedRef(), &FICHouseMovementInput::ClearOnDeactivation);
    }
}

void UICPlayerHouseWidget::NativeDestruct()
{
    if (IsValid(IconStage)) IconStage->Destroy();
    IconStage = nullptr;
    IconMesh = nullptr;
    IconCapture = nullptr;
    if (MovementInput && FSlateApplication::IsInitialized())
    {
        auto& Slate = FSlateApplication::Get();
        Slate.OnApplicationActivationStateChanged().RemoveAll(MovementInput.Get());
        Slate.UnregisterInputPreProcessor(MovementInput);
    }
    MovementInput.Reset();
    bSentKeyboardMovement = false;
    Super::NativeDestruct();
}

void UICPlayerHouseWidget::Configure(AICPlayerHouse* InHouse)
{
    House = InHouse;
    ShownPlotTier = 0;
    UpdatePlotLabel();
    HouseStatus->SetText(FText::GetEmpty());
    RefreshCatalog();
    UpdateHint();
}

void UICPlayerHouseWidget::UpdatePlotLabel()
{
    if (!IsValid(House) || ShownPlotTier == House->GetDisplayedPlotTier()) return;
    ShownPlotTier = House->GetDisplayedPlotTier();
    const bool bPreviewing = ShownPlotTier != House->GetPlotTier();
    if (auto* PlotLabel = Cast<UTextBlock>(GetWidgetFromName(TEXT("HousePlotLabel"))))
    {
        const auto Bounds = FICHouseBuildState::GetBuildBoundsForTier(ShownPlotTier);
        constexpr int32 CellMeters = int32(FICHouseBuildState::CellSize) / 100;
        const FText Format = Notice(bPreviewing ? TEXT("{0}단계 미리보기 · {1} × {2} m") : TEXT("{0}단계 · {1} × {2} m"));
        PlotLabel->SetText(FText::Format(Format, ShownPlotTier, Bounds.Width() * CellMeters, Bounds.Height() * CellMeters));
    }
    if (PreviewTierTwoButton) PreviewTierTwoButton->SetIsEnabled(ShownPlotTier != 2);
    if (PreviewTierThreeButton) PreviewTierThreeButton->SetIsEnabled(ShownPlotTier != 3);
    if (ActualPlotButton) ActualPlotButton->SetIsEnabled(bPreviewing);
}

void UICPlayerHouseWidget::PreviewTierTwo()
{
    SelectPlotPreview(2);
}

void UICPlayerHouseWidget::PreviewTierThree()
{
    SelectPlotPreview(3);
}

void UICPlayerHouseWidget::ReturnToActualPlot()
{
    if (IsValid(House)) SelectPlotPreview(House->GetPlotTier());
}

void UICPlayerHouseWidget::SelectPlotPreview(int32 Tier)
{
    auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    if (!IsValid(House) || !PC || !House->PreviewPlotTier(*PC, Tier)) return;

    HouseStatus->SetText(FText::GetEmpty());
    UpdatePlotLabel();
}

void UICPlayerHouseWidget::SelectTool(int32 Index)
{
    ToolPicker->SetSelectedIndex(static_cast<int32>(Tool) == Index ? 0 : Index);
}

void UICPlayerHouseWidget::CycleTheme()
{
    if (ThemePicker && ThemeOptions.Num())
        ThemePicker->SetSelectedIndex((ThemePicker->GetSelectedIndex() + 1) % ThemeOptions.Num());
}

void UICPlayerHouseWidget::ChangeTool(FString Value, ESelectInfo::Type SelectInfo)
{
    Tool = static_cast<ETool>(FMath::Clamp(ToolPicker->GetSelectedIndex(), 0, static_cast<int32>(ETool::Move)));
    Moving.Invalidate();
    HouseStatus->SetText(FText::GetEmpty());
    CatalogPage = 0;
    RefreshCatalog();
    UpdateHint();
}

void UICPlayerHouseWidget::ChangeStorey(FString, ESelectInfo::Type)
{
    Storey = static_cast<uint8>(FMath::Clamp(StoreyPicker->GetSelectedIndex(),0,1));
    UpdateCutaway();
    UpdateHint();
}

void UICPlayerHouseWidget::ChangeTheme(FString, ESelectInfo::Type)
{
    const int32 Index = ThemePicker->GetSelectedIndex();
    Theme = ThemeOptions.IsValidIndex(Index) ? ThemeOptions[Index] : NAME_None;
    if (ThemeCycleLabel) ThemeCycleLabel->SetText(FText::Format(BuildHint(TEXT("HouseThemeCycle")),
        Index == 0 ? BuildHint(TEXT("HouseThemeAll")) : FText::FromString(ThemePicker->GetSelectedOption())));
    CatalogPage = 0;
    RefreshCatalog();
    UpdateHint();
}

void UICPlayerHouseWidget::BuildCatalogLayout(UWidgetTree& Tree)
{
    auto* Root = CastChecked<UCanvasPanel>(Tree.RootWidget);
    const FLinearColor Body(.91f,.90f,.84f);
    const FLinearColor Accent(.80f,.86f,.65f);
    const auto MakeButton = [&Tree, Body](FText Title, FName Name)
    {
        auto* Button = Tree.ConstructWidget<UICHouseCatalogButton>(UICHouseCatalogButton::StaticClass(), Name);
        UsePointerFocus(*Button, TEXT("IsFocusable"));
        if (!Title.IsEmpty())
        {
            auto* Text = Label(Tree, nullptr, TEXT(""), 14, Body);
            Text->SetText(Title);
            Text->SetJustification(ETextJustify::Center);
            Button->SetContent(Text);
        }
        return Button;
    };

    auto* Panel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HouseCatalog"));
    Panel->SetBrushColor(FLinearColor(.055f,.083f,.066f,.96f));
    Panel->SetPadding(FMargin(12));
    Panel->SetCursor(EMouseCursor::Default);
    auto* PanelSlot = Root->AddChildToCanvas(Panel);
    PanelSlot->SetAnchors(FAnchors(1, 1));
    PanelSlot->SetAlignment(FVector2D(1, 1));
    PanelSlot->SetPosition(FVector2D(-26, -28));
    PanelSlot->SetAutoSize(true);
    auto* List = Tree.ConstructWidget<UVerticalBox>();
    Panel->SetContent(List);
    auto* Header = Label(Tree, TEXT("HouseCatalogTitle"), TEXT(""), 21, Accent);
    Header->SetFont(ICFrontendLayout::StoryFont(21,true));
    Header->SetText(BuildHint(TEXT("HouseCatalogTitle")));
    List->AddChildToVerticalBox(Header)->SetPadding(FMargin(0,0,0,6));
    auto* ThemeButton = MakeButton(FText::GetEmpty(), TEXT("HouseCatalogTheme"));
    auto* ThemeCycleLabel = Label(Tree, TEXT("HouseCatalogThemeLabel"), TEXT(""), 14, Body);
    ThemeCycleLabel->SetText(FText::Format(BuildHint(TEXT("HouseThemeCycle")), BuildHint(TEXT("HouseThemeAll"))));
    ThemeButton->SetContent(ThemeCycleLabel);
    List->AddChildToVerticalBox(ThemeButton)->SetPadding(FMargin(0,0,0,8));
    auto* Categories = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HouseCategoryRow"));
    List->AddChildToVerticalBox(Categories);
    int32 CategoryIndex=0;
    for (const TCHAR* Key : {TEXT("HouseCatalogStructure"), TEXT("HouseCatalogFurniture"), TEXT("HouseCatalogLights"),
        TEXT("HouseCatalogGarden"), TEXT("HouseCatalogWorkshop")})
    {
        auto* Button = MakeButton(BuildHint(Key), *FString::Printf(TEXT("HouseCategory%d"),CategoryIndex++));
        auto* CardSlot = Categories->AddChildToHorizontalBox(Button);
        CardSlot->SetPadding(FMargin(2));
        CardSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    }
    auto* Mounts = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HouseLightMountRow"));
    List->AddChildToVerticalBox(Mounts);
    int32 MountIndex=0;
    for (const TCHAR* Key : {TEXT("HouseCatalogFloorLamp"), TEXT("HouseCatalogWallLamp"), TEXT("HouseCatalogCeilingLamp")})
    {
        auto* Button = MakeButton(BuildHint(Key), *FString::Printf(TEXT("HouseLightMount%d"),MountIndex++));
        auto* MountSlot = Mounts->AddChildToHorizontalBox(Button);
        MountSlot->SetPadding(FMargin(2));
        MountSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    }
    auto* Structures = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HouseStructureRow"));
    List->AddChildToVerticalBox(Structures);
    int32 StructureIndex=0;
    for (const TCHAR* Key : {TEXT("HouseCatalogAllStructure"), TEXT("HouseCatalogFoundation"),
        TEXT("HouseCatalogFlatFloor"), TEXT("HouseCatalogRoof")})
    {
        auto* Button = MakeButton(BuildHint(Key), *FString::Printf(TEXT("HouseStructure%d"),StructureIndex++));
        auto* GroupSlot = Structures->AddChildToHorizontalBox(Button);
        GroupSlot->SetPadding(FMargin(2));
        GroupSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    }
    for (int32 Row = 0; Row < 2; ++Row)
    {
        auto* Cards = Tree.ConstructWidget<UHorizontalBox>();
        List->AddChildToVerticalBox(Cards);
        for (int32 Column = 0; Column < CatalogPageSize / 2; ++Column)
        {
            const int32 Index=Row*(CatalogPageSize/2)+Column;
            auto* Button = MakeButton(FText::GetEmpty(), *FString::Printf(TEXT("HouseCatalogCard%d"),Index));
            auto* CardSlot = Cards->AddChildToHorizontalBox(Button);
            CardSlot->SetPadding(FMargin(3));
            auto* Size = Tree.ConstructWidget<USizeBox>();
            Size->SetWidthOverride(116);
            Size->SetHeightOverride(132);
            Button->SetContent(Size);
            auto* Tile = Tree.ConstructWidget<UVerticalBox>();
            Size->SetContent(Tile);
            auto* ImageSize = Tree.ConstructWidget<USizeBox>();
            ImageSize->SetHeightOverride(80);
            Tile->AddChildToVerticalBox(ImageSize);
            auto* Icon = Tree.ConstructWidget<UImage>(UImage::StaticClass(), *FString::Printf(TEXT("HouseCatalogIcon%d"),Index));
            Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
            ImageSize->SetContent(Icon);
            auto* Caption = Label(Tree, *FString::Printf(TEXT("HouseCatalogCaption%d"),Index), TEXT(""), 12, Body);
            Caption->SetJustification(ETextJustify::Center);
            Caption->SetAutoWrapText(false);
            Caption->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
            Tile->AddChildToVerticalBox(Caption);
            auto* Quantity = Label(Tree, *FString::Printf(TEXT("HouseCatalogQuantity%d"),Index), TEXT(""), 12, Accent);
            Quantity->SetJustification(ETextJustify::Right);
            Tile->AddChildToVerticalBox(Quantity);
        }
    }
    auto* CatalogSelection = Label(Tree, TEXT("HouseCatalogSelection"), TEXT(""), 14, Accent);
    List->AddChildToVerticalBox(CatalogSelection)->SetPadding(FMargin(4));
    auto* PagingRow = Tree.ConstructWidget<UHorizontalBox>();
    List->AddChildToVerticalBox(PagingRow);
    auto* Back = MakeButton(BuildHint(TEXT("HouseCatalogPrevious")), TEXT("HouseCatalogPrevious"));
    PagingRow->AddChildToHorizontalBox(Back);
    auto* PageLabel = Label(Tree, TEXT("HouseCatalogPageLabel"), TEXT(""), 14, Body);
    PageLabel->SetJustification(ETextJustify::Center);
    PagingRow->AddChildToHorizontalBox(PageLabel)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Forward = MakeButton(BuildHint(TEXT("HouseCatalogNext")), TEXT("HouseCatalogNext"));
    PagingRow->AddChildToHorizontalBox(Forward);
}

void UICPlayerHouseWidget::InitializeCatalog()
{
    CatalogPanel=GetWidgetFromName(TEXT("HouseCatalog"));
    LightMountRow=GetWidgetFromName(TEXT("HouseLightMountRow"));
    StructureRow=GetWidgetFromName(TEXT("HouseStructureRow"));
    CatalogSelection=Cast<UTextBlock>(GetWidgetFromName(TEXT("HouseCatalogSelection")));
    PageLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("HouseCatalogPageLabel")));
    ThemeCycleLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("HouseCatalogThemeLabel")));
    const auto BindButton=[this](FName Name)
    {
        auto* Button=Cast<UICHouseCatalogButton>(GetWidgetFromName(Name));
        if(Button)Button->InitializeClick();
        return Button;
    };
    if(auto* ThemeButton=BindButton(TEXT("HouseCatalogTheme")))ThemeButton->Click.BindUObject(this,&ThisClass::CycleTheme);
    if(auto* Previous=BindButton(TEXT("HouseCatalogPrevious")))
    {
        PreviousPage=Previous;
        Previous->Click.BindUObject(this,&ThisClass::ChangeCatalogPage,-1);
    }
    if(auto* Next=BindButton(TEXT("HouseCatalogNext")))
    {
        NextPage=Next;
        Next->Click.BindUObject(this,&ThisClass::ChangeCatalogPage,1);
    }
    for(int32 Index=0;Index<5;++Index)
        if(auto* Button=BindButton(*FString::Printf(TEXT("HouseCategory%d"),Index)))
        {
            Button->Click.BindUObject(this,&ThisClass::SelectCategory,Index);
            CategoryButtons.Add(Button);
        }
    for(int32 Index=0;Index<UE_ARRAY_COUNT(LightKinds);++Index)
        if(auto* Button=BindButton(*FString::Printf(TEXT("HouseLightMount%d"),Index)))
        {
            Button->Click.BindUObject(this,&ThisClass::SelectLightMount,Index);
            LightMountButtons.Add(Button);
        }
    for(int32 Index=0;Index<4;++Index)
        if(auto* Button=BindButton(*FString::Printf(TEXT("HouseStructure%d"),Index)))
        {
            Button->Click.BindUObject(this,&ThisClass::SelectStructureFilter,static_cast<EStructureFilter>(Index));
            StructureButtons.Add(Button);
        }
    for(int32 Index=0;Index<CatalogPageSize;++Index)
        if(auto* Button=BindButton(*FString::Printf(TEXT("HouseCatalogCard%d"),Index)))
        {
            Button->Icon=Cast<UImage>(GetWidgetFromName(*FString::Printf(TEXT("HouseCatalogIcon%d"),Index)));
            Button->Caption=Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("HouseCatalogCaption%d"),Index)));
            Button->Quantity=Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("HouseCatalogQuantity%d"),Index)));
            if(!Button->Icon||!Button->Caption||!Button->Quantity)break;
            Button->Click.BindUObject(this,&ThisClass::SelectCatalogEntry,Index);
            CatalogButtons.Add(Button);
        }
    if(!CatalogSelection||!PageLabel||!PreviousPage||!NextPage||!LightMountRow||!StructureRow||CatalogButtons.Num()!=CatalogPageSize)
    {
        if(CatalogPanel)CatalogPanel->SetVisibility(ESlateVisibility::Collapsed);
        CatalogPanel=nullptr;
        return;
    }

    const auto* Table = FICHouseStyleRow::GetTable();
    TArray<FName> Rows = Table ? Table->GetRowNames() : TArray<FName>();
    Rows.Sort(FNameLexicalLess());
    for (int32 Index = 0; Index <= static_cast<int32>(EICHousePiece::StorageChest); ++Index)
    {
        const auto PieceKind = static_cast<EICHousePiece>(Index);
        if (PieceKind == EICHousePiece::Beam || PieceKind == EICHousePiece::Railing) continue;
        const int32 Count = Catalog.Num();
        for (FName Row : Rows)
        {
            const auto* Style = Table->FindRow<FICHouseStyleRow>(Row, TEXT("House catalog"));
            if (Style->bRetiredFromConstruction || Style->Kind != PieceKind || Style->Mesh.IsNull() || Row == TEXT("STARTER_CottageRoof") ||
                Row == TEXT("BASE_Floor_06")) continue;
            Catalog.Add({PieceKind, Row, ICLocalization::Localize(Style->DisplayName)});
        }
        if (Catalog.Num() == Count)
            Catalog.Add({PieceKind, NAME_None, FText::FromString(PiecePicker->GetOptionAtIndex(Index))});
    }
}

void UICPlayerHouseWidget::RefreshCatalog()
{
    if (!CatalogPanel) return;
    const bool bLightCategory = CatalogCategory == 2;
    const bool bStructureCategory = CatalogCategory == 0;
    CatalogPanel->SetVisibility(ESlateVisibility::Visible);
    LightMountRow->SetVisibility(bLightCategory ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    StructureRow->SetVisibility(bStructureCategory ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    FilteredCatalog.Reset();
    int32 Selected = INDEX_NONE;
    int32 DefaultForKind = INDEX_NONE;
    for (int32 Index = 0; Index < Catalog.Num(); ++Index)
    {
        const auto& Entry = Catalog[Index];
        if (HouseCategory(Entry.Kind) != CatalogCategory) continue;
        if (bLightCategory && Entry.Kind != LightKinds[LightMount]) continue;
        if (bStructureCategory)
        {
            if (StructureFilter == EStructureFilter::Foundation && Entry.Kind != EICHousePiece::Foundation) continue;
            if (StructureFilter == EStructureFilter::Roof && Entry.Kind != EICHousePiece::Roof) continue;
            if (StructureFilter == EStructureFilter::Floor && (Entry.Kind != EICHousePiece::Floor ||
                (Entry.Variant != TEXT("BASE_FloorFlat") && !Entry.Variant.ToString().EndsWith(TEXT("_Floor2"))))) continue;
        }
        FICHousePiece Part;
        Part.Kind = Entry.Kind;
        Part.Variant = Entry.Variant;
        const auto* Style = FICHouseStyleRow::Find(Part);
        if (!Theme.IsNone() && Style && Style->Theme != Theme) continue;
        if (Entry.Kind == Kind && DefaultForKind == INDEX_NONE) DefaultForKind = Index;
        if (Entry.Kind == Kind && Entry.Variant == Variant) Selected = Index;
        FilteredCatalog.Add(Index);
    }
    if (Selected == INDEX_NONE && !FilteredCatalog.IsEmpty())
    {
        Selected = DefaultForKind != INDEX_NONE ? DefaultForKind : FilteredCatalog[0];
        Kind = Catalog[Selected].Kind;
        Variant = Catalog[Selected].Variant;
    }
    if (FilteredCatalog.IsEmpty())
    {
        CatalogSelection->SetText(BuildHint(TEXT("HouseCatalogEmpty")));
    }
    else CatalogSelection->SetText(Catalog[Selected].Label);
    const int32 PageCount = FMath::Max(1, FMath::DivideAndRoundUp(FilteredCatalog.Num(), CatalogPageSize));
    CatalogPage = FMath::Clamp(CatalogPage, 0, PageCount-1);
    PageLabel->SetText(FText::Format(BuildHint(TEXT("HouseCatalogPage")), CatalogPage+1, PageCount));
    PreviousPage->SetIsEnabled(CatalogPage > 0);
    NextPage->SetIsEnabled(CatalogPage+1 < PageCount);
    for (int32 Index = 0; Index < CategoryButtons.Num(); ++Index)
    {
        CategoryButtons[Index]->SetIsEnabled(true);
        CategoryButtons[Index]->SetBackgroundColor(Index == CatalogCategory ? FLinearColor(.8f,1.f,.7f) : FLinearColor::White);
    }
    for (int32 Index = 0; Index < LightMountButtons.Num(); ++Index)
        LightMountButtons[Index]->SetIsEnabled(Index != LightMount);
    for (int32 Index = 0; Index < StructureButtons.Num(); ++Index)
    {
        const auto Filter = static_cast<EStructureFilter>(Index);
        StructureButtons[Index]->SetVisibility(ESlateVisibility::Visible);
        StructureButtons[Index]->SetIsEnabled(Filter != StructureFilter);
    }
    for (int32 CardSlot = 0; CardSlot < CatalogButtons.Num(); ++CardSlot)
    {
        auto* Button = CatalogButtons[CardSlot].Get();
        const int32 Row = CatalogPage*CatalogPageSize + CardSlot;
        Button->Icon->SetBrushResourceObject(nullptr);
        Button->Icon->SetColorAndOpacity(FLinearColor::Transparent);
        Button->SetVisibility(FilteredCatalog.IsValidIndex(Row) ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
        if (!FilteredCatalog.IsValidIndex(Row)) continue;
        const int32 Index = FilteredCatalog[Row];
        const auto* Layout=IsValid(House)?House->GetHouseState():nullptr;
        const auto& Entry=Catalog[Index];
        const FName StockID=Entry.Variant.IsNone()?FName(*StaticEnum<EICHousePiece>()->GetNameStringByValue(int64(Entry.Kind))):Entry.Variant;
        const int32 Stock=Layout?Layout->ConstructionStock.FindRef(StockID):0;
        Button->Caption->SetText(Entry.Label);
        Button->Quantity->SetText(FText::Format(BuildHint(TEXT("HouseStockCount")), Stock));
        Button->SetToolTipText(Catalog[Index].Label);
        if(Layout && Entry.Kind==EICHousePiece::FarmPlot)
        {
            Button->Quantity->SetText(FText::Format(BuildHint(TEXT("HouseFarmCount")),Stock,Layout->OwnedFarmCount(),FICHouseBuildState::MaxFarmPlots));
            Button->SetToolTipText(ICText::Get(TEXT("AtlasFarmBuildHelp")));
        }
        Button->SetBackgroundColor(Index == Selected ? FLinearColor(.64f,.83f,.55f) : FLinearColor::White);
    }
    NextIcon = 0;
}

void UICPlayerHouseWidget::SelectCatalogEntry(int32 CardSlot)
{
    const int32 Row = CatalogPage*CatalogPageSize + CardSlot;
    if (!FilteredCatalog.IsValidIndex(Row)) return;
    const FCatalogEntry Entry = Catalog[FilteredCatalog[Row]];
    if (Tool != ETool::Place) ToolPicker->SetSelectedIndex(0);
    Moving.Invalidate();
    Kind = Entry.Kind;
    Variant = Entry.Variant;
    Rotation = 0;
    CatalogSelection->SetText(Entry.Label);
    for (int32 Index = 0; Index < CatalogButtons.Num(); ++Index)
        CatalogButtons[Index]->SetBackgroundColor(Index == CardSlot ? FLinearColor(.64f,.83f,.55f) : FLinearColor::White);
    UpdateHint();
}

void UICPlayerHouseWidget::SelectCategory(int32 Category)
{
    ToolPicker->SetSelectedIndex(0);
    CatalogCategory = Category;
    CatalogPage = 0;
    RefreshCatalog();
    UpdateHint();
}

void UICPlayerHouseWidget::SelectLightMount(int32 Mount)
{
    LightMount = Mount;
    CatalogPage = 0;
    RefreshCatalog();
    UpdateHint();
}

void UICPlayerHouseWidget::SelectStructureFilter(EStructureFilter Filter)
{
    StructureFilter = Filter;
    CatalogPage = 0;
    RefreshCatalog();
    UpdateHint();
}

void UICPlayerHouseWidget::ChangeCatalogPage(int32 Delta)
{
    CatalogPage += Delta;
    RefreshCatalog();
}

void UICPlayerHouseWidget::UpdateCutaway()
{
    FICHousePiece Part; Part.Kind = Kind;
    bCutaway = Tool == ETool::Move || (Tool == ETool::Place && Part.IsFurniture() && Kind != EICHousePiece::Stairs);
    if (IsValid(House)) House->SetBuildCutaway(bCutaway ? Storey : INDEX_NONE);
}

void UICPlayerHouseWidget::RenderCatalogIcon()
{
    if (!CatalogPanel || CatalogPanel->GetVisibility() != ESlateVisibility::Visible ||
        !CatalogButtons.IsValidIndex(NextIcon) || !FilteredCatalog.IsValidIndex(CatalogPage*CatalogPageSize + NextIcon)) return;
    const FCatalogEntry& Entry = Catalog[FilteredCatalog[CatalogPage*CatalogPageSize + NextIcon]];
    auto* Button = CatalogButtons[NextIcon++].Get();
    const FName CacheKey(*FString::Printf(TEXT("%d_%s"), int32(Entry.Kind), *Entry.Variant.ToString()));
    if (auto* Cached = IconCache.FindRef(CacheKey).Get())
    {
        Button->Thumbnail = Cached;
        Button->Icon->SetBrushResourceObject(Cached);
        Button->Icon->SetColorAndOpacity(FLinearColor::White);
        return;
    }
    FICHousePiece Part;
    Part.Kind = Entry.Kind;
    Part.Variant = Entry.Variant;
    auto* Mesh = House->GetPieceMesh(Part);
    if (!Mesh) return;
    if (!IsValid(IconStage))
    {
        FActorSpawnParameters Spawn;
        Spawn.ObjectFlags = RF_Transient;
        IconStage = GetWorld()->SpawnActor<AActor>(Spawn);
        if (!IconStage) return;
        IconMesh = NewObject<UStaticMeshComponent>(IconStage);
        IconStage->SetRootComponent(IconMesh);
        IconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        IconMesh->SetVisibleInSceneCaptureOnly(true);
        IconMesh->SetCastShadow(false);
        IconMesh->RegisterComponent();
        IconCapture = NewObject<USceneCaptureComponent2D>(IconStage);
        IconCapture->bCaptureEveryFrame = false;
        IconCapture->bCaptureOnMovement = false;
        IconCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        IconCapture->CaptureSource = SCS_FinalColorLDR;
        IconCapture->ProjectionType = ECameraProjectionMode::Orthographic;
        IconCapture->ShowOnlyComponent(IconMesh);
        IconCapture->ShowFlags.SetAtmosphere(false);
        IconCapture->ShowFlags.SetFog(false);
        IconCapture->ShowFlags.SetBloom(false);
        IconCapture->PostProcessSettings.bOverride_AutoExposureMinBrightness = true;
        IconCapture->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
        IconCapture->PostProcessSettings.AutoExposureMinBrightness = 1;
        IconCapture->PostProcessSettings.AutoExposureMaxBrightness = 1;
        IconCapture->RegisterComponent();
        for (const FVector Position : {FVector(-190,-115,180), FVector(90,130,70)})
        {
            auto* Light = NewObject<UPointLightComponent>(IconStage);
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetIntensity(2800.f);
            Light->SetAttenuationRadius(540.f);
            Light->SetCastShadows(false);
            Light->RegisterComponent();
            Light->SetWorldLocation(House->GetActorLocation() + FVector(0,0,15000) + Position);
        }
    }
    Button->Thumbnail = NewObject<UTextureRenderTarget2D>(this);
    Button->Thumbnail->ClearColor = FLinearColor(.025f,.035f,.03f,1);
    Button->Thumbnail->InitCustomFormat(144, 100, PF_B8G8R8A8, false);
    const FVector Origin = House->GetActorLocation() + FVector(0,0,15000);
    const FBox Box = Mesh->GetBoundingBox();
    const double Scale = 104. / FMath::Max(1., Box.GetSize().GetMax());
    IconMesh->EmptyOverrideMaterials();
    IconMesh->SetStaticMesh(Mesh);
    if (const auto* Style = FICHouseStyleRow::Find(Part))
        if (auto* Finish = Style->Finish.LoadSynchronous()) IconMesh->SetMaterial(Part.IsRoofSection() ? 2 : 0, Finish);
    IconMesh->SetWorldTransform(FTransform(FQuat::Identity, Origin-Box.GetCenter()*Scale, FVector(Scale)));
    const FVector Camera = FVector(-230,-240,155);
    IconCapture->SetWorldLocationAndRotation(Origin+Camera, (-Camera).Rotation());
    IconCapture->OrthoWidth = 190;
    IconCapture->TextureTarget = Button->Thumbnail;
    IconCapture->CaptureScene();
    if (IconCache.Num() >= 96) IconCache.Reset();
    IconCache.Add(CacheKey, Button->Thumbnail);
    Button->Icon->SetBrushResourceObject(Button->Thumbnail);
    Button->Icon->SetColorAndOpacity(FLinearColor::White);
}

void UICPlayerHouseWidget::UpdateHint()
{
    UpdateCutaway();
    if (!HouseHint)
        return;
    const ETool Actions[] = {ETool::Move, ETool::Remove};
    for (int32 Index = 0; Index < ActionButtons.Num(); ++Index)
        ActionButtons[Index]->SetBackgroundColor(Tool == Actions[Index] ? FLinearColor(.8f,1.f,.7f) : FLinearColor::White);
    FICHousePiece SelectedPiece;
    SelectedPiece.Kind = Kind;
    const bool bWallTool = SelectedPiece.UsesFloorEdge() || Kind == EICHousePiece::CornerPost;
    RotateButton->SetVisibility((Tool == ETool::Place && !bWallTool) || (Tool == ETool::Move && Moving.IsValid()) ?
        ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    FText Hint;
    switch (Tool)
    {
        case ETool::Place:
            if (Kind == EICHousePiece::CeilingLamp)
                Hint = BuildHint(TEXT("HouseCatalogCeilingHint"));
            else if (bWallTool)
                Hint = BuildHint(TEXT("HouseWallEdgeHint"));
            else if (SelectedPiece.AllowsFreePlacement())
                Hint = BuildHint(TEXT("HouseFreePlacementHint"));
            else
                Hint = FText::Format(Notice(TEXT("놓을 위치를 좌클릭 · 방향 {0}°")), Rotation * 90);
            break;
        case ETool::Remove:
            Hint = BuildHint(Kind == EICHousePiece::Foundation ? TEXT("HouseCatalogFoundationRemoveHint") : TEXT("HouseCatalogRemoveHint"));
            break;
        case ETool::Move:
            Hint = Moving.IsValid() ? Notice(TEXT("새 위치에 조준 후 좌클릭")) : Notice(TEXT("옮길 가구에 조준 후 좌클릭"));
            break;
    }
    HouseHint->SetText(Hint);
}

void UICPlayerHouseWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
    Super::NativeTick(Geometry, DeltaTime);
    if (!IsValid(House))
        return;
    auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    if (!PC || !PC->IsAimingHouseBuild())
        return;
    UpdatePlotLabel();
    const FVector2D Axis = MovementInput ? MovementInput->GetAxis() : FVector2D::ZeroVector;
    const bool bMoving = !Axis.IsNearlyZero();
    if (bMoving || bSentKeyboardMovement) PC->MoveDuringHouseBuild(Axis);
    bSentKeyboardMovement = bMoving;
    PreviewElapsed += DeltaTime;
    if (PreviewElapsed < 1.f / 30.f) return;
    PreviewElapsed = 0;
    RenderCatalogIcon();
    const FVector2D CursorPosition = FSlateApplication::Get().GetCursorPos();
    FVector2D Screen;
    if (ShownPlotTier != House->GetPlotTier() || bDraggingCamera || IsOverTools(CursorPosition) ||
        (Tool == ETool::Place && FilteredCatalog.IsEmpty()) ||
        !ToViewport(*PC, CursorPosition, Screen))
    {
        House->Preview(nullptr);
        if (AimLabel) AimLabel->SetText(FText::GetEmpty());
        return;
    }
    FICHousePiece Candidate;
    FLinearColor Tint = FLinearColor::White;
    FText Status;
    const FICHousePiece* Preview = nullptr;
    const bool bPlacing = Tool == ETool::Place || (Tool == ETool::Move && Moving.IsValid());
    if (bPlacing)
    {
        const auto* Layout = House->GetHouseState();
        Candidate.Storey = Storey;
        Candidate.Variant = Variant;
        if (const auto* Source = Layout ? Layout->Find(Moving) : nullptr) Candidate.Variant = Source->Variant;
        if (House->AimPiece(*PC, Screen, Kind, Rotation, Candidate))
        {
            if (!bCutaway) Storey=Candidate.Storey;
            const bool bAllowed = House->CanPlace(Candidate, Moving);
            const bool bAlreadyBuilt = !bAllowed && Layout && Layout->Pieces.ContainsByPredicate([&Candidate](const FICHousePiece& Piece)
            {
                return !Candidate.bFreePlacement && Piece.Kind == Candidate.Kind && Piece.Storey == Candidate.Storey && Piece.Cell == Candidate.Cell &&
                    (!Piece.IsWall() || Piece.Rotation == Candidate.Rotation);
            });
            if (!bAlreadyBuilt) Preview = &Candidate;
            Tint = bAllowed ? ReadyTint : BlockedTint;
            if (!House->GetBuildBounds().Contains(Candidate.Cell))
                Status = Notice(TEXT("아직 확장되지 않은 땅이에요."));
            else
                Status = bAllowed ? Notice(TEXT("설치 가능")) : bAlreadyBuilt
                    ? Notice(TEXT("이미 배치된 위치")) : Notice(TEXT("이 위치에 놓을 수 없어요."));
            if(!bAllowed && Candidate.Kind==EICHousePiece::FarmPlot && House->GetHouseState()->PlacedFarmCount()>=FICHouseBuildState::MaxFarmPlots)
                Status=ICText::Get(TEXT("AtlasFarmCapacity"));
        }
        else
            Status = Notice(TEXT("건설 구역 안의 바닥을 조준하세요."));
    }
    else if (const auto* Layout = House->GetHouseState())
    {
        const auto* Target = Layout->Find(House->AimExisting(*PC, Screen, Tool == ETool::Remove && Kind == EICHousePiece::Foundation));
        if (Target && Tool == ETool::Remove)
        {
            Preview = Target;
            const bool bAllowed = House->CanDemolish(Target->ID);
            Tint = bAllowed ? DemolishTint : BlockedTint;
            Status = bAllowed ? Notice(TEXT("철거 대상")) : Target->Kind == EICHousePiece::FarmPlot
                ? Notice(TEXT("작물을 수확한 뒤 철거하세요.")) : BuildHint(TEXT("HouseDemolishBlocked"));
        }
        else if (Target && Tool == ETool::Move && Target->AllowsFreePlacement())
        {
            Preview = Target;
            Tint = ReadyTint;
            Status = Notice(TEXT("선택 가능"));
        }
    }
    House->Preview(Preview, Tint, !bPlacing);
    if (AimLabel) AimLabel->SetText(Status);
}

void UICPlayerHouseWidget::ApplyAtAim(const FVector2D& PointerPosition)
{
    auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    if (!IsValid(House) || !PC || !PC->IsAimingHouseBuild() || IsOverTools(PointerPosition) ||
        (Tool == ETool::Place && FilteredCatalog.IsEmpty()))
        return;
    if (House->GetDisplayedPlotTier() != House->GetPlotTier())
    {
        HouseStatus->SetText(Notice(TEXT("실제 부지로 돌아가면 건축할 수 있어요.")));
        return;
    }
    FVector2D Screen;
    if (!ToViewport(*PC, PointerPosition, Screen))
        return;
    const auto* Layout = House->GetHouseState();
    if (!Layout)
        return;
    if (Tool == ETool::Place || (Tool == ETool::Move && Moving.IsValid()))
    {
        FICHousePiece Piece;
        Piece.Storey = Storey;
        Piece.Variant = Variant;
        if (const auto* Source = Layout->Find(Moving)) Piece.Variant = Source->Variant;
        const bool bAimed = House->AimPiece(*PC, Screen, Kind, Rotation, Piece);
        if (bAimed && House->Place(Piece, *PC, Moving))
        {
            Moving.Invalidate();
            HouseStatus->SetText(Notice(TEXT("배치했습니다.")));
            RefreshCatalog();
            UpdateHint();
        }
        else if (bAimed && !House->GetBuildBounds().Contains(Piece.Cell))
            HouseStatus->SetText(Notice(TEXT("부지를 확장하면 이곳에 놓을 수 있어요.")));
        else
            HouseStatus->SetText(Notice(TEXT("놓을 수 없는 위치예요. 부지와 바닥, 겹친 물건을 확인하세요.")));
        return;
    }

    const FGuid Selected = House->AimExisting(*PC, Screen, Tool == ETool::Remove && Kind == EICHousePiece::Foundation);
    const FICHousePiece* Piece = Layout->Find(Selected);
    if (!Piece)
    {
        HouseStatus->SetText(Notice(TEXT("설치한 부품이나 가구를 조준하세요.")));
        return;
    }
    if (Tool == ETool::Remove)
    {
        const bool bFarm = Piece->Kind == EICHousePiece::FarmPlot;
        const FText Failure = bFarm ? Notice(TEXT("작물을 수확한 뒤 철거하세요.")) : BuildHint(TEXT("HouseDemolishBlocked"));
        HouseStatus->SetText(House->Demolish(Selected, *PC) ? Notice(TEXT("회수했습니다.")) : Failure);
        RefreshCatalog();
    }
    else if (Tool == ETool::Move && Piece->AllowsFreePlacement())
    {
        Moving = Selected;
        Kind = Piece->Kind;
        Rotation = Piece->Rotation;
        Storey = Piece->Storey;
        if (StoreyPicker) StoreyPicker->SetSelectedIndex(Storey);
        UpdateHint();
    }
    else
        HouseStatus->SetText(Notice(TEXT("옮길 가구를 선택하세요.")));
}

void UICPlayerHouseWidget::Rotate()
{
    FICHousePiece Piece;
    Piece.Kind = Kind;
    if (Piece.UsesFloorEdge() || Kind == EICHousePiece::CornerPost) return;
    Rotation = (Rotation + 1) % 4;
    UpdateHint();
}

bool UICPlayerHouseWidget::IsOverTools(const FVector2D& ScreenPoint)
{
    const auto* Panel = GetWidgetFromName(TEXT("HousePanel"));
    return ToolPicker->IsOpen() || BedPicker->IsOpen() || (ThemePicker && ThemePicker->IsOpen()) ||
        (StoreyPicker && StoreyPicker->IsOpen()) ||
        (CatalogPanel && CatalogPanel->GetVisibility() == ESlateVisibility::Visible &&
            CatalogPanel->GetCachedGeometry().IsUnderLocation(ScreenPoint)) ||
        (Panel && Panel->GetCachedGeometry().IsUnderLocation(ScreenPoint)) ||
        (CloseButton && CloseButton->GetCachedGeometry().IsUnderLocation(ScreenPoint));
}

bool UICPlayerHouseWidget::HandleBuildKey(const FKey& Key)
{
    if (Key == EKeys::Escape || Key == EKeys::C || UICGameUserSettings::IsGamepadBackKey(Key)) GoBack();
    else if (Key == EKeys::R) Rotate();
    else if (Key == EKeys::X)
        ToolPicker->SetSelectedIndex(Tool == ETool::Remove ? 0 : 1);
    else if (UICGameUserSettings::IsGamepadAcceptKey(Key))
    {
        if (!bDraggingCamera) ApplyAtAim(FSlateApplication::Get().GetCursorPos());
    }
    else
    {
        const FKey Pieces[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven};
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Pieces); ++Index)
            if (Key == Pieces[Index])
            {
                ToolPicker->SetSelectedIndex(0);
                Kind = static_cast<EICHousePiece>(Index);
                Variant = NAME_None;
                CatalogCategory = HouseCategory(Kind);
                StructureFilter = EStructureFilter::All;
                CatalogPage = 0;
                RefreshCatalog();
                UpdateHint();
                return true;
            }
        return false;
    }
    return true;
}

FReply UICPlayerHouseWidget::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
    if (!IsOverTools(Event.GetScreenSpacePosition()))
    {
        if (Event.GetEffectingButton() == EKeys::RightMouseButton && IsValid(House))
        {
            bDraggingCamera = true;
            House->Preview(nullptr);
            return FReply::Handled().CaptureMouse(TakeWidget());
        }
        if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
        {
            if (!bDraggingCamera) ApplyAtAim(Event.GetScreenSpacePosition());
            return FReply::Handled();
        }
    }
    return Super::NativeOnMouseButtonDown(Geometry, Event);
}

FReply UICPlayerHouseWidget::NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
    if (bDraggingCamera && Event.GetEffectingButton() == EKeys::RightMouseButton)
    {
        bDraggingCamera = false;
        return FReply::Handled().ReleaseMouseCapture();
    }
    return Super::NativeOnMouseButtonUp(Geometry, Event);
}

FReply UICPlayerHouseWidget::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
    if (!bDraggingCamera)
        return Super::NativeOnMouseMove(Geometry, Event);
    if (!Event.IsMouseButtonDown(EKeys::RightMouseButton))
    {
        bDraggingCamera = false;
        return FReply::Handled().ReleaseMouseCapture();
    }
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()))
        PC->RotateHouseCamera(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()) -
            Geometry.AbsoluteToLocal(Event.GetLastScreenSpacePosition()));
    return FReply::Handled();
}

FReply UICPlayerHouseWidget::NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event)
{
    if (!IsOverTools(Event.GetScreenSpacePosition()))
        if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()); PC && PC->IsAimingHouseBuild())
        {
            PC->ZoomHouseCamera(Event.GetWheelDelta());
            return FReply::Handled();
        }
    return Super::NativeOnMouseWheel(Geometry, Event);
}

void UICPlayerHouseWidget::NativeOnMouseCaptureLost(const FCaptureLostEvent& Event)
{
    bDraggingCamera = false;
    Super::NativeOnMouseCaptureLost(Event);
}

FReply UICPlayerHouseWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (!Event.IsRepeat() && HandleBuildKey(Event.GetKey()))
        return FReply::Handled();
    return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

void UICPlayerHouseWidget::GoBack()
{
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()))
        if (PC->Menu == TEXT("PlayerHouse"))
            PC->SetMenu(TEXT(""));
}
