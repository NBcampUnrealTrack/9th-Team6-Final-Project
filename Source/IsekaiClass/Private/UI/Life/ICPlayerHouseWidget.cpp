// 집 건축과 가구 배치 화면에서 품목 선택 및 배치 조작을 관리합니다.
// 플레이어가 고른 부품·위치를 실제 집 건축 시스템에 요청하고 미리보기를 표시합니다.

#include "UI/Life/ICPlayerHouseWidget.h"
#include "UI/Framework/ICText.h"

#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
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
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Internationalization/StringTable.h"
#include "Life/World/ICPlayerHouse.h"
#include "Life/World/ICHouseStyleRow.h"
#include "Life/Production/ICConstructionCapacity.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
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
constexpr int32 DefaultCatalogPageSize = 6;
constexpr int32 PastelCatalogPageSize = 10;
const FLinearColor PastelInk(FColor::FromHex(TEXT("39314E")));
const FLinearColor PastelPaper(FColor::FromHex(TEXT("FFFBF7")));
const FLinearColor PastelOutline(FColor::FromHex(TEXT("DDCFEA")));
const FLinearColor PastelSelection(FColor::FromHex(TEXT("E0D3EF")));
const TCHAR* GardenCategoryKeys[] = {TEXT("GardenFields"), TEXT("GardenWorkstations"), TEXT("GardenPlantTree"), TEXT("GardenInterior")};
struct FGardenStationDisplay
{
    const TCHAR* VariantPrefix;
    const TCHAR* LabelKey;
    const TCHAR* GlyphName;
};
const FGardenStationDisplay GardenStationDisplays[] = {
    {TEXT("ATLAS_STATION_CRAFT_"), TEXT("GardenWorkstations"), TEXT("Craft")},
    {TEXT("ATLAS_STATION_SEW_"), TEXT("GardenSewingName"), TEXT("Sew")},
    {TEXT("ATLAS_STATION_WOOD_"), TEXT("GardenCarpentryName"), TEXT("Wood")},
    {TEXT("ATLAS_STATION_COOK_"), TEXT("GardenCookingName"), TEXT("Cook")},
    {TEXT("ATLAS_STATION_ENHANCE_"), TEXT("GardenGemName"), TEXT("Gem")},
};

bool IsPrimaryStation(FName Variant, const FGardenStationDisplay& Display)
{
    return Variant == FName(FString(Display.VariantPrefix) + TEXT("01"));
}

int32 HouseCategory(EICHousePiece Kind, FName Variant)
{
    if (FICHousePiece::IsCottageFurnishing(Kind, Variant)) return 3;
    return Kind == EICHousePiece::FarmPlot ? 0 : Kind == EICHousePiece::GardenTree ? 2 : 1;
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

void StylePastelButton(UButton& Button, const FLinearColor& Tint = PastelPaper, float Radius = 13.f)
{
    auto Style = Button.GetStyle();
    Style.Normal = FSlateRoundedBoxBrush(Tint, Radius, PastelOutline, 1.f);
    Style.Hovered = FSlateRoundedBoxBrush(PastelSelection, Radius, PastelOutline, 1.f);
    Style.Pressed = FSlateRoundedBoxBrush(FLinearColor(FColor::FromHex(TEXT("D6C2EB"))), Radius, PastelOutline, 1.f);
    Style.Disabled = Style.Normal;
    Style.NormalPadding = Style.PressedPadding = FMargin(0);
    Button.SetStyle(Style);
}

void SetPastelSelected(UButton& Button, bool bSelected, const FLinearColor& Tint, float Radius)
{
    auto Style = Button.GetStyle();
    Style.Normal = FSlateRoundedBoxBrush(bSelected ? PastelSelection : Tint, Radius,
        bSelected ? FLinearColor(FColor::FromHex(TEXT("BCA3D3"))) : PastelOutline, 1.f);
    Button.SetStyle(Style);
}

UBorder* GardenShortcut(UWidgetTree& Tree, const TCHAR* Symbol, const FLinearColor& Background)
{
    auto* Badge = Tree.ConstructWidget<UBorder>();
    Badge->SetBrush(FSlateRoundedBoxBrush(Background, 7.f));
    Badge->SetPadding(FMargin(7,2));
    Badge->SetContent(Label(Tree, nullptr, Symbol, 14, PastelInk));
    return Badge;
}

void StyleGardenTitle(UTextBlock& Title)
{
    Title.SetAutoWrapText(false);
    Title.SetWrapTextAt(0);
    Title.SetColorAndOpacity(PastelInk);
    Title.SetJustification(ETextJustify::Right);
}

void AddRightTitle(UWidgetTree& Tree, UVerticalBox& Column, UTextBlock& Title)
{
    auto* Backing = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HouseTitleBackdrop"));
    Backing->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.94f,.88f,.97f), 9.f));
    Backing->SetPadding(FMargin(14,6));
    StyleGardenTitle(Title);
    Backing->SetContent(&Title);
    if (auto* Slot = Cast<UVerticalBoxSlot>(Column.InsertChildAt(0,Backing)))
    {
        Slot->SetHorizontalAlignment(HAlign_Right);
        Slot->SetPadding(FMargin(0,0,2,8));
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

void UICPlayerHouseWidget::BuildLayout(UWidgetTree& Tree, bool bPastelDraft)
{
    const FLinearColor Body = bPastelDraft ? PastelInk : FLinearColor(.91f, .90f, .84f);
    const FLinearColor Accent = bPastelDraft ? FLinearColor(.15f,.1f,.24f) : FLinearColor(.80f, .86f, .65f);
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
    if (bPastelDraft)
    {
        StylePastelButton(*Close, FLinearColor(FColor::FromHex(TEXT("F7EFF9"))), 17.f);
        BackLabel->SetText(BuildHint(TEXT("GardenQuit")));
        BackLabel->SetFont(ICFrontendLayout::Font(19, true));
        Backplate->SetBrushColor(FLinearColor::Transparent);
    }
    BackLabel->SetAutoWrapText(false);
    BackLabel->SetJustification(ETextJustify::Center);
    if (bPastelDraft)
    {
        auto* QuitRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HouseQuitContent"));
        auto* Badge = GardenShortcut(Tree, TEXT("×"), PastelSelection);
        auto* BadgeSlot = QuitRow->AddChildToHorizontalBox(Badge);
        BadgeSlot->SetPadding(FMargin(0,0,10,0));
        BadgeSlot->SetVerticalAlignment(VAlign_Center);
        QuitRow->AddChildToHorizontalBox(BackLabel)->SetVerticalAlignment(VAlign_Center);
        auto* QuitSlot = CastChecked<UButtonSlot>(Close->AddChild(QuitRow));
        QuitSlot->SetHorizontalAlignment(HAlign_Center);
        QuitSlot->SetVerticalAlignment(VAlign_Center);
    }
    else Close->AddChild(BackLabel);
    Backplate->SetContent(Close);
    auto* BackSlot = Root->AddChildToCanvas(Backplate);
    BackSlot->SetPosition({26, 24});
    BackSlot->SetSize({230, 52});
    if (bPastelDraft)
    {
        BackSlot->SetAnchors(FAnchors(1,0));
        BackSlot->SetAlignment({1,0});
        BackSlot->SetPosition({-53,41});
        BackSlot->SetSize({159,58});

        auto* Toggle = Tree.ConstructWidget<UButton>(UButton::StaticClass(), TEXT("GardenToggleUI"));
        UsePointerFocus(*Toggle, TEXT("IsFocusable"));
        Toggle->SetCursor(EMouseCursor::Default);
        StylePastelButton(*Toggle, FLinearColor(FColor::FromHex(TEXT("EFE6FA"))), 17.f);
        auto* ToggleLabel = Label(Tree, TEXT("GardenToggleUILabel"), TEXT(""), 19, Body);
        ToggleLabel->SetText(BuildHint(TEXT("GardenHideUI")));
        ToggleLabel->SetAutoWrapText(false);
        ToggleLabel->SetJustification(ETextJustify::Center);
        Toggle->SetContent(ToggleLabel);
        auto* ToggleSlot = Root->AddChildToCanvas(Toggle);
        ToggleSlot->SetAnchors(FAnchors(1,0));
        ToggleSlot->SetAlignment({1,0});
        ToggleSlot->SetPosition({-224,41});
        ToggleSlot->SetSize({179,58});
    }

    auto* Panel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HousePanel"));
    if (bPastelDraft)
    {
        Panel->SetBrush(FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.f));
        Panel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    }
    else Panel->SetBrushColor(FLinearColor(.055f, .083f, .066f, .96f));
    Panel->SetPadding(bPastelDraft ? FMargin(0) : FMargin(18));
    Panel->SetCursor(EMouseCursor::Default);
    auto* Area = Root->AddChildToCanvas(Panel);
    Area->SetAnchors(FAnchors(bPastelDraft ? 1 : 0, 1));
    Area->SetAlignment({bPastelDraft ? 1. : 0., 1});
    Area->SetPosition(bPastelDraft ? FVector2D(-75,-28) : FVector2D(26,-28));
    Area->SetAutoSize(true);

    auto* Width = Tree.ConstructWidget<USizeBox>();
    Width->SetWidthOverride(bPastelDraft ? 700.f : 244.f);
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
    if (!bPastelDraft)
    {
        auto* PlotLabel = Label(Tree, TEXT("HousePlotLabel"), TEXT(""), 17, Accent);
        const auto StarterBounds = FICHouseBuildState::GetBuildBoundsForTier(1);
        PlotLabel->SetText(FText::Format(BuildHint(TEXT("GardenPlotSize")), 1,
            StarterBounds.Width()*2, StarterBounds.Height()*2));
        Add(PlotLabel, 12);
    }
    // Keep legacy bindings for saved widget blueprints; the player uses the compact buttons.
    for (const TCHAR* Name : {TEXT("ToolPicker"), TEXT("PiecePicker"), TEXT("VariantPicker"), TEXT("ThemePicker")})
    {
        auto* Hidden = Picker(Name);
        Hidden->SetVisibility(ESlateVisibility::Collapsed);
        Add(Hidden, 0);
    }
    const TCHAR* Names[] = {TEXT("InstallToolButton"), TEXT("MoveToolButton"), TEXT("RemoveToolButton")};
    const TCHAR* Keys[] = {TEXT("GardenInstall"), TEXT("HouseActionMove"), TEXT("GardenRemove")};
    const FLinearColor ModeTints[] = {FLinearColor(FColor::FromHex(TEXT("E3D7F4"))),
        FLinearColor(FColor::FromHex(TEXT("E5EFDF"))), FLinearColor(FColor::FromHex(TEXT("F5E0E5")))};
    const TCHAR* ModeSymbols[] = {TEXT("+"), TEXT("↔"), TEXT("-")};
    auto* Actions = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("GardenToolRow"));
    if (bPastelDraft)
    {
        auto* ActionSlot = Root->AddChildToCanvas(Actions);
        ActionSlot->SetAnchors(FAnchors(1,1));
        ActionSlot->SetAlignment({1,1});
        ActionSlot->SetPosition({-73,-80});
        ActionSlot->SetAutoSize(true);
    }
    else Add(Actions, 6);
    for (int32 Index = bPastelDraft ? 0 : 1; Index < UE_ARRAY_COUNT(Names); ++Index)
    {
        auto* Button = Tree.ConstructWidget<UICHouseCatalogButton>(UICHouseCatalogButton::StaticClass(), Names[Index]);
        UsePointerFocus(*Button, TEXT("IsFocusable"));
        if (bPastelDraft) StylePastelButton(*Button, ModeTints[Index]);
        auto* Size = Tree.ConstructWidget<USizeBox>();
        Size->SetHeightOverride(bPastelDraft ? 54 : 38);
        if (bPastelDraft) Size->SetWidthOverride(150);
        auto* Text = Label(Tree, nullptr, TEXT(""), bPastelDraft ? 17 : 15, Body);
        Text->SetText(BuildHint(!bPastelDraft && Index == 2 ? TEXT("HouseActionRemove") : Keys[Index]));
        Text->SetJustification(ETextJustify::Center);
        if (bPastelDraft)
        {
            Text->SetFont(ICFrontendLayout::Font(18, true));
            auto* Content = Tree.ConstructWidget<UHorizontalBox>();
            auto* LabelSlot = Content->AddChildToHorizontalBox(Text);
            LabelSlot->SetPadding(FMargin(17,0,0,0));
            LabelSlot->SetVerticalAlignment(VAlign_Center);
            LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
            Text->SetJustification(ETextJustify::Left);
            auto* Badge = GardenShortcut(Tree, ModeSymbols[Index], FLinearColor(1.f,1.f,1.f,.66f));
            auto* BadgeSlot = Content->AddChildToHorizontalBox(Badge);
            BadgeSlot->SetPadding(FMargin(0,0,16,0));
            BadgeSlot->SetVerticalAlignment(VAlign_Center);
            Size->SetContent(Content);
        }
        else Size->SetContent(Text);
        Button->SetContent(Size);
        auto* Slot = Actions->AddChildToHorizontalBox(Button);
        Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Slot->SetPadding(FMargin(0,0,Index == 2 ? 0 : 10,0));
    }
    auto* LegacyBedPicker = Picker(TEXT("BedPicker"));
    LegacyBedPicker->SetVisibility(ESlateVisibility::Collapsed);
    Add(LegacyBedPicker, 0);

    auto* RotateTool = Tree.ConstructWidget<UButton>(UButton::StaticClass(), TEXT("RotateButton"));
    UsePointerFocus(*RotateTool, TEXT("IsFocusable"));
    if (bPastelDraft)
    {
        auto* Footer = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HouseFooter"));
        List->AddChildToVerticalBox(Footer)->SetHorizontalAlignment(HAlign_Right);
        const auto White = FLinearColor(FColor::FromHex(TEXT("FFF8ED")));
        auto* Placement = Label(Tree, TEXT("BuildControls"), TEXT(""), 14, White);
        Placement->SetText(BuildHint(TEXT("GardenClickToPlace")));
        Placement->SetShadowColorAndOpacity(FLinearColor(.03f,.02f,.04f,.9f));
        Placement->SetShadowOffset({0,1});
        Footer->AddChildToHorizontalBox(Placement)->SetVerticalAlignment(VAlign_Center);
        StylePastelButton(*RotateTool, FLinearColor::Transparent, 5.f);
        auto* Rotation = Label(Tree, TEXT("RotateLabel"), TEXT(""), 14, White);
        Rotation->SetText(BuildHint(TEXT("GardenRotateShortcut")));
        Rotation->SetShadowColorAndOpacity(FLinearColor(.03f,.02f,.04f,.9f));
        Rotation->SetShadowOffset({0,1});
        RotateTool->AddChild(Rotation);
        auto* RotateSlot = Footer->AddChildToHorizontalBox(RotateTool);
        RotateSlot->SetPadding(FMargin(15,0,0,0));
        RotateSlot->SetVerticalAlignment(VAlign_Center);
        auto* StatusPanel = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HousePlacementFeedback"));
        auto* StatusSlot = Root->AddChildToCanvas(StatusPanel);
        StatusSlot->SetAnchors(FAnchors(0,1));
        StatusSlot->SetAlignment({0,1});
        StatusSlot->SetPosition({32,-31});
        StatusSlot->SetAutoSize(true);
        for (const auto* Name : {TEXT("HouseHint"), TEXT("AimLabel"), TEXT("HouseStatus")})
        {
            auto* LabelWidget = Label(Tree, Name, TEXT(""), 14, White);
            LabelWidget->SetShadowColorAndOpacity(FLinearColor(.03f,.02f,.04f,.9f));
            LabelWidget->SetShadowOffset({0,1});
            LabelWidget->SetWrapTextAt(420.f);
            StatusPanel->AddChildToVerticalBox(LabelWidget);
        }
    }
    else
    {
        RotateTool->AddChild(Label(Tree, TEXT("RotateLabel"), TEXT("회전 · R"), 15, Body));
        Add(RotateTool, 10);
        Add(Label(Tree, TEXT("BuildControls"), TEXT("WASD 시점 이동 · 우클릭 드래그로 회전\n휠 확대·축소 · X 철거"), 14, Body), 9);
        Add(Label(Tree, TEXT("HouseHint"), TEXT(""), 14, Body), 5);
        Add(Label(Tree, TEXT("AimLabel"), TEXT(""), 14, Accent), 4);
        Add(Label(Tree, TEXT("HouseStatus"), TEXT(""), 13, Body), 0);
    }
    BuildCatalogLayout(Tree, bPastelDraft);
}

bool UICPlayerHouseWidget::MoveTitleToCatalog(UWidgetTree& Tree)
{
    auto* Title = Cast<UTextBlock>(Tree.FindWidget(TEXT("HouseTitle")));
    if (!Title) return false;
    if (Title->GetParent() && Title->GetParent()->GetFName() == TEXT("HouseTitleBackdrop"))
    {
        StyleGardenTitle(*Title);
        return true;
    }
    auto* CatalogBorder = Cast<UBorder>(Tree.FindWidget(TEXT("HouseCatalog")));
    auto* Column = CatalogBorder ? Cast<UVerticalBox>(CatalogBorder->GetContent()) : nullptr;
    if (!Column) return false;
    Title->RemoveFromParent();
    if (auto* OldHeader = Tree.FindWidget(TEXT("HouseCatalogTitle"))) OldHeader->RemoveFromParent();
    AddRightTitle(Tree, *Column, *Title);
    return true;
}

void UICPlayerHouseWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!ToolPicker || !PiecePicker || !BedPicker || !HouseStatus || !HouseHint || !RotateButton || !CloseButton)
        return;
    const bool bPastelLayout = GetWidgetFromName(TEXT("HouseDraftDetail")) != nullptr;
    if (bPastelLayout) CatalogCategory = 1;
    if (WidgetTree && !bPastelLayout)
        WidgetTree->ForEachWidget([](UWidget* Widget)
        {
            if (auto* Label = Cast<UTextBlock>(Widget))
            {
                const int32 FontSize = FMath::RoundToInt(Label->GetFont().Size);
                Label->SetFont(ICFrontendLayout::Font(FontSize, FontSize >= 24));
            }
        });
    SetIsFocusable(true);
    if (auto* Title = Cast<UTextBlock>(GetWidgetFromName(TEXT("HouseTitle"))))
        Title->SetText(BuildHint(TEXT("GardenDecorTitle")));
    if (auto* Title = Cast<UTextBlock>(GetWidgetFromName(TEXT("HouseCatalogTitle"))))
        Title->SetText(BuildHint(TEXT("GardenCatalogTitle")));
    for (const auto* Name : {TEXT("AutomaticStoreyLabel"), TEXT("PlotPreviewLabel"), TEXT("PlotPreviewRow"),
        TEXT("HouseCatalogTheme"), TEXT("HouseLightMountRow"), TEXT("HouseStructureRow")})
        if (auto* Control = GetWidgetFromName(Name)) Control->SetVisibility(ESlateVisibility::Collapsed);
    if (auto* Controls = Cast<UTextBlock>(GetWidgetFromName(TEXT("BuildControls"))))
        Controls->SetText(bPastelLayout ? BuildHint(TEXT("GardenClickToPlace")) :
            ICLocalization::Localize(Notice(TEXT("WASD 시점 이동 · 우클릭 드래그로 회전\n휠 확대·축소 · X 철거"))));
    if (bPastelLayout)
    {
        if (auto* QuitLabel = Cast<UTextBlock>(GetWidgetFromName(TEXT("CloseLabel"))))
            QuitLabel->SetText(BuildHint(TEXT("GardenQuit")));
        if (auto* RotateText = Cast<UTextBlock>(GetWidgetFromName(TEXT("RotateLabel"))))
            RotateText->SetText(BuildHint(TEXT("GardenRotateShortcut")));
    }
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
    if (auto* Toggle = Cast<UButton>(GetWidgetFromName(TEXT("GardenToggleUI"))))
        Toggle->OnClicked.AddUniqueDynamic(this, &ThisClass::ToggleGardenUI);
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
    const TCHAR* ActionNames[] = {TEXT("InstallToolButton"), TEXT("RemoveToolButton"), TEXT("MoveToolButton")};
    ActionButtons.SetNum(UE_ARRAY_COUNT(ActionNames));
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(ActionNames); ++Index)
        if (auto* Button = Cast<UICHouseCatalogButton>(GetWidgetFromName(ActionNames[Index])))
        {
            Button->InitializeClick();
            Button->Click.BindUObject(this, &ThisClass::SelectTool, Index);
            ActionButtons[Index] = Button;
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
        const FText Format = BuildHint(GetWidgetFromName(TEXT("HouseDraftDetail")) ? TEXT("GardenTierLabel") : TEXT("GardenPlotSize"));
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

void UICPlayerHouseWidget::BuildCatalogLayout(UWidgetTree& Tree, bool bPastelDraft)
{
    auto* Root = CastChecked<UCanvasPanel>(Tree.RootWidget);
    const FLinearColor Body = bPastelDraft ? PastelInk : FLinearColor(.91f,.90f,.84f);
    const FLinearColor Accent = bPastelDraft ? FLinearColor(FColor::FromHex(TEXT("655676"))) : FLinearColor(.80f,.86f,.65f);
    const FLinearColor SlotTint(FColor::FromHex(TEXT("FAF6F2")));
    const auto MakeButton = [&Tree, Body, bPastelDraft](FText Title, FName Name)
    {
        auto* Button = Tree.ConstructWidget<UICHouseCatalogButton>(UICHouseCatalogButton::StaticClass(), Name);
        UsePointerFocus(*Button, TEXT("IsFocusable"));
        if (bPastelDraft) StylePastelButton(*Button, PastelPaper, 18.f);
        if (!Title.IsEmpty())
        {
            auto* Text = Label(Tree, nullptr, TEXT(""), bPastelDraft ? 16 : 14, Body);
            Text->SetText(Title);
            Text->SetJustification(ETextJustify::Center);
            Text->SetAutoWrapText(false);
            auto* TextSlot = CastChecked<UButtonSlot>(Button->AddChild(Text));
            TextSlot->SetHorizontalAlignment(HAlign_Center);
            TextSlot->SetVerticalAlignment(VAlign_Center);
            if (bPastelDraft) TextSlot->SetPadding(FMargin(17,6));
        }
        return Button;
    };

    auto* Panel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HouseCatalog"));
    Panel->SetBrushColor(FLinearColor(.055f,.083f,.066f,.96f));
    Panel->SetPadding(FMargin(12));
    if (bPastelDraft)
    {
        FSlateBrush CatalogPaperBrush;
        CatalogPaperBrush.DrawAs = ESlateBrushDrawType::Image;
        CatalogPaperBrush.SetResourceObject(LoadObject<UTexture2D>(nullptr,
            TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Party/T_IC_PartyMenuSheet.T_IC_PartyMenuSheet")));
        Panel->SetBrush(CatalogPaperBrush);
        Panel->SetBrushColor(FLinearColor::White);
        Panel->SetPadding(FMargin(36,38,36,80));
        Panel->SetRenderTransformPivot({1,1});
        Panel->SetRenderScale({1.16,1.16});
    }
    Panel->SetCursor(EMouseCursor::Default);
    auto* PanelSlot = Root->AddChildToCanvas(Panel);
    PanelSlot->SetAnchors(FAnchors(1, 1));
    PanelSlot->SetAlignment(FVector2D(1, 1));
    PanelSlot->SetPosition(bPastelDraft ? FVector2D(-34,-156) : FVector2D(-26,-28));
    PanelSlot->SetAutoSize(true);
    auto* List = Tree.ConstructWidget<UVerticalBox>();
    Panel->SetContent(List);
    auto* Header = Label(Tree, TEXT("HouseTitle"), TEXT(""), bPastelDraft ? 29 : 21, PastelInk);
    Header->SetText(BuildHint(TEXT("GardenDecorTitle")));
    if (bPastelDraft)
    {
        auto* Head = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HouseTitleRow"));
        List->AddChildToVerticalBox(Head)->SetPadding(FMargin(44,0,1,13));
        Header->SetAutoWrapText(false);
        Head->AddChildToHorizontalBox(Header)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        auto* Tier = Label(Tree, TEXT("HousePlotLabel"), TEXT(""), 16, Accent);
        Tier->SetText(FText::Format(BuildHint(TEXT("GardenTierLabel")), 1));
        Tier->SetAutoWrapText(false);
        Tier->SetJustification(ETextJustify::Right);
        Head->AddChildToHorizontalBox(Tier)->SetVerticalAlignment(VAlign_Center);
    }
    else AddRightTitle(Tree, *List, *Header);
    auto* Categories = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HouseCategoryRow"));
    auto* TabsSlot = List->AddChildToVerticalBox(Categories);
    if (bPastelDraft) TabsSlot->SetHorizontalAlignment(HAlign_Left);
    int32 CategoryIndex=0;
    for (const TCHAR* Key : GardenCategoryKeys)
    {
        auto* Button = MakeButton(BuildHint(Key), *FString::Printf(TEXT("HouseCategory%d"),CategoryIndex++));
        auto* CardSlot = Categories->AddChildToHorizontalBox(Button);
        CardSlot->SetPadding(bPastelDraft ? FMargin(0,0,8,0) : FMargin(2));
        if (!bPastelDraft) CardSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    }
    auto* Details = List;
    auto* Grid = List;
    if (bPastelDraft)
    {
        auto* Columns = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HouseDraftColumns"));
        List->AddChildToVerticalBox(Columns)->SetPadding(FMargin(0,12,0,0));
        auto* DetailPanel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HouseDraftDetail"));
        DetailPanel->SetBrush(FSlateRoundedBoxBrush(PastelPaper, 14.f));
        DetailPanel->SetPadding(FMargin(14,12));
        Columns->AddChildToHorizontalBox(DetailPanel)->SetPadding(FMargin(0,0,11,0));
        auto* DetailSize = Tree.ConstructWidget<USizeBox>();
        DetailSize->SetWidthOverride(147);
        DetailPanel->SetContent(DetailSize);
        Details = Tree.ConstructWidget<UVerticalBox>();
        DetailSize->SetContent(Details);
        auto* GridPanel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HouseDraftGrid"));
        GridPanel->SetBrush(FSlateRoundedBoxBrush(PastelPaper, 14.f));
        GridPanel->SetPadding(FMargin(9,8,9,6));
        Columns->AddChildToHorizontalBox(GridPanel);
        Grid = Tree.ConstructWidget<UVerticalBox>();
        GridPanel->SetContent(Grid);
    }
    const int32 ColumnsPerRow = (bPastelDraft ? PastelCatalogPageSize : DefaultCatalogPageSize) / 2;
    for (int32 Row = 0; Row < 2; ++Row)
    {
        auto* Cards = Tree.ConstructWidget<UHorizontalBox>();
        Grid->AddChildToVerticalBox(Cards);
        for (int32 Column = 0; Column < ColumnsPerRow; ++Column)
        {
            const int32 Index=Row*ColumnsPerRow+Column;
            auto* Button = MakeButton(FText::GetEmpty(), *FString::Printf(TEXT("HouseCatalogCard%d"),Index));
            auto* CardSlot = Cards->AddChildToHorizontalBox(Button);
            CardSlot->SetPadding(bPastelDraft ? FMargin(2.5f,3) : FMargin(3));
            if (bPastelDraft) StylePastelButton(*Button, SlotTint, 9.f);
            auto* Size = Tree.ConstructWidget<USizeBox>();
            Size->SetWidthOverride(bPastelDraft ? 111 : 116);
            Size->SetHeightOverride(bPastelDraft ? 111 : 132);
            Button->SetContent(Size);
            auto* Tile = Tree.ConstructWidget<UVerticalBox>();
            auto* TileOverlay = bPastelDraft ? Tree.ConstructWidget<UOverlay>() : nullptr;
            Size->SetContent(TileOverlay ? static_cast<UWidget*>(TileOverlay) : Tile);
            if (TileOverlay)
            {
                auto* TileSlot = TileOverlay->AddChildToOverlay(Tile);
                TileSlot->SetHorizontalAlignment(HAlign_Fill);
                TileSlot->SetVerticalAlignment(VAlign_Fill);
            }
            auto* ImageSize = Tree.ConstructWidget<USizeBox>();
            ImageSize->SetHeightOverride(bPastelDraft ? 70 : 80);
            if (bPastelDraft) ImageSize->SetWidthOverride(76);
            auto* IconSlot = Tile->AddChildToVerticalBox(ImageSize);
            if (bPastelDraft)
            {
                IconSlot->SetHorizontalAlignment(HAlign_Center);
                IconSlot->SetPadding(FMargin(0,11,0,1));
            }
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
            if (TileOverlay)
            {
                auto* QuantitySlot = TileOverlay->AddChildToOverlay(Quantity);
                QuantitySlot->SetHorizontalAlignment(HAlign_Right);
                QuantitySlot->SetVerticalAlignment(VAlign_Top);
                QuantitySlot->SetPadding(FMargin(0,6,9,0));
            }
            else Tile->AddChildToVerticalBox(Quantity);
        }
    }
    auto* CatalogSelection = Label(Tree, TEXT("HouseCatalogSelection"), TEXT(""), bPastelDraft ? 22 : 14, bPastelDraft ? PastelInk : Accent);
    Details->AddChildToVerticalBox(CatalogSelection)->SetPadding(bPastelDraft ? FMargin(0,0,0,4) : FMargin(4));
    if (bPastelDraft)
    {
        CatalogSelection->SetFont(ICFrontendLayout::Font(22, true));
        Details->AddChildToVerticalBox(Label(Tree, TEXT("HouseDetailCategory"), TEXT(""), 13, Accent));
        auto* DetailIconSize = Tree.ConstructWidget<USizeBox>();
        DetailIconSize->SetHeightOverride(111);
        DetailIconSize->SetWidthOverride(122);
        auto* DetailIcon = Tree.ConstructWidget<UImage>(UImage::StaticClass(), TEXT("HouseDraftItemIcon"));
        DetailIcon->SetColorAndOpacity(FLinearColor::Transparent);
        DetailIconSize->SetContent(DetailIcon);
        auto* DetailImageSlot = Details->AddChildToVerticalBox(DetailIconSize);
        DetailImageSlot->SetPadding(FMargin(0,7,0,5));
        DetailImageSlot->SetHorizontalAlignment(HAlign_Center);
        auto* Description = Label(Tree, TEXT("HouseDetailDescription"), TEXT(""), 13, Accent);
        Description->SetWrapTextAt(147.f);
        Details->AddChildToVerticalBox(Description)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        auto* StockBadge = Tree.ConstructWidget<UBorder>();
        StockBadge->SetBrush(FSlateRoundedBoxBrush(FLinearColor(FColor::FromHex(TEXT("EEE3F6"))), 8.f));
        StockBadge->SetPadding(FMargin(6,9));
        auto* StockText = Label(Tree, TEXT("HouseDraftStock"), TEXT(""), 14, PastelInk);
        StockText->SetJustification(ETextJustify::Center);
        StockBadge->SetContent(StockText);
        Details->AddChildToVerticalBox(StockBadge)->SetPadding(FMargin(0,6,0,1));

        auto* Palette = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HouseCatalogGlyphs"));
        Palette->SetVisibility(ESlateVisibility::Collapsed);
        List->AddChildToVerticalBox(Palette);
        for (const auto& Display : GardenStationDisplays)
        {
            const FString Name = FString(TEXT("T_IC_Garden_")) + Display.GlyphName;
            const FString Asset = FString(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Garden/")) + Name + TEXT(".") + Name;
            auto* Glyph = Tree.ConstructWidget<UImage>(UImage::StaticClass(), *FString::Printf(TEXT("HouseGlyph%s"), Display.GlyphName));
            Glyph->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr, *Asset));
            Palette->AddChildToHorizontalBox(Glyph);
        }
    }
    auto* PagingRow = Tree.ConstructWidget<UHorizontalBox>();
    auto* PagingSlot = Grid->AddChildToVerticalBox(PagingRow);
    if (bPastelDraft)
    {
        PagingSlot->SetHorizontalAlignment(HAlign_Center);
        PagingSlot->SetPadding(FMargin(0,1,0,0));
    }
    auto* Back = MakeButton(BuildHint(TEXT("HouseCatalogPrevious")), TEXT("HouseCatalogPrevious"));
    PagingRow->AddChildToHorizontalBox(Back);
    auto* PageLabel = Label(Tree, TEXT("HouseCatalogPageLabel"), TEXT(""), 14, Body);
    PageLabel->SetJustification(ETextJustify::Center);
    if (bPastelDraft)
        PagingRow->AddChildToHorizontalBox(PageLabel)->SetPadding(FMargin(22,5));
    else PagingRow->AddChildToHorizontalBox(PageLabel)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Forward = MakeButton(BuildHint(TEXT("HouseCatalogNext")), TEXT("HouseCatalogNext"));
    PagingRow->AddChildToHorizontalBox(Forward);
    if (bPastelDraft)
    {
        for (auto* Arrow : {Back,Forward})
        {
            StylePastelButton(*Arrow, FLinearColor::Transparent);
            auto Style = Arrow->GetStyle();
            Style.Normal = Style.Disabled = FSlateBrush();
            Style.Normal.DrawAs = Style.Disabled.DrawAs = ESlateBrushDrawType::NoDrawType;
            Arrow->SetStyle(Style);
            auto* Glyph = CastChecked<UTextBlock>(Arrow->GetContent());
            Glyph->SetText(FText::AsCultureInvariant(Arrow == Back ? TEXT("❮") : TEXT("❯")));
            Glyph->SetColorAndOpacity(FLinearColor(FColor::FromHex(TEXT("927AB3"))));
            CastChecked<UButtonSlot>(Glyph->Slot)->SetPadding(FMargin(3,0));
        }
    }
}

void UICPlayerHouseWidget::InitializeCatalog()
{
    CatalogPanel=GetWidgetFromName(TEXT("HouseCatalog"));
    CatalogSelection=Cast<UTextBlock>(GetWidgetFromName(TEXT("HouseCatalogSelection")));
    PageLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("HouseCatalogPageLabel")));
    const auto BindButton=[this](FName Name)
    {
        auto* Button=Cast<UICHouseCatalogButton>(GetWidgetFromName(Name));
        if(Button)Button->InitializeClick();
        return Button;
    };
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
    for (int32 Index = 0; Index < 5; ++Index)
        if (auto* Button = BindButton(*FString::Printf(TEXT("HouseCategory%d"), Index)))
        {
            if (Index >= UE_ARRAY_COUNT(GardenCategoryKeys))
            {
                Button->SetVisibility(ESlateVisibility::Collapsed);
                continue;
            }
            if (auto* Caption = Cast<UTextBlock>(Button->GetContent()))
                Caption->SetText(BuildHint(GardenCategoryKeys[Index]));
            Button->Click.BindUObject(this, &ThisClass::SelectCategory, Index);
            CategoryButtons.Add(Button);
        }
    for(int32 Index=0;Index<PastelCatalogPageSize;++Index)
        if(auto* Button=BindButton(*FString::Printf(TEXT("HouseCatalogCard%d"),Index)))
        {
            Button->Icon=Cast<UImage>(GetWidgetFromName(*FString::Printf(TEXT("HouseCatalogIcon%d"),Index)));
            Button->Caption=Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("HouseCatalogCaption%d"),Index)));
            Button->Quantity=Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("HouseCatalogQuantity%d"),Index)));
            if(!Button->Icon||!Button->Caption||!Button->Quantity)break;
            Button->Click.BindUObject(this,&ThisClass::SelectCatalogEntry,Index);
            CatalogButtons.Add(Button);
        }
    if(!CatalogSelection||!PageLabel||!PreviousPage||!NextPage||CatalogButtons.IsEmpty())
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
        const bool bStandardConstruction = FICHousePiece::IsGardenConstruction(PieceKind);
        if (FICHousePiece::IsCottageFurnishing(PieceKind))
        {
            Catalog.Add({PieceKind, NAME_None, BuildHint(PieceKind == EICHousePiece::Bed ? TEXT("GardenBed") : TEXT("GardenHomeChest"))});
            continue;
        }
        if (!bStandardConstruction && PieceKind != EICHousePiece::GardenTree && PieceKind != EICHousePiece::Desk) continue;
        const int32 Count = Catalog.Num();
        for (FName Row : Rows)
        {
            const auto* Style = Table->FindRow<FICHouseStyleRow>(Row, TEXT("House catalog"));
            if (Style->bRetiredFromConstruction || Style->Kind != PieceKind || Style->Mesh.IsNull()) continue;
            if (!FICHousePiece::IsGardenConstruction(PieceKind, Row) && !FICHousePiece::IsCottageFurnishing(PieceKind, Row) &&
                PieceKind != EICHousePiece::GardenTree) continue;
            FText DisplayName = ICLocalization::Localize(Style->DisplayName);
            if (GetWidgetFromName(TEXT("HouseDraftDetail")))
                for (const auto& Display : GardenStationDisplays)
                    if (IsPrimaryStation(Row, Display))
                    {
                        DisplayName = BuildHint(Display.LabelKey);
                        break;
                    }
            Catalog.Add({PieceKind, Row, DisplayName});
        }
        if (Catalog.Num() == Count && bStandardConstruction)
            Catalog.Add({PieceKind, NAME_None, FText::FromString(PiecePicker->GetOptionAtIndex(Index))});
    }
}

void UICPlayerHouseWidget::RefreshCatalog()
{
    if (!CatalogPanel) return;
    const int32 CatalogPageSize = CatalogButtons.Num();
    const bool bPastelDraft = GetWidgetFromName(TEXT("HouseDraftDetail")) != nullptr;
    CatalogPanel->SetVisibility(bGardenUIHidden ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    FilteredCatalog.Reset();
    int32 Selected = INDEX_NONE;
    int32 DefaultForKind = INDEX_NONE;
    for (int32 Index = 0; Index < Catalog.Num(); ++Index)
    {
        const auto& Entry = Catalog[Index];
        if (HouseCategory(Entry.Kind, Entry.Variant) != CatalogCategory) continue;
        if (Entry.Kind == Kind && DefaultForKind == INDEX_NONE) DefaultForKind = Index;
        if (Entry.Kind == Kind && Entry.Variant == Variant) Selected = Index;
        FilteredCatalog.Add(Index);
    }
    if (bPastelDraft && CatalogCategory == 1)
    {
        TArray<int32> Featured;
        for (const auto& Display : GardenStationDisplays)
            if (const auto* Primary = FilteredCatalog.FindByPredicate([&](int32 Index)
                { return IsPrimaryStation(Catalog[Index].Variant, Display); }))
                Featured.Add(*Primary);
        if (!Featured.IsEmpty())
        {
            FilteredCatalog.RemoveAll([&](int32 Index) { return Featured.Contains(Index); });
            while (Featured.Num() < CatalogPageSize && !FilteredCatalog.IsEmpty()) Featured.Add(INDEX_NONE);
            FilteredCatalog.Insert(Featured, 0);
        }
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
    if (auto* Category = Cast<UTextBlock>(GetWidgetFromName(TEXT("HouseDetailCategory"))))
        Category->SetText(Selected == INDEX_NONE ? FText::GetEmpty() : BuildHint(CatalogCategory == 1 ?
            TEXT("GardenStationKind") : GardenCategoryKeys[CatalogCategory]));
    if (auto* Description = Cast<UTextBlock>(GetWidgetFromName(TEXT("HouseDetailDescription"))))
    {
        const TCHAR* Descriptions[] = {TEXT("GardenFieldDescription"), TEXT("GardenStationDescription"),
            TEXT("GardenTreeDescription"), TEXT("GardenInteriorDescription")};
        Description->SetText(Selected == INDEX_NONE ? FText::GetEmpty() : BuildHint(Descriptions[CatalogCategory]));
    }
    if (auto* DetailIcon = Cast<UImage>(GetWidgetFromName(TEXT("HouseDraftItemIcon"))))
    {
        DetailIcon->SetBrushResourceObject(nullptr);
        DetailIcon->SetColorAndOpacity(FLinearColor::Transparent);
    }
    if (auto* Stock = Cast<UTextBlock>(GetWidgetFromName(TEXT("HouseDraftStock"))))
    {
        FICHousePiece SelectedPiece;
        SelectedPiece.Kind = Kind;
        SelectedPiece.Variant = Variant;
        const auto* Layout = IsValid(House) ? House->GetHouseState() : nullptr;
        Stock->SetText(Selected == INDEX_NONE ? FText::GetEmpty() :
            FText::Format(BuildHint(TEXT("GardenAvailableCount")), Layout ? Layout->ConstructionStock.FindRef(SelectedPiece.GetStockID()) : 0));
    }
    const int32 PageCount = FMath::Max(1, FMath::DivideAndRoundUp(FilteredCatalog.Num(), CatalogPageSize));
    CatalogPage = FMath::Clamp(CatalogPage, 0, PageCount-1);
    PageLabel->SetText(FText::Format(BuildHint(TEXT("HouseCatalogPage")), CatalogPage+1, PageCount));
    PreviousPage->SetIsEnabled(CatalogPage > 0);
    NextPage->SetIsEnabled(CatalogPage+1 < PageCount);
    for (int32 Index = 0; Index < CategoryButtons.Num(); ++Index)
    {
        CategoryButtons[Index]->SetIsEnabled(true);
        if (bPastelDraft) SetPastelSelected(*CategoryButtons[Index], Index == CatalogCategory, PastelPaper, 18.f);
        else CategoryButtons[Index]->SetBackgroundColor(Index == CatalogCategory ? FLinearColor(.8f,1.f,.7f) : FLinearColor::White);
    }
    for (int32 CardSlot = 0; CardSlot < CatalogButtons.Num(); ++CardSlot)
    {
        auto* Button = CatalogButtons[CardSlot].Get();
        const int32 Row = CatalogPage*CatalogPageSize + CardSlot;
        Button->Icon->SetBrushResourceObject(nullptr);
        Button->Icon->SetColorAndOpacity(FLinearColor::Transparent);
        const bool bHasEntry = FilteredCatalog.IsValidIndex(Row) && Catalog.IsValidIndex(FilteredCatalog[Row]);
        Button->SetIsEnabled(bHasEntry || bPastelDraft);
        Button->SetVisibility(bHasEntry ? ESlateVisibility::Visible :
            bPastelDraft ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
        if (!bHasEntry)
        {
            Button->Caption->SetText(FText::GetEmpty());
            Button->Quantity->SetText(FText::GetEmpty());
            if (bPastelDraft) SetPastelSelected(*Button, false, FLinearColor(FColor::FromHex(TEXT("FAF6F2"))), 9.f);
            continue;
        }
        const int32 Index = FilteredCatalog[Row];
        const auto* Layout=IsValid(House)?House->GetHouseState():nullptr;
        const auto& Entry=Catalog[Index];
        FICHousePiece Piece;
        Piece.Kind = Entry.Kind;
        Piece.Variant = Entry.Variant;
        const int32 Stock = Layout ? Layout->ConstructionStock.FindRef(Piece.GetStockID()) : 0;
        Button->Caption->SetText(Entry.Label);
        Button->Quantity->SetText(bPastelDraft ? FText::AsNumber(Stock) : FText::Format(BuildHint(TEXT("HouseStockCount")), Stock));
        if(Layout && Entry.Kind==EICHousePiece::FarmPlot)
        {
            if (!bPastelDraft) Button->Quantity->SetText(FText::Format(BuildHint(TEXT("HouseFarmCount")),Stock,Layout->OwnedFarmCount(),FICHouseBuildState::MaxFarmPlots));
        }
        if (bPastelDraft) SetPastelSelected(*Button, Index == Selected, FLinearColor(FColor::FromHex(TEXT("FAF6F2"))), 9.f);
        else Button->SetBackgroundColor(Index == Selected ? FLinearColor(.64f,.83f,.55f) : FLinearColor::White);
    }
    NextIcon = 0;
}

void UICPlayerHouseWidget::SelectCatalogEntry(int32 CardSlot)
{
    const int32 CatalogPageSize = CatalogButtons.Num();
    const int32 Row = CatalogPage*CatalogPageSize + CardSlot;
    if (!FilteredCatalog.IsValidIndex(Row) || !Catalog.IsValidIndex(FilteredCatalog[Row])) return;
    const FCatalogEntry Entry = Catalog[FilteredCatalog[Row]];
    const int32 Page = CatalogPage;
    FICHousePiece Selected;
    Selected.Kind = Entry.Kind;
    Selected.Variant = Entry.Variant;
    const auto* Layout = IsValid(House) ? House->GetHouseState() : nullptr;
    const bool bOutOfStock = Layout && Layout->ConstructionStock.FindRef(Selected.GetStockID()) <= 0;
    TArray<FICHousePiece> Placed;
    if (bOutOfStock)
        Placed = Layout->Pieces.FilterByPredicate([&Selected](const FICHousePiece& Piece)
            { return Piece.Kind == Selected.Kind && Piece.Variant == Selected.Variant; });

    ToolPicker->SetSelectedIndex(static_cast<int32>(Placed.IsEmpty() ? ETool::Place : ETool::Move));
    CatalogPage = Page;
    Kind = Selected.Kind;
    Variant = Selected.Variant;
    Moving = Placed.Num() == 1 ? Placed[0].ID : FGuid();
    Rotation = Moving.IsValid() ? Placed[0].Rotation : 0;
    HouseStatus->SetText(bOutOfStock && Placed.IsEmpty() ? BuildHint(TEXT("GardenNoPlacementStock")) : FText::GetEmpty());
    RefreshCatalog();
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

void UICPlayerHouseWidget::ChangeCatalogPage(int32 Delta)
{
    CatalogPage += Delta;
    RefreshCatalog();
}

void UICPlayerHouseWidget::UpdateCutaway()
{
    FICHousePiece Part; Part.Kind = Kind;
    bCutaway = Tool != ETool::Place || Part.IsFurniture();
    if (IsValid(House)) House->SetBuildCutaway(bCutaway ? Storey : INDEX_NONE);
}

void UICPlayerHouseWidget::RenderCatalogIcon()
{
    const int32 CatalogPageSize = CatalogButtons.Num();
    if (!CatalogPanel || CatalogPanel->GetVisibility() != ESlateVisibility::Visible ||
        !CatalogButtons.IsValidIndex(NextIcon) || !FilteredCatalog.IsValidIndex(CatalogPage*CatalogPageSize + NextIcon)) return;
    const int32 CatalogIndex = FilteredCatalog[CatalogPage*CatalogPageSize + NextIcon];
    auto* Button = CatalogButtons[NextIcon++].Get();
    if (!Catalog.IsValidIndex(CatalogIndex)) return;
    const FCatalogEntry& Entry = Catalog[CatalogIndex];
    const auto ShowIcon = [this, &Entry, Button](UTexture* Texture)
    {
        Button->Icon->SetBrushResourceObject(Texture);
        Button->Icon->SetColorAndOpacity(FLinearColor::White);
        if (Entry.Kind == Kind && Entry.Variant == Variant)
            if (auto* Detail = Cast<UImage>(GetWidgetFromName(TEXT("HouseDraftItemIcon"))))
            {
                Detail->SetBrushResourceObject(Texture);
                Detail->SetColorAndOpacity(FLinearColor::White);
            }
    };
    const FName IconKey = Entry.Variant.IsNone()
        ? FName(StaticEnum<EICHousePiece>()->GetNameStringByValue(int64(Entry.Kind)))
        : Entry.Variant;
    if (const auto* Icon = CatalogIcons.Find(IconKey))
    {
        if (auto* Texture = Icon->LoadSynchronous())
        {
            ShowIcon(Texture);
            return;
        }
    }
    for (const auto& Display : GardenStationDisplays)
        if (Entry.Variant.ToString().StartsWith(Display.VariantPrefix))
        {
            if (const auto* Glyph = Cast<UImage>(GetWidgetFromName(*FString::Printf(TEXT("HouseGlyph%s"),Display.GlyphName))))
                if (auto* Texture = Cast<UTexture>(Glyph->GetBrush().GetResourceObject()))
                {
                    ShowIcon(Texture);
                    return;
                }
            break;
        }
    const FName CacheKey(*FString::Printf(TEXT("%d_%s"), int32(Entry.Kind), *Entry.Variant.ToString()));
    if (auto* Cached = IconCache.FindRef(CacheKey).Get())
    {
        Button->Thumbnail = Cached;
        ShowIcon(Cached);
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
    ShowIcon(Button->Thumbnail);
}

void UICPlayerHouseWidget::UpdateHint()
{
    UpdateCutaway();
    if (!HouseHint)
        return;
    const bool bPastel = GetWidgetFromName(TEXT("HouseDraftDetail")) != nullptr;
    for (int32 Index = 0; Index < ActionButtons.Num(); ++Index)
        if (auto* Button = ActionButtons[Index].Get())
        {
            const bool bSelected = Index == static_cast<int32>(Tool);
            if (bPastel)
            {
                auto Style = Button->GetStyle();
                Style.Normal.OutlineSettings.Color = bSelected ? FSlateColor(FLinearColor(FColor::FromHex(TEXT("BCA3D3")))) : FSlateColor(PastelOutline);
                Style.Normal.OutlineSettings.Width = bSelected ? 1.6f : 1.f;
                Button->SetStyle(Style);
            }
            else Button->SetBackgroundColor(bSelected ? FLinearColor(.8f,1.f,.7f) : FLinearColor::White);
        }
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
            else if (FICHousePiece::IsCottageFurnishing(Kind, Variant))
                Hint = BuildHint(TEXT("GardenInteriorPlaceHint"));
            else if (Kind == EICHousePiece::GardenTree)
                Hint = BuildHint(TEXT("GardenPlantHint"));
            else if (SelectedPiece.AllowsFreePlacement())
                Hint = BuildHint(TEXT("HouseFreePlacementHint"));
            else
                Hint = FText::Format(Notice(TEXT("놓을 위치를 좌클릭 · 방향 {0}°")), Rotation * 90);
            break;
        case ETool::Remove:
            Hint = BuildHint(Kind == EICHousePiece::Foundation ? TEXT("HouseCatalogFoundationRemoveHint") : TEXT("HouseCatalogRemoveHint"));
            break;
        case ETool::Move:
            Hint = BuildHint(Moving.IsValid() ? TEXT("GardenMovingPlacedHint") : TEXT("GardenSelectPlacedHint"));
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
            if (Tool == ETool::Place && Layout && Layout->ConstructionStock.FindRef(Candidate.GetStockID()) <= 0)
                Status = BuildHint(TEXT("GardenNoPlacementStock"));
            else if (!House->GetBuildBounds().Contains(Candidate.Cell))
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
        HouseStatus->SetText(BuildHint(TEXT("GardenActualPlotHint")));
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
        Piece.Kind = Kind;
        if (Tool == ETool::Place && Layout->ConstructionStock.FindRef(Piece.GetStockID()) <= 0)
        {
            HouseStatus->SetText(BuildHint(TEXT("GardenNoPlacementStock")));
            return;
        }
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
        HouseStatus->SetText(BuildHint(TEXT("GardenSelectPlacedHint")));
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
        HouseStatus->SetText(BuildHint(TEXT("GardenSelectPlacedHint")));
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
    const auto IsOverVisible = [&ScreenPoint](const UWidget* Widget)
    {
        return Widget && Widget->IsVisible() && Widget->GetCachedGeometry().IsUnderLocation(ScreenPoint);
    };
    return ToolPicker->IsOpen() || BedPicker->IsOpen() || (ThemePicker && ThemePicker->IsOpen()) ||
        (StoreyPicker && StoreyPicker->IsOpen()) ||
        IsOverVisible(CatalogPanel) || IsOverVisible(GetWidgetFromName(TEXT("HousePanel"))) ||
        IsOverVisible(GetWidgetFromName(TEXT("GardenToolRow"))) ||
        IsOverVisible(GetWidgetFromName(TEXT("GardenToggleUI"))) || IsOverVisible(CloseButton);
}

void UICPlayerHouseWidget::ToggleGardenUI()
{
    auto* ToggleLabel = Cast<UTextBlock>(GetWidgetFromName(TEXT("GardenToggleUILabel")));
    if (!ToggleLabel) return;
    bGardenUIHidden = !bGardenUIHidden;
    for (const auto* Name : {TEXT("HousePanel"), TEXT("HouseCatalog"), TEXT("GardenToolRow"), TEXT("HousePlacementFeedback")})
        if (auto* Widget = GetWidgetFromName(Name))
            Widget->SetVisibility(bGardenUIHidden ? ESlateVisibility::Collapsed :
                FCString::Strcmp(Name, TEXT("HousePanel")) == 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Visible);
    ToggleLabel->SetText(BuildHint(bGardenUIHidden ? TEXT("GardenShowUI") : TEXT("GardenHideUI")));
    SetKeyboardFocus();
}

bool UICPlayerHouseWidget::HandleBuildKey(const FKey& Key)
{
    if (Key == EKeys::Escape || UICGameUserSettings::IsGamepadBackKey(Key)) GoBack();
    else if (Key == EKeys::R) Rotate();
    else if (Key == EKeys::X)
        ToolPicker->SetSelectedIndex(Tool == ETool::Remove ? 0 : 1);
    else if (UICGameUserSettings::IsGamepadAcceptKey(Key))
    {
        if (!bDraggingCamera) ApplyAtAim(FSlateApplication::Get().GetCursorPos());
    }
    else if (Key == EKeys::One || Key == EKeys::Two || Key == EKeys::Three || Key == EKeys::Four)
        SelectCategory(Key == EKeys::One ? 0 : Key == EKeys::Two ? 1 : Key == EKeys::Three ? 2 : 3);
    else return false;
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
