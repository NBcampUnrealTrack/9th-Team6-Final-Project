#include "UI/Gameplay/ICGameplayLayout.h"
#include "UI/Gameplay/ICFirefightHUDLayout.h"
#include "UI/Gameplay/ICMonsterHUDLayout.h"
#include "UI/Gameplay/ICInteractionPromptHUD.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "UI/Gameplay/ICMovementCooldownWidget.h"
#include "UI/Gameplay/ICPartyMenuWidget.h"
#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Dialogue/ICNPCGiftWidget.h"
#include "UI/Quest/ICQuestMenuWidget.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "UI/Codex/ICNPCDirectoryWidget.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICUITheme.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/WidgetSwitcherSlot.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateNoResource.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"

namespace ICGameplayLayout
{
namespace
{
const FLinearColor Ink(.018f, .027f, .044f, .96f);
const FLinearColor Paper(.9f, .92f, .95f);
constexpr float QuestTitleHeight = 132.f;
constexpr float QuestTrackerHeight = 204.f;
constexpr float QuickSlotsWidth = 90.f;
constexpr float QuestTrackerTop = 110.f;
constexpr float QuickSlotsTop = QuestTrackerTop + QuestTrackerHeight + 12.f;

UTextBlock* Label(UWidgetTree* Tree, FName Name, const FText& Text, int32 FontSize = 18)
{
    auto* Result = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Result->SetText(Text);
    Result->SetFont(ICFrontendLayout::Font(FontSize, FontSize >= 24));
    Result->SetColorAndOpacity(Paper);
    Result->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Result;
}

UBorder* Frame(UWidgetTree* Tree, FName Name, FMargin Padding = FMargin(16))
{
    auto* Result = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
    Result->SetBrushColor(Ink);
    Result->SetPadding(Padding);
    return Result;
}

USizeBox* Size(UWidgetTree* Tree, UWidget* Child, float Width, float Height)
{
    auto* Result = Tree->ConstructWidget<USizeBox>();
    Result->SetWidthOverride(Width);
    Result->SetHeightOverride(Height);
    Result->SetContent(Child);
    return Result;
}

void Row(UVerticalBox* Parent, UWidget* Child, float Bottom = 8)
{
    auto* Slot = Parent->AddChildToVerticalBox(Child);
    Slot->SetPadding(FMargin(0, 0, 0, Bottom));
    Slot->SetHorizontalAlignment(HAlign_Fill);
}

void StyleSettingsAction(UButton& Button)
{
    ICUITheme::PaintWatercolorButton(Button, false);
    if (auto* Caption = Cast<UTextBlock>(Button.GetContent()))
    {
        Caption->SetFont(ICFrontendLayout::StoryFont(24, true));
        Caption->SetColorAndOpacity(FLinearColor(.045f, .032f, .10f));
        Caption->SetJustification(ETextJustify::Center);
    }
}

UUniformGridPanel* AddSettingsActionGrid(UWidgetTree& Tree, UVerticalBox& Content)
{
    if (auto* Width = Cast<USizeBox>(Content.GetParent())) Width->SetWidthOverride(760.f);
    auto* Grid = Tree.ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("SettingsActionGrid"));
    Grid->SetSlotPadding(FMargin(18, 10));
    Grid->SetMinDesiredSlotHeight(80.f);
    Row(&Content, Grid, 0);
    return Grid;
}

void PlaceSettingsAction(UUniformGridPanel& Grid, UButton& Button, int32 Index)
{
    StyleSettingsAction(Button);
    auto* Slot = Grid.AddChildToUniformGrid(&Button, Index % UICGameMenuWidget::SettingsRows, Index / UICGameMenuWidget::SettingsRows);
    Slot->SetHorizontalAlignment(HAlign_Fill);
    Slot->SetVerticalAlignment(VAlign_Fill);
}

UCanvasPanelSlot* Place(UCanvasPanel* Canvas, UWidget* Widget, FVector2D Anchor, FVector2D Alignment,
    FVector2D Position, FVector2D Extent)
{
    auto* Slot = Canvas->AddChildToCanvas(Widget);
    Slot->SetAnchors(FAnchors(Anchor.X, Anchor.Y));
    Slot->SetAlignment(Alignment);
    Slot->SetPosition(Position);
    Slot->SetSize(Extent);
    return Slot;
}

UUserWidget* Child(UWidgetTree* Tree, const TCHAR* Asset, FName Name)
{
    const FString Path = FString::Printf(TEXT("/Game/IsekaiClass/UI/Widget/%s.%s_C"), Asset, Asset);
    UClass* Class = LoadClass<UUserWidget>(nullptr, *Path);
    return Class ? Tree->ConstructWidget<UUserWidget>(Class, Name) : nullptr;
}

UButton* Button(UWidgetTree* Tree, FName Name, const FText& Caption, int32 FontSize = 18)
{
    auto* Result = Tree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
    FButtonStyle Style = Result->GetStyle();
    auto Brush = [](FLinearColor Color)
    {
        FSlateBrush Value;
        Value.DrawAs = ESlateBrushDrawType::RoundedBox;
        Value.TintColor = Color;
        Value.OutlineSettings.CornerRadii = FVector4(5, 5, 5, 5);
        Value.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
        return Value;
    };
    Style.Normal = Brush(FLinearColor(.28f, .34f, .44f));
    Style.Hovered = Brush(FLinearColor(.5f, .58f, .7f));
    Style.Pressed = Brush(FLinearColor(.65f, .51f, .28f));
    Result->SetStyle(Style);
    auto* CaptionWidget = Label(Tree, FName(*(Name.ToString() + TEXT("_Text"))), Caption, FontSize);
    CaptionWidget->SetJustification(ETextJustify::Center);
    auto* Slot = Cast<UButtonSlot>(Result->SetContent(CaptionWidget));
    Slot->SetPadding(FMargin(10, 12));
    Slot->SetHorizontalAlignment(HAlign_Center);
    Slot->SetVerticalAlignment(VAlign_Center);
    return Result;
}

void Resource(UWidgetTree* Tree, UVerticalBox* Parent, const TCHAR* Key, FLinearColor Color)
{
    auto* Bar = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), FName(*FString::Printf(TEXT("BAR_%s"), Key)));
    Bar->SetPercent(0.f);
    Bar->SetFillColorAndOpacity(Color);
    FProgressBarStyle Style = Bar->GetWidgetStyle();
    Style.BackgroundImage.TintColor = FLinearColor(.055f, .07f, .1f);
    Bar->SetWidgetStyle(Style);
    auto* Height = Tree->ConstructWidget<USizeBox>();
    Height->SetHeightOverride(12);
    Height->SetContent(Bar);
    Row(Parent, Height, 8);
}

void Status(UWidgetTree* Tree, bool Player)
{
    if (ICFirefightHUDLayout::Status(Tree, Player)) return;
    auto* Card = Frame(Tree, TEXT("StatusCard"), FMargin(Player ? 16 : 12));
    Tree->RootWidget = Card;
    auto* Content = Tree->ConstructWidget<UVerticalBox>();
    Card->SetContent(Content);
    auto* Header = Tree->ConstructWidget<UHorizontalBox>();
    auto* Image = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_Portrait"));
    Image->SetVisibility(ESlateVisibility::Hidden);
    Header->AddChildToHorizontalBox(Size(Tree, Image, Player ? 72 : 64, Player ? 72 : 64))->SetPadding(FMargin(0, 0, 14, 0));
    auto* Details = Tree->ConstructWidget<UVerticalBox>();
    auto* DetailSlot = Header->AddChildToHorizontalBox(Details);
    DetailSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    DetailSlot->SetVerticalAlignment(VAlign_Center);
    auto* Name = Label(Tree, TEXT("TXT_Name"), FText::GetEmpty(), Player ? 24 : 18);
    Name->SetAutoWrapText(Player);
    Row(Details, Name, Player ? 0 : 4);
    Row(Content, Header, Player ? 10 : 0);
    UVerticalBox* Bars = Player ? Content : Details;
    Resource(Tree, Bars, TEXT("HP"), FLinearColor(.76f, .17f, .18f));
    Resource(Tree, Bars, TEXT("MP"), FLinearColor(.15f, .42f, .83f));
    if (Player) Resource(Tree, Bars, TEXT("SP"), FLinearColor(.76f, .63f, .18f));
}

void CompanionGroup(UWidgetTree* Tree)
{
    auto* Stack = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CompanionStack"));
    Tree->RootWidget = Stack;
    // The stack is bottom-aligned, so slot 1 stays closest to the player.
    for (int32 Slot = 3; Slot >= 1; --Slot)
        if (auto* Widget = Cast<UICCharacterStatusWidget>(Child(Tree, TEXT("WBP_IC_CompanionStatus"),
            FName(*FString::Printf(TEXT("Companion%d"), Slot)))))
        {
            Widget->DisplayName = FText::GetEmpty();
            Widget->Portrait = nullptr;
            Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
            auto* Wrapper = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),
                FName(*FString::Printf(TEXT("CompanionSlot%d"), Slot)));
            Wrapper->SetContent(Widget);
            Row(Stack, Wrapper, Slot > 1 ? -19.f : 6.f);
        }
}

void QuickSlot(UWidgetTree* Tree)
{
    if (ICFirefightHUDLayout::QuickSlot(Tree)) return;
    auto* Square = Frame(Tree, TEXT("QuickSlotFrame"), FMargin(3));
    Tree->RootWidget = Size(Tree, Square, 64, 64);
    auto* Content = Tree->ConstructWidget<UOverlay>();
    Square->SetContent(Content);
    auto* Image = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_ItemIcon"));
    auto* ImageSlot = Content->AddChildToOverlay(Image);
    ImageSlot->SetHorizontalAlignment(HAlign_Fill);
    ImageSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Count = Label(Tree, TEXT("TXT_Count"), FText::GetEmpty(), 18);
    Count->SetShadowColorAndOpacity(FLinearColor::Black);
    Count->SetShadowOffset(FVector2D(1, 1));
    auto* CountSlot = Content->AddChildToOverlay(Count);
    CountSlot->SetHorizontalAlignment(HAlign_Right);
    CountSlot->SetVerticalAlignment(VAlign_Bottom);
    auto* Key=Label(Tree,TEXT("TXT_SlotKey"),FText::FromString(TEXT("1")),14);
    Key->SetShadowColorAndOpacity(FLinearColor::Black);Key->SetShadowOffset(FVector2D(1,1));
    auto* KeySlot=Content->AddChildToOverlay(Key);KeySlot->SetHorizontalAlignment(HAlign_Left);KeySlot->SetVerticalAlignment(VAlign_Top);
}

void QuickSlots(UWidgetTree* Tree)
{
    if (ICFirefightHUDLayout::QuickSlots(Tree)) return;
    auto* Bar = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("QuickSlotBar"));
    Tree->RootWidget = Bar;
    for (int32 Index = 0; Index < 4; ++Index)
        if (auto* Widget = Child(Tree, TEXT("WBP_IC_QuickSlot"), FName(*FString::Printf(TEXT("QuickSlot%d"), Index + 1))))
        {
            Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
            // Transparent cells preserve each registered slot's position when another slot is empty.
            Bar->AddChildToVerticalBox(Size(Tree, Widget, 64, 64))->SetPadding(FMargin(0, Index > 0 ? 10 : 0, 0, 0));
        }
}

void MovementCooldown(UWidgetTree* Tree)
{
    auto* Ring=Tree->ConstructWidget<UICRadialCooldownBar>(UICRadialCooldownBar::StaticClass(),TEXT("RING_Cooldown"));
    Ring->SetVisibility(ESlateVisibility::Hidden);
    Tree->RootWidget=Size(Tree,Ring,UICRadialCooldownBar::Diameter,UICRadialCooldownBar::Diameter);
    Tree->RootWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void AffinityHearts(UWidgetTree* Tree)
{
    auto* Bar = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("AffinityHeartRow"));
    Bar->SetVisibility(ESlateVisibility::HitTestInvisible);
    Tree->RootWidget = Bar;
    const TCHAR* Folder = TEXT("/Game/IsekaiClass/UI/SampleUI/MorpheusGUI/textures/Icons/512/");
    auto* Outline = LoadObject<UTexture2D>(nullptr, *(FString(Folder) + TEXT("t_HeartOutline_512.t_HeartOutline_512")));
    auto* Filled = LoadObject<UTexture2D>(nullptr, *(FString(Folder) + TEXT("t_Heart_512.t_Heart_512")));
    for (int32 Index = 0; Index < 5; ++Index)
    {
        auto* Heart = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), FName(*FString::Printf(TEXT("AffinityHeart%d"), Index + 1)));
        FProgressBarStyle Style;
        Style.BackgroundImage.SetResourceObject(Outline);
        Style.FillImage.SetResourceObject(Filled);
        for (auto* Brush : {&Style.BackgroundImage, &Style.FillImage})
        {
            Brush->DrawAs = ESlateBrushDrawType::Image;
            Brush->ImageSize = FVector2D(32, 32);
            Brush->TintColor = FLinearColor::White;
        }
        Style.EnableFillAnimation = false;
        Heart->SetWidgetStyle(Style);
        Heart->SetFillColorAndOpacity(FLinearColor::White);
        Heart->SetBorderPadding(FVector2D::ZeroVector);
        Heart->SetBarFillType(EProgressBarFillType::LeftToRight);
        Heart->SetBarFillStyle(EProgressBarFillStyle::Mask);
        Heart->SetPercent(0.f);
        Bar->AddChildToHorizontalBox(Size(Tree, Heart, 32, 32))->SetPadding(FMargin(Index ? 4 : 0, 0, 0, 0));
    }
}

UTexture2D* MenuArt(const TCHAR* Name)
{
    return LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Party/%s.%s"), Name, Name));
}

void GameMenu(UWidgetTree* Tree)
{
    auto* Root = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MenuCanvas"));
    Tree->RootWidget = Root;
    Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Blur = Tree->ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass(), TEXT("PartyMenuBlur"));
    Blur->SetBlurStrength(5.f);
    Blur->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* BlurSlot = Root->AddChildToCanvas(Blur);
    BlurSlot->SetAnchors(FAnchors(0, 0, 1, 1));
    BlurSlot->SetOffsets(FMargin(0));
    BlurSlot->SetZOrder(-1);

    auto* Dim = Frame(Tree, TEXT("MenuDim"), FMargin(0));
    Dim->SetBrushColor(FLinearColor(.034f, .042f, .094f, .74f));
    auto* DimSlot = Root->AddChildToCanvas(Dim);
    DimSlot->SetAnchors(FAnchors(0, 0, 1, 1));
    DimSlot->SetOffsets(FMargin(0));

    auto* Card = Frame(Tree, TEXT("MenuCard"), FMargin(83, 85, 83, 52));
    auto* CardSlot = Root->AddChildToCanvas(Card);
    CardSlot->SetAnchors(FAnchors(.065f, .075f, .935f, .925f));
    CardSlot->SetOffsets(FMargin(0));
    CardSlot->SetZOrder(1);
    Card->SetBrush(ICUITheme::MenuPaperBrush());
    Card->SetBrushColor(FLinearColor::White);

    AddMenuClose(*Tree, *Root, TEXT("PartyMenuClose"));

    auto* Column = Tree->ConstructWidget<UVerticalBox>();
    Card->SetContent(Column);
    auto* Title = Label(Tree, TEXT("TXT_MenuTitle"), ICFrontendLayout::Text(TEXT("Menu")), 32);
    Title->SetVisibility(ESlateVisibility::Collapsed);
    Row(Column, Title, 18);
    auto* Rule = Frame(Tree, NAME_None, FMargin(0));
    Rule->SetBrushColor(FLinearColor(.15f, .5f, .6f, .4f));
    auto* HeaderRule = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("MenuHeaderRule"));
    HeaderRule->SetHeightOverride(1);
    HeaderRule->SetContent(Rule);
    HeaderRule->SetVisibility(ESlateVisibility::Collapsed);
    Row(Column, HeaderRule, 22);
    auto* Tabs = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("MenuTabs"));
    const FText Captions[] = {ICFrontendLayout::Text(TEXT("Party")), ICFrontendLayout::Text(TEXT("Inventory")),
        ICFrontendLayout::Text(TEXT("Quest")), ICFrontendLayout::Text(TEXT("Codex")), FText::AsCultureInvariant(TEXT("NPC")), ICFrontendLayout::Text(TEXT("Mastery")), ICFrontendLayout::Text(TEXT("Settings"))};
    for (int32 Index = 0; Index < UICGameMenuWidget::Tabs().Num(); ++Index)
    {
        const FName Name(*(TEXT("TAB_") + UICGameMenuWidget::Tabs()[Index].ToString()));
        auto* Tab = Button(Tree, Name, Captions[Index], 16);
        const TCHAR* Icons[]={TEXT("t_User_512"),TEXT("t_Backpack_512"),TEXT("t_Scroll_512"),TEXT("t_Compass_512"),TEXT("t_User_512"),TEXT("t_Scroll_512"),TEXT("t_Settings_512")};
        auto* Caption=Tab->GetContent();Tab->RemoveChild(Caption);
        auto* Content=Tree->ConstructWidget<UHorizontalBox>();Tab->SetContent(Content);
        auto* Icon=Tree->ConstructWidget<UImage>();const FString Asset=FString::Printf(TEXT("/Game/IsekaiClass/UI/SampleUI/MorpheusGUI/textures/Icons/512/%s.%s"),Icons[Index],Icons[Index]);
        Icon->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,*Asset));Icon->SetColorAndOpacity(FLinearColor(.44f,.85f,.95f));
        Content->AddChildToHorizontalBox(Size(Tree,Icon,32,32))->SetPadding(FMargin(12,10,14,10));
        Content->AddChildToHorizontalBox(Caption)->SetVerticalAlignment(VAlign_Center);
        auto* Slot = Tabs->AddChildToHorizontalBox(Tab);
        Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Slot->SetPadding(FMargin(Index > 0 ? 4 : 0, 0, 0, 0));
    }
    auto* TabStrip = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("MenuTabStrip"));
    TabStrip->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.52f, .43f, .67f, .29f)));
    TabStrip->SetPadding(FMargin(4, 3));
    TabStrip->SetContent(Tabs);
    Column->AddChildToVerticalBox(TabStrip)->SetPadding(FMargin(10, 0, 10, 16));
    auto* Body = Frame(Tree, TEXT("MenuContent"), FMargin(20));
    Body->SetBrushColor(FLinearColor::Transparent);
    auto* BodySlot = Column->AddChildToVerticalBox(Body);
    BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Pages = Tree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("MenuPages"));
    Body->SetContent(Pages);
    for (const FName Tab : UICGameMenuWidget::Tabs())
    {
        auto* Page = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName(*(TEXT("Page_") + Tab.ToString())));
        auto* Slot = Cast<UWidgetSwitcherSlot>(Pages->AddChild(Page));
        Slot->SetHorizontalAlignment(HAlign_Fill);
        Slot->SetVerticalAlignment(VAlign_Fill);
        if(Tab==TEXT("Party"))if(auto* Party=Child(Tree,TEXT("WBP_IC_PartyMenu"),TEXT("PartyContent")))
        {
            auto* Placement=Page->AddChildToCanvas(Party);Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(0));
        }
        if(Tab==TEXT("Inventory"))if(auto* Inventory=Child(Tree,TEXT("WBP_IC_InventoryMenu"),TEXT("InventoryContent")))
        {
            auto* Placement=Page->AddChildToCanvas(Inventory);Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(0));
        }
        if(Tab==TEXT("Quest"))if(auto* Quests=Child(Tree,TEXT("WBP_IC_QuestMenu"),TEXT("QuestContent")))
        {
            auto* Placement=Page->AddChildToCanvas(Quests);Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(0));
        }
        if(Tab==TEXT("Codex"))if(auto* CodexContent=Child(Tree,TEXT("WBP_IC_CodexMenu"),TEXT("CodexContent")))
        {
            auto* Placement=Page->AddChildToCanvas(CodexContent);Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(0));
        }
        if(Tab==TEXT("NPC"))if(auto* NPCContent=Child(Tree,TEXT("WBP_IC_NPCDirectory"),TEXT("NPCContent")))
        {
            auto* Placement=Page->AddChildToCanvas(NPCContent);Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(0));
        }
        if (Tab == TEXT("Mastery"))
        {
            auto* Scroll=Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("MasteryScroll"));
            auto* List=Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("MasteryList"));
            Scroll->AddChild(List);auto* Placement=Page->AddChildToCanvas(Scroll);
            Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(12));
        }
        if (Tab == TEXT("Settings"))
        {
            auto* Content = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SettingsContent"));
            auto* Width = Tree->ConstructWidget<USizeBox>();
            Width->SetContent(Content);
            Place(Page, Width, {.5f, .5f}, {.5f, .5f}, {0, 0}, {620, 400})->SetAutoSize(true);
            auto* Message = Label(Tree, TEXT("TXT_SessionMessage"), FText::GetEmpty(), 22);
            Message->SetAutoWrapText(true);
            Message->SetColorAndOpacity(Ink);
            Message->SetJustification(ETextJustify::Center);
            Message->SetVisibility(ESlateVisibility::Collapsed);
            Row(Content, Message, 16);
            auto* Grid = AddSettingsActionGrid(*Tree, *Content);
            const auto& Actions = UICGameMenuWidget::SettingsActions();
            for (int32 Index = 0; Index < Actions.Num(); ++Index)
            {
                const FString LabelKey = Actions[Index].ToString().RightChop(4);
                auto* Action = Button(Tree, Actions[Index], ICFrontendLayout::Text(*LabelKey));
                PlaceSettingsAction(*Grid, *Action, Index);
            }
        }
    }
}

void HUD(UWidgetTree* Tree)
{
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDCanvas"));
    Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Tree->RootWidget = Canvas;
    const auto Add = [&](const TCHAR* Asset, FName Name, FVector2D Anchor, FVector2D Alignment, FVector2D Position, FVector2D Extent)
    {
        if (auto* Widget = Child(Tree, Asset, Name))
        {
            Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
            Place(Canvas, Widget, Anchor, Alignment, Position, Extent);
        }
    };
    // Keep the three navigation facts the player checks together in one
    // high-contrast block instead of scattering the clock above the minimap.
    auto* Navigation=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("HUDNavigationPanel"));
    Navigation->SetBrushColor(FLinearColor(.012f,.02f,.035f,.78f));Navigation->SetPadding(FMargin(8));
    auto* NavigationStack=Tree->ConstructWidget<UVerticalBox>();Navigation->SetContent(NavigationStack);
    auto* Clock=Label(Tree,TEXT("TXT_GameClock"),FText::GetEmpty(),22);Clock->SetJustification(ETextJustify::Center);Clock->SetVisibility(ESlateVisibility::HitTestInvisible);
    Row(NavigationStack,Size(Tree,Clock,276,32),6);
    if(auto* Minimap=Child(Tree,TEXT("WBP_IC_Minimap"),TEXT("HUD_Minimap")))
    {Minimap->SetVisibility(ESlateVisibility::HitTestInvisible);Row(NavigationStack,Size(Tree,Minimap,276,240),0);}
    Place(Canvas,Navigation,{0,0},{0,0},{24,24},{292,294});

    Add(TEXT("WBP_IC_PlayerStatus"), TEXT("HUD_PlayerStatus"), {0, 1}, {0, 1}, {32, -24}, {445, 194});
    Add(TEXT("WBP_IC_CompanionGroup"), TEXT("HUD_Companions"), {0, 1}, {0, 1}, {32, -230}, {330, 300});
    if (auto* Companions = Tree->FindWidget(TEXT("HUD_Companions")))
        if (auto* Slot = Cast<UCanvasPanelSlot>(Companions->Slot)) Slot->SetAutoSize(true);
    Add(TEXT("WBP_IC_QuestTracker"), TEXT("HUD_QuestTracker"), {1, 0}, {1, 0}, {-24, QuestTrackerTop}, {490, QuestTrackerHeight});
    Add(TEXT("WBP_IC_QuickSlots"), TEXT("HUD_QuickSlots"), {1, 0}, {1, 0}, {-24, QuickSlotsTop}, {QuickSlotsWidth, 260});
    ICFirefightHUDLayout::Target(Tree, Canvas);
    Add(TEXT("WBP_IC_MovementCooldown"), TEXT("HUD_MovementCooldown"), {0, 0}, {.5f, .5f}, {0, 0},
        FVector2D(UICRadialCooldownBar::Diameter));
    if(auto* Feedback=Child(Tree,TEXT("WBP_IC_CombatFeedback"),TEXT("HUD_CombatFeedback")))
    {
        Feedback->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* Placement=Canvas->AddChildToCanvas(Feedback);Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(0));Placement->SetZOrder(5);
    }
    Place(Canvas, Label(Tree, TEXT("TXT_Hint"), FText::GetEmpty(), 22), {.5f, .76f}, {.5f, .5f}, {0, 0}, {680, 50});
    ICInteractionPromptHUD::AddToHUD(*Tree);
    Place(Canvas, Label(Tree, TEXT("TXT_HouseBuildHint"), FText::GetEmpty(), 22), {.5f, .69f}, {.5f, .5f}, {0, 0}, {680, 50});
    EnsureGameplayNotice(Tree);
    if (auto* Menu = Child(Tree, TEXT("WBP_IC_GameMenu"), TEXT("GameMenu")))
    {
        auto* Slot = Canvas->AddChildToCanvas(Menu);
        Slot->SetAnchors(FAnchors(0, 0, 1, 1));
        Slot->SetOffsets(FMargin(0));
        Slot->SetZOrder(10);
        Menu->SetVisibility(ESlateVisibility::Collapsed);
    }
    EnsureAdventureHUD(Tree);
}

UTexture2D* GiftTexture(const TCHAR* Name)
{
    const FString Path = FString::Printf(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/GiftPicker/T_IC_Gift_%s.T_IC_Gift_%s"), Name, Name);
    return LoadObject<UTexture2D>(nullptr, *Path);
}

UImage* GiftImage(UWidgetTree* Tree, FName Name, const TCHAR* Art = nullptr)
{
    auto* Image = Tree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
    if (Art) Image->SetBrushFromTexture(GiftTexture(Art));
    Image->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Image;
}

UTextBlock* GiftLabel(UWidgetTree* Tree, FName Name, const FText& Text, int32 FontSize, FColor InkColor, bool Bold)
{
    auto* Result = Label(Tree, Name, Text, FontSize);
    Result->SetFont(ICFrontendLayout::StoryFont(FontSize, Bold));
    Result->SetColorAndOpacity(FLinearColor::FromSRGBColor(InkColor));
    return Result;
}

UButton* GiftControl(UWidgetTree* Tree, FName Name, FVector2D Extent, const TCHAR* Art = nullptr)
{
    auto* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
    auto Style = Button->GetStyle();
    Style.Normal = FSlateNoResource();
    if (Art)
    {
        Style.Normal.DrawAs = ESlateBrushDrawType::Image;
        Style.Normal.SetResourceObject(GiftTexture(Art));
        Style.Normal.SetImageSize(Extent);
    }
    Style.Hovered = Style.Pressed = Style.Disabled = Style.Normal;
    Style.Hovered.TintColor = FLinearColor(.84f, .80f, .91f);
    Style.Pressed.TintColor = FLinearColor(.73f, .68f, .83f);
    Style.Disabled.TintColor = FLinearColor(1, 1, 1, .62f);
    Style.NormalPadding = Style.PressedPadding = FMargin(0);
    Button->SetStyle(Style);
    return Button;
}

void FillGiftCanvas(UCanvasPanel* Canvas, UWidget* ChildWidget, int32 ZOrder = 0)
{
    auto* Slot = Canvas->AddChildToCanvas(ChildWidget);
    Slot->SetAnchors(FAnchors(0, 0, 1, 1));
    Slot->SetOffsets(FMargin(0));
    Slot->SetZOrder(ZOrder);
}

bool GiftSlot(UWidgetTree* Tree)
{
    constexpr float Width = 190.4f;
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>();
    Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Tree->RootWidget = Size(Tree, Canvas, Width, 116);

    Place(Canvas, GiftImage(Tree, TEXT("IMG_WhitePaint"), TEXT("CardWhite")), {0, 0}, {0, 0}, {0, 0}, {Width, 116});
    auto* Selected = GiftImage(Tree, TEXT("IMG_LilacPaint"), TEXT("CardSelected"));
    Selected->SetVisibility(ESlateVisibility::Hidden);
    Place(Canvas, Selected, {0, 0}, {0, 0}, {0, 0}, {Width, 116});
    FillGiftCanvas(Canvas, GiftControl(Tree, TEXT("BTN_Select"), {Width, 116}), 1);

    auto* Icon = GiftImage(Tree, TEXT("IMG_Icon"));
    Icon->SetVisibility(ESlateVisibility::Hidden);
    auto* IconScale = Tree->ConstructWidget<UScaleBox>();
    IconScale->SetStretch(EStretch::ScaleToFit);
    IconScale->SetVisibility(ESlateVisibility::HitTestInvisible);
    IconScale->SetContent(Icon);
    Place(Canvas, IconScale, {.5f, 0}, {.5f, 0}, {0, 10}, {71, 71})->SetZOrder(2);

    auto* Name = GiftLabel(Tree, TEXT("TXT_Name"), FText::GetEmpty(), 13, FColor(35, 45, 70), true);
    Name->SetJustification(ETextJustify::Center);
    Place(Canvas, Name, {0, 0}, {0, 0}, {6, 82}, {Width - 12, 25})->SetZOrder(2);

    auto* Badge = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("GiftCountBadge"));
    Badge->SetPadding(FMargin(5, 1));
    Badge->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, 10.f));
    Badge->SetVisibility(ESlateVisibility::HitTestInvisible);
    Badge->SetContent(GiftLabel(Tree, TEXT("TXT_Count"), FText::GetEmpty(), 12, FColor(65, 70, 105), true));
    auto* BadgeSlot = Place(Canvas, Badge, {1, 0}, {1, 0}, {-9, 8}, {0, 0});
    BadgeSlot->SetAutoSize(true);
    BadgeSlot->SetZOrder(2);
    return true;
}

UCanvasPanel* GiftModalPanel(UWidgetTree* Tree, FVector2D Dimensions)
{
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>();
    Tree->RootWidget = Canvas;
    auto* Dim = Frame(Tree, TEXT("GiftConfirmDim"), FMargin(0));
    Dim->SetBrushColor(FLinearColor::FromSRGBColor(FColor(37, 41, 70, 138)));
    FillGiftCanvas(Canvas, Dim);

    auto* Scale = Tree->ConstructWidget<UScaleBox>();
    Scale->SetStretch(EStretch::ScaleToFit);
    Scale->SetStretchDirection(EStretchDirection::DownOnly);
    FillGiftCanvas(Canvas, Scale, 1);
    auto* Panel = Tree->ConstructWidget<UCanvasPanel>();
    Panel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Scale->SetContent(Size(Tree, Panel, Dimensions.X, Dimensions.Y));
    FillGiftCanvas(Panel, GiftImage(Tree, TEXT("GiftConfirmPaint"), TEXT("Panel")));
    return Panel;
}

void PlaceGiftModal(UCanvasPanel* Panel, UWidget* Widget, FVector2D Position, FVector2D Extent)
{
    Place(Panel, Widget, {0, 0}, {0, 0}, Position, Extent);
}

UTextBlock* GiftModalText(UWidgetTree* Tree, UCanvasPanel* Panel, FName Name, const FText& Text,
    int32 Size, FVector2D Position, FVector2D Extent, bool bTitle = false)
{
    auto* Caption = GiftLabel(Tree, Name, Text, Size, FColor(62, 52, 89), Size >= 30);
    if (bTitle)
        if (auto* Typeface = LoadObject<UFont>(nullptr,
            TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_DialogueMyeongjo.FONT_IC_DialogueMyeongjo")))
            Caption->SetFont(FSlateFontInfo(Typeface, Size, TEXT("Bold")));
    Caption->SetAutoWrapText(false);
    Caption->SetWrapTextAt(0);
    Caption->SetJustification(ETextJustify::Center);
    PlaceGiftModal(Panel, Caption, Position, Extent);
    return Caption;
}

UButton* GiftModalAction(UWidgetTree* Tree, UCanvasPanel* Panel, FName Name, FName LabelName,
    const TCHAR* TextKey, FVector2D Position, bool bPrimary)
{
    const FVector2D Extent(206, 65);
    auto* Action = GiftControl(Tree, Name, Extent, TEXT("GiftPaint"));
    if (!bPrimary)
    {
        auto Style = Action->GetStyle();
        Style.Normal.TintColor = FLinearColor(.68f, .84f, 1.f, .78f);
        Style.Hovered.TintColor = FLinearColor(.62f, .74f, .98f);
        Style.Pressed.TintColor = FLinearColor(.50f, .66f, .88f);
        Action->SetStyle(Style);
    }
    auto* Caption = GiftLabel(Tree, LabelName, ICFrontendLayout::Text(TextKey), 20, FColor(67, 48, 78), true);
    Caption->SetAutoWrapText(false);
    Caption->SetWrapTextAt(0);
    Caption->SetJustification(ETextJustify::Center);
    auto* Content = CastChecked<UButtonSlot>(Action->SetContent(Caption));
    Content->SetHorizontalAlignment(HAlign_Fill);
    Content->SetVerticalAlignment(VAlign_Center);
    PlaceGiftModal(Panel, Action, Position, Extent);
    return Action;
}

bool GiftConfirm(UWidgetTree* Tree, bool bReceipt)
{
    auto* Panel = GiftModalPanel(Tree, {690, 372});
    GiftModalText(Tree, Panel, TEXT("GiftModalTitle"), ICFrontendLayout::Text(
        bReceipt ? TEXT("NPC_GiftReceiptTitle") : TEXT("NPC_GiftConfirmTitle")), 31, {55, 45}, {580, 43}, true);
    auto* Icon = GiftImage(Tree, TEXT("GiftModalItemIcon"));
    Icon->SetVisibility(ESlateVisibility::Collapsed);
    PlaceGiftModal(Panel, Icon, {311, 94}, {68, 68});
    auto* Message = GiftModalText(Tree, Panel, TEXT("TXT_Message"), FText::GetEmpty(), 22, {64, 171}, {562, 79});
    Message->SetAutoWrapText(true);
    Message->SetWrapTextAt(562);
    GiftModalAction(Tree, Panel, TEXT("BTN_Accept"), TEXT("GiftModalAcceptLabel"),
        bReceipt ? TEXT("NPC_GiftPickerAccept") : TEXT("NPC_Gift"), {bReceipt ? 242.f : 128.f, 261}, true);
    auto* Cancel = GiftModalAction(Tree, Panel, TEXT("BTN_Cancel"), TEXT("GiftModalCancelLabel"),
        TEXT("Save_Cancel"), {356, 261}, false);
    if (bReceipt) Cancel->SetVisibility(ESlateVisibility::Collapsed);
    return true;
}

bool VillagePayment(UWidgetTree* Tree)
{
    auto* Panel = GiftModalPanel(Tree, {700, 381});
    GiftModalText(Tree, Panel, TEXT("PaymentTitle"), FText::GetEmpty(), 31, {50, 45}, {600, 43}, true);
    GiftModalText(Tree, Panel, TEXT("PaymentBalance"), FText::GetEmpty(), 23, {60, 104}, {580, 38});
    GiftModalText(Tree, Panel, TEXT("PaymentAmount"), FText::GetEmpty(), 31, {207, 152}, {286, 58});
    GiftModalText(Tree, Panel, TEXT("PaymentNotice"), FText::GetEmpty(), 19, {62, 239}, {576, 34});

    const auto AddArrow = [&](FName Name, bool bNext, float X)
    {
        auto* Arrow = Tree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
        const auto Circle = [](FColor Color)
        {
            return FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(Color), 29.f,
                FLinearColor::FromSRGBColor(FColor(255, 238, 219)), 1.f);
        };
        FButtonStyle Style = Arrow->GetStyle();
        Style.SetNormal(Circle(FColor(220, 203, 238))).SetHovered(Circle(FColor(187, 160, 220)))
            .SetPressed(Circle(FColor(168, 139, 206))).SetDisabled(Circle(FColor(227, 218, 234, 157)));
        Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
        Arrow->SetStyle(Style);

        auto* Glyph = GiftImage(Tree, NAME_None, TEXT("Arrow"));
        if (bNext) Glyph->SetRenderScale({-1, 1});
        auto* Slot = CastChecked<UButtonSlot>(Arrow->SetContent(Size(Tree, Glyph, 27, 26)));
        Slot->SetHorizontalAlignment(HAlign_Center);
        Slot->SetVerticalAlignment(VAlign_Center);
        PlaceGiftModal(Panel, Arrow, {X, 151}, {58, 58});
    };
    AddArrow(TEXT("PaymentLess"), false, 145);
    AddArrow(TEXT("PaymentMore"), true, 497);
    GiftModalAction(Tree, Panel, TEXT("PaymentSubmit"), TEXT("PaymentSubmitLabel"),
        TEXT("VillagePaymentSubmit"), {133, 266}, true);
    GiftModalAction(Tree, Panel, TEXT("PaymentCancel"), TEXT("PaymentCancelLabel"),
        TEXT("Save_Cancel"), {361, 266}, false);
    return true;
}

bool GiftPicker(UWidgetTree* Tree)
{
    auto* Root = Tree->ConstructWidget<UCanvasPanel>();
    Tree->RootWidget = Root;
    auto* Dim = Frame(Tree, TEXT("GiftDim"), FMargin(0));
    Dim->SetBrushColor(FLinearColor::FromSRGBColor(FColor(37, 41, 70, 102)));
    FillGiftCanvas(Root, Dim);

    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("GiftDesignCanvas"));
    Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Scale = Tree->ConstructWidget<UScaleBox>();
    Scale->SetStretch(EStretch::ScaleToFit);
    Scale->SetContent(Size(Tree, Canvas, 1600, 900));
    FillGiftCanvas(Root, Scale, 1);

    auto* Body = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("GiftBody"));
    Body->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    FillGiftCanvas(Canvas, Body);
    Place(Body, GiftImage(Tree, TEXT("GiftPaper"), TEXT("Panel")), {0, 0}, {0, 0}, {198, 164}, {1204, 572});

    auto* Title = GiftLabel(Tree, TEXT("GiftTitle"), ICFrontendLayout::Text(TEXT("NPC_GiftPickerTitle")), 29, FColor(60, 66, 106), true);
    if (auto* Face = LoadObject<UFont>(nullptr, TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_DialogueMyeongjo.FONT_IC_DialogueMyeongjo")))
        Title->SetFont(FSlateFontInfo(Face, 29, TEXT("Bold")));
    Title->SetJustification(ETextJustify::Right);
    Place(Body, Title, {0, 0}, {0, 0}, {880, 244}, {372, 52});

    auto* Grid = Tree->ConstructWidget<UGridPanel>(UGridPanel::StaticClass(), TEXT("GiftGrid"));
    Place(Body, Grid, {0, 0}, {0, 0}, {304, 344}, {992, 242});
    for (int32 Index = 0; Index < UICNPCGiftWidget::SlotsPerPage; ++Index)
    {
        auto* Cell = Child(Tree, TEXT("WBP_IC_NPCGiftSlot"), FName(*FString::Printf(TEXT("GiftSlot%d"), Index)));
        if (!Cell) return false;
        const int32 Column = Index % UICNPCGiftWidget::GridColumns;
        const int32 Row = Index / UICNPCGiftWidget::GridColumns;
        Grid->AddChildToGrid(Cell, Row, Column)->SetPadding(FMargin(0, 0, Column < UICNPCGiftWidget::GridColumns - 1 ? 10 : 0, Row == 0 ? 10 : 0));
    }

    auto* Previous = CreateGiftPageArrow(Tree, TEXT("BTN_GiftPrev"), false);
    Previous->SetToolTipText(ICFrontendLayout::Text(TEXT("NPC_GiftPickerPrevious")));
    Place(Body, Previous, {0, 0}, {0, 0}, {248, 439}, {54, 52});
    auto* Next = CreateGiftPageArrow(Tree, TEXT("BTN_GiftNext"), true);
    Next->SetToolTipText(ICFrontendLayout::Text(TEXT("NPC_GiftPickerNext")));
    Place(Body, Next, {0, 0}, {0, 0}, {1298, 439}, {54, 52});

    auto* Close = GiftControl(Tree, TEXT("BTN_GiftBack"), {53, 53}, TEXT("ClosePaint"));
    Close->SetToolTipText(ICFrontendLayout::Text(TEXT("NPC_GiftPickerClose")));
    Close->SetContent(GiftImage(Tree, TEXT("IMG_CloseGlyph"), TEXT("CloseGlyph")));
    auto* CloseContent = CastChecked<UButtonSlot>(Close->GetContentSlot());
    CloseContent->SetPadding(FMargin(0));
    CloseContent->SetHorizontalAlignment(HAlign_Fill);
    CloseContent->SetVerticalAlignment(VAlign_Fill);
    Place(Body, Close, {0, 0}, {0, 0}, {1310, 197}, {53, 53});

    auto* Give = GiftControl(Tree, TEXT("BTN_Give"), {213, 76}, TEXT("GiftPaint"));
    auto* GiveContents = Tree->ConstructWidget<UCanvasPanel>();
    GiveContents->SetVisibility(ESlateVisibility::HitTestInvisible);
    Give->SetContent(GiveContents);
    auto* GiveContent = CastChecked<UButtonSlot>(Give->GetContentSlot());
    GiveContent->SetPadding(FMargin(0));
    GiveContent->SetHorizontalAlignment(HAlign_Fill);
    GiveContent->SetVerticalAlignment(VAlign_Fill);
    FillGiftCanvas(GiveContents, GiftImage(Tree, TEXT("IMG_GiftBox"), TEXT("GiftIcon")));
    auto* GiveLabel = GiftLabel(Tree, TEXT("GiftButtonLabel"), ICFrontendLayout::Text(TEXT("NPC_Gift")), 16, FColor(86, 59, 80), true);
    GiveLabel->SetJustification(ETextJustify::Center);
    Place(GiveContents, GiveLabel, {0, 0}, {0, 0}, {64, 24}, {124, 31});
    Place(Body, Give, {0, 0}, {0, 0}, {1124, 606}, {213, 76});

    auto* Status = GiftLabel(Tree, TEXT("GiftStatus"), FText::GetEmpty(), 14, FColor(67, 58, 91), false);
    Place(Body, Status, {0, 0}, {0, 0}, {307, 632}, {750, 42});
    auto* Confirm = Child(Tree, TEXT("WBP_IC_NPCGiftConfirm"), TEXT("GiftConfirm"));
    if (!Confirm) return false;
    FillGiftCanvas(Canvas, Confirm, 10);
    Confirm->SetVisibility(ESlateVisibility::Collapsed);
    return EnsureGiftReceipt(Tree);
}
}

bool EnsureGiftReceipt(UWidgetTree* Tree)
{
    if (Tree->FindWidget(TEXT("GiftReceipt"))) return true;
    auto* Canvas = Cast<UCanvasPanel>(Tree->FindWidget(TEXT("GiftDesignCanvas")));
    if (!Canvas) return false;
    auto* Receipt = Child(Tree, TEXT("WBP_IC_NPCGiftReceipt"), TEXT("GiftReceipt"));
    if (!Receipt) return false;
    FillGiftCanvas(Canvas, Receipt, 11);
    Receipt->SetVisibility(ESlateVisibility::Collapsed);
    return true;
}

UButton* CreateGiftPageArrow(UWidgetTree* Tree,FName Name,bool bNext)
{
    auto* Arrow=GiftControl(Tree,Name,{54,52},TEXT("Arrow"));
    if(bNext)Arrow->SetRenderScale({-1,1});
    return Arrow;
}

UButton* AddMenuClose(UWidgetTree& Tree, UCanvasPanel& Canvas, FName Name)
{
    auto* Close = Tree.ConstructWidget<UButton>(UButton::StaticClass(), Name);
    Close->SetToolTipText(ICText::Get(TEXT("PetRanchClose")));
    FButtonStyle Clear = Close->GetStyle();
    Clear.Normal = Clear.Hovered = Clear.Pressed = FSlateNoResource();
    Close->SetStyle(Clear);
    auto* Layers = Tree.ConstructWidget<UOverlay>();
    for (const auto* Art : {TEXT("T_IC_PartyMenuClosePaint"), TEXT("T_IC_PartyMenuCloseGlyph")})
    {
        auto* Image = Tree.ConstructWidget<UImage>();
        Image->SetBrushFromTexture(MenuArt(Art), true);
        Image->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* ImageSlot = Layers->AddChildToOverlay(Image);
        ImageSlot->SetHorizontalAlignment(HAlign_Fill);
        ImageSlot->SetVerticalAlignment(VAlign_Fill);
    }
    auto* CloseContent = CastChecked<UButtonSlot>(Close->SetContent(Layers));
    CloseContent->SetPadding(FMargin(0));
    CloseContent->SetHorizontalAlignment(HAlign_Fill);
    CloseContent->SetVerticalAlignment(VAlign_Fill);
    Place(&Canvas, Close, {.923f, .105f}, {.5f, .5f}, {0, 0}, {70, 70})->SetZOrder(2);
    return Close;
}

bool UpdateSharedMenuLayout(UWidgetTree& Tree)
{
    auto* Card = Cast<UBorder>(Tree.FindWidget(TEXT("MenuCard")));
    auto* Body = Cast<UBorder>(Tree.FindWidget(TEXT("MenuContent")));
    auto* Content = Cast<UVerticalBox>(Tree.FindWidget(TEXT("SettingsContent")));
    const auto PaperBrush = ICUITheme::MenuPaperBrush();
    if (!Card || !Body || !Content || !PaperBrush.GetResourceObject()) return false;

    auto* Grid = Cast<UUniformGridPanel>(Tree.FindWidget(TEXT("SettingsActionGrid")));
    auto* OldActions = FindObject<UWidget>(&Tree, TEXT("MenuActions"));
    if (!Grid)
    {
        if (!OldActions) return false;
        TArray<UButton*> Actions;
        for (const FName Name : UICGameMenuWidget::SettingsActions())
        {
            auto* Action = Cast<UButton>(Tree.FindWidget(Name));
            if (!Action) return false;
            Actions.Add(Action);
        }
        Grid = AddSettingsActionGrid(Tree, *Content);
        for (int32 Index = 0; Index < Actions.Num(); ++Index)
        {
            Actions[Index]->RemoveFromParent();
            PlaceSettingsAction(*Grid, *Actions[Index], Index);
        }
    }
    if (OldActions)
    {
        OldActions->RemoveFromParent();
        TArray<UWidget*> RetiredWidgets;
        UWidgetTree::GetChildWidgets(OldActions, RetiredWidgets);
        RetiredWidgets.Add(OldActions);
        for (auto* Widget : RetiredWidgets) Widget->Rename(nullptr, GetTransientPackage());
    }

    Card->SetBrush(PaperBrush);
    Card->SetBrushColor(FLinearColor::White);
    Body->SetBrushColor(FLinearColor::Transparent);
    if (auto* Message = Cast<UTextBlock>(Tree.FindWidget(TEXT("TXT_SessionMessage"))))
    {
        Message->SetColorAndOpacity(Ink);
        Message->SetJustification(ETextJustify::Center);
    }
    return true;
}

bool StyleSharedMenu(UWidgetTree& Tree)
{
    if (!Tree.FindWidget(TEXT("MenuCard")) || !Tree.FindWidget(TEXT("PartyMenuClose"))) return false;
    if (auto* Blur = Tree.FindWidget(TEXT("PartyMenuBlur"))) Blur->SetVisibility(ESlateVisibility::HitTestInvisible);
    if (auto* Close = Tree.FindWidget(TEXT("PartyMenuClose"))) Close->SetVisibility(ESlateVisibility::Visible);
    for (const auto* Name : {TEXT("TXT_MenuTitle"), TEXT("MenuHeaderRule")})
        if (auto* Widget = Tree.FindWidget(Name)) Widget->SetVisibility(ESlateVisibility::Collapsed);
    for (const FName Name : UICGameMenuWidget::Tabs())
        if (auto* Button = Cast<UButton>(Tree.FindWidget(FName(*(TEXT("TAB_") + Name.ToString())))))
        {
            ICUITheme::PaintWatercolorButton(*Button);
            if (auto* Contents = Cast<UHorizontalBox>(Button->GetContent()); Contents && Contents->GetChildrenCount() > 1)
            {
                Contents->GetChildAt(0)->SetVisibility(ESlateVisibility::Collapsed);
                if (auto* Text = Cast<UTextBlock>(Contents->GetChildAt(1)))
                {
                    Text->SetFont(ICFrontendLayout::StoryFont(19, true));
                    Text->SetColorAndOpacity(FLinearColor(.045f, .032f, .10f));
                }
                CastChecked<UButtonSlot>(Contents->Slot)->SetHorizontalAlignment(HAlign_Center);
            }
        }
    for (const FName Name : UICGameMenuWidget::SettingsActions())
        if (auto* Button = Cast<UButton>(Tree.FindWidget(Name)))
            StyleSettingsAction(*Button);
    return true;
}

bool Build(UWidgetTree* Tree, FName Kind)
{
    if (Kind == TEXT("PlayerStatus")) Status(Tree, true);
    else if (Kind == TEXT("CompanionStatus")) Status(Tree, false);
    else if (Kind == TEXT("CompanionStatusAlternate")) return ICFirefightHUDLayout::Status(Tree, false, true);
    else if (Kind == TEXT("CompanionGroup")) CompanionGroup(Tree);
    else if (Kind == TEXT("QuickSlot")) QuickSlot(Tree);
    else if (Kind == TEXT("QuickSlots")) QuickSlots(Tree);
    else if (Kind == TEXT("MovementCooldown")) MovementCooldown(Tree);
    else if (Kind == TEXT("PartyPortrait")) return UICPartyPortraitWidget::BuildLayout(Tree);
    else if (Kind == TEXT("PartyMenu")) return UICPartyMenuWidget::BuildLayout(Tree);
    else if (Kind == TEXT("InventorySlot")) return UICInventorySlotWidget::BuildLayout(Tree);
    else if (Kind == TEXT("ItemConfirm")) return UICItemConfirmWidget::BuildLayout(Tree);
    else if (Kind == TEXT("InventoryItemPopup")) return UICInventoryItemPopupWidget::BuildLayout(Tree);
    else if (Kind == TEXT("InventoryMenu")) return UICInventoryMenuWidget::BuildLayout(Tree);
    else if (Kind == TEXT("QuestMenuEntry")) return UICQuestMenuEntryWidget::BuildLayout(Tree);
    else if (Kind == TEXT("QuestDetail")) return UICQuestDetailWidget::BuildLayout(Tree);
    else if (Kind == TEXT("QuestMenu")) return UICQuestMenuWidget::BuildLayout(Tree);
    else if (Kind == TEXT("CodexCell")) return UICCodexCellWidget::BuildLayout(Tree);
    else if (Kind == TEXT("CodexPopup")) return UICCodexPopupWidget::BuildLayout(Tree);
    else if (Kind == TEXT("CodexTargets")) return UICCodexTargetsWidget::BuildLayout(Tree);
    else if (Kind == TEXT("CodexMenu")) return UICCodexMenuWidget::BuildLayout(Tree);
    else if (Kind == TEXT("AffinityHearts")) AffinityHearts(Tree);
    else if (Kind == TEXT("CombatFeedback"))
    {
        auto* Canvas=Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("FeedbackCanvas"));
        Canvas->SetVisibility(ESlateVisibility::HitTestInvisible);Tree->RootWidget=Canvas;
    }
    else if (Kind == TEXT("PlayerDamage") || Kind == TEXT("MonsterDamage"))
    {
        auto* Text=Label(Tree,TEXT("TXT_Damage"),FText::FromString(TEXT("0")),30);
        Text->SetJustification(ETextJustify::Center);
        auto Style=Text->GetFont();Style.OutlineSettings.OutlineSize=2;Style.OutlineSettings.OutlineColor=FLinearColor(.04f,.02f,.01f,1);Text->SetFont(Style);
        Text->SetColorAndOpacity(Kind==TEXT("PlayerDamage")?FLinearColor(1,.19f,.16f):FLinearColor(1,.88f,.46f));
        Tree->RootWidget=Size(Tree,Text,140,60);
    }
    else if (Kind == TEXT("NPCGiftSlot")) return GiftSlot(Tree);
    else if (Kind == TEXT("NPCGiftConfirm")) return GiftConfirm(Tree, false);
    else if (Kind == TEXT("NPCGiftReceipt")) return GiftConfirm(Tree, true);
    else if (Kind == TEXT("NPCVillagePayment")) return VillagePayment(Tree);
    else if (Kind == TEXT("NPCGiftPicker")) return GiftPicker(Tree);
    else if (Kind == TEXT("GatherProgress"))
    {
        auto* Canvas=Tree->ConstructWidget<UCanvasPanel>();Tree->RootWidget=Canvas;
        Canvas->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* Card=Frame(Tree,TEXT("GatherProgressCard"),FMargin(36,21,36,23));
        Card->SetBrushFromTexture(MenuArt(TEXT("T_IC_PartyMenuSheet")));
        Card->SetBrushColor(FLinearColor::White);
        auto* CardWidth=Tree->ConstructWidget<USizeBox>();CardWidth->SetWidthOverride(432.f);CardWidth->SetContent(Card);
        Place(Canvas,CardWidth,{.5f,.685f},{.5f,0.f},{0,0},{})->SetAutoSize(true);
        auto* Content=Tree->ConstructWidget<UVerticalBox>();Card->SetContent(Content);
        auto* Name=Label(Tree,TEXT("TXT_GatherName"),FText::GetEmpty(),21);
        Name->SetFont(ICFrontendLayout::StoryFont(21,true));
        Name->SetColorAndOpacity(FLinearColor(.060f,.044f,.122f));
        Name->SetJustification(ETextJustify::Center);Row(Content,Name,7);
        auto* Keys=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("FishingRhythmKeys"));
        auto* KeysSlot=Content->AddChildToVerticalBox(Keys);
        KeysSlot->SetHorizontalAlignment(HAlign_Center);KeysSlot->SetPadding(FMargin(0,0,0,8));
        Keys->SetVisibility(ESlateVisibility::Collapsed);
        for (const int32 Index : {0,3,2,1})
        {
            auto* Chip=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), FName(*FString::Printf(TEXT("FishingKey%d"),Index)));
            Chip->SetBrush(ICUITheme::WatercolorWash());
            Chip->SetHorizontalAlignment(HAlign_Center);Chip->SetVerticalAlignment(VAlign_Center);
            auto* Key=Label(Tree,NAME_None,FText::GetEmpty(),23);
            Key->SetColorAndOpacity(FLinearColor(.055f,.036f,.118f));
            Chip->SetContent(Key);
            Keys->AddChildToHorizontalBox(Size(Tree,Chip,63,37))->SetPadding(FMargin(3,0));
        }
        auto* Bar=Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),TEXT("BAR_GatherProgress"));
        auto Style=Bar->GetWidgetStyle();Style.BackgroundImage=ICUITheme::WatercolorWash();
        Style.BackgroundImage.TintColor=FLinearColor(.83f,.78f,.92f,.9f);
        Style.FillImage=ICUITheme::WatercolorWash(true);
        Bar->SetWidgetStyle(Style);Bar->SetFillColorAndOpacity(FLinearColor(.66f,.52f,.94f));
        Bar->SetBorderPadding(FVector2D::ZeroVector);Bar->SetBarFillType(EProgressBarFillType::LeftToRight);
        Bar->SetPercent(0);Row(Content,Size(Tree,Bar,360,18),7);
        auto* Hint=Label(Tree,TEXT("TXT_GatherCancel"),ICText::Get(TEXT("GatherCancelHint")),14);
        Hint->SetJustification(ETextJustify::Center);Hint->SetColorAndOpacity(FLinearColor(.25f,.17f,.37f));Row(Content,Hint,0);
    }
    else if (Kind == TEXT("LifeLabel"))
    {
        auto* Text=Label(Tree,TEXT("LifeLabelText"),FText::FromString(TEXT("물고기 랜덤")),24);
        Text->SetJustification(ETextJustify::Center);
        auto Font=Text->GetFont();Font.OutlineSettings.OutlineSize=2;
        Font.OutlineSettings.OutlineColor=FLinearColor::Black;Text->SetFont(Font);
        Tree->RootWidget=Size(Tree,Text,320,60);
    }
    else if (Kind == TEXT("NPCQuestMarker"))
    {
        auto* Text=Label(Tree,TEXT("QuestMarkerText"),FText::FromString(TEXT("!")),52);
        Text->SetJustification(ETextJustify::Center);
        Text->SetColorAndOpacity(FLinearColor(.08f,1,.22f));
        auto Font=Text->GetFont();Font.OutlineSettings.OutlineSize=3;
        Font.OutlineSettings.OutlineColor=FLinearColor(.01f,.02f,.01f,1);Text->SetFont(Font);
        Text->SetVisibility(ESlateVisibility::Hidden);

        auto* Icon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("QuestMarkerIcon"));
        auto Brush = ICFirefightHUDLayout::WatercolorBrush(TEXT("QuestQuestion"));
        Brush.SetImageSize(FVector2f(70.f,70.f));
        Icon->SetBrush(Brush);
        Icon->SetVisibility(ESlateVisibility::HitTestInvisible);

        auto* Layers = Tree->ConstructWidget<UOverlay>();
        Layers->AddChildToOverlay(Text);
        auto* IconSlot = Layers->AddChildToOverlay(Icon);
        IconSlot->SetHorizontalAlignment(HAlign_Center);
        IconSlot->SetVerticalAlignment(VAlign_Center);
        Tree->RootWidget=Size(Tree,Layers,70,80);
    }
    else if (Kind == TEXT("MonsterHealthBar"))
    {
        ICMonsterHUDLayout::BuildOverhead(*Tree);
    }
    else if (Kind == TEXT("MonsterStatusRow"))
    {
        ICMonsterHUDLayout::BuildStatusRow(*Tree);
    }
    else if (Kind == TEXT("RewardNotice"))
    {
        auto* Entries=Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("RewardRows"));
        Tree->RootWidget=Entries;Entries->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
    else if (Kind == TEXT("RewardEntry"))
    {
        auto* Entry=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("RewardEntryRow"));
        Tree->RootWidget=Entry;
        auto* Icon=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_RewardIcon"));
        Icon->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,
            TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Icons/T_IC_RewardGold.T_IC_RewardGold")));
        Entry->AddChildToHorizontalBox(Size(Tree,Icon,64,64))->SetPadding(FMargin(0,0,7,0));
        auto* Amount=Label(Tree,TEXT("TXT_RewardCount"),FText::GetEmpty(),28);
        auto Font=ICFrontendLayout::StoryFont(28,true);
        Font.OutlineSettings.OutlineSize=2;
        Font.OutlineSettings.OutlineColor=FLinearColor(.045f,.025f,.08f,.95f);
        Amount->SetFont(Font);
        Amount->SetColorAndOpacity(FLinearColor(1.f,.98f,.91f));
        Entry->AddChildToHorizontalBox(Amount)->SetVerticalAlignment(VAlign_Center);
    }
    else if (Kind == TEXT("GameplayNotice"))
    {
        auto* Wash=Frame(Tree,TEXT("GameplayNoticeWash"),FMargin(23,14,23,16));
        Wash->SetBrush(ICUITheme::WatercolorWash(true));
        Wash->SetBrushColor(FLinearColor(.55f,.38f,.83f,1.f));
        auto* Message=Label(Tree,TEXT("TXT_GameplayNotice"),FText::GetEmpty(),20);
        Message->SetFont(ICFrontendLayout::StoryFont(20,true));
        Message->SetColorAndOpacity(FLinearColor(1.f,.98f,.96f));
        Message->SetShadowColorAndOpacity(FLinearColor(.035f,.02f,.07f,.92f));
        Message->SetShadowOffset({1.,1.});
        Message->SetJustification(ETextJustify::Center);
        Message->SetWrapTextAt(310.f);
        Wash->SetContent(Message);
        Tree->RootWidget=Wash;
    }
    else if (Kind == TEXT("Minimap"))
    {
        auto* Black = Frame(Tree, TEXT("MinimapPlaceholder"), FMargin(0));
        Black->SetBrushColor(FLinearColor::Black);
        Tree->RootWidget = Size(Tree, Black, 240, 240);
    }
    else if (Kind == TEXT("QuestTracker"))
    {
        auto* Card = Frame(Tree, TEXT("QuestTrackerCard"), FMargin(0));
        Card->SetBrush(FSlateNoResource());
        Tree->RootWidget = Card;
        auto* Content = Tree->ConstructWidget<UVerticalBox>();
        Card->SetContent(Content);
        const auto* ObjectiveFont = LoadObject<UFont>(nullptr,
            TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_QuestObjectiveJua.FONT_IC_QuestObjectiveJua"));
        const auto TextLine = [&](FName Name, int32 FontSize, bool bTitle)
        {
            auto* Line = Tree->ConstructWidget<UHorizontalBox>();
            const int32 DiamondSize = bTitle ? FontSize : 19;
            auto* Diamond = Label(Tree, NAME_None, FText::AsCultureInvariant(TEXT("◇")), DiamondSize);
            Diamond->SetFont(ICFrontendLayout::StoryFont(DiamondSize, true));
            Diamond->SetColorAndOpacity(bTitle ? FLinearColor(.98f,.85f,.60f) : FLinearColor::Black);
            Line->AddChildToHorizontalBox(Diamond)->SetPadding(FMargin(0,0,11,0));
            auto* Text = Label(Tree, Name, FText::GetEmpty(), FontSize);
            auto Font = bTitle ? ICFrontendLayout::StoryFont(FontSize, true) : ICFrontendLayout::Font(FontSize, true);
            if (!bTitle && ObjectiveFont)
            {
                Font.FontObject = ObjectiveFont;
                Font.TypefaceFontName = TEXT("Regular");
            }
            Text->SetFont(Font);
            Text->SetColorAndOpacity(bTitle ? FLinearColor(1,.97f,.91f) : FLinearColor::Black);
            Text->SetShadowColorAndOpacity(bTitle ? FLinearColor(.02f,.03f,.11f,.86f) : FLinearColor::Transparent);
            Text->SetShadowOffset(bTitle ? FVector2D(1,1) : FVector2D::ZeroVector);
            Text->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
            auto* TextSlot = Line->AddChildToHorizontalBox(Text);
            TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
            return Line;
        };
        const FMargin TitlePadding(62,25,50,15);
        auto* Title = Frame(Tree, TEXT("QuestTitlePlate"), TitlePadding);
        Title->SetBrush(ICFirefightHUDLayout::WatercolorBrush(TEXT("QuestSwash"), FBox2D({.021f,.174f},{.979f,.835f})));
        Title->SetBrushColor(FLinearColor::White);
        auto* HeadingBox = Tree->ConstructWidget<USizeBox>();
        HeadingBox->SetHeightOverride(QuestTitleHeight - TitlePadding.Top - TitlePadding.Bottom);
        auto* HeadingSlot = CastChecked<USizeBoxSlot>(HeadingBox->SetContent(TextLine(TEXT("QuestHeading"), 22, true)));
        HeadingSlot->SetVerticalAlignment(VAlign_Top);
        Title->SetContent(HeadingBox);
        // Let the first objective sit over the feathered lower edge of the original title brush.
        Row(Content, Title, -24);

        const auto AddObjective = [&](FName RowName, FName LayersName, FName PaintName, FName TextName)
        {
            auto* Objective = Frame(Tree, RowName, FMargin(0));
            Objective->SetBrush(FSlateNoResource());
            auto* Layers = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), LayersName);
            Objective->SetContent(Layers);

            auto* Paint = Tree->ConstructWidget<UImage>(UImage::StaticClass(), PaintName);
            Paint->SetBrush(ICFirefightHUDLayout::WatercolorBrush(TEXT("QuestObjectiveWash"), FBox2D({0.f,.305f},{1.f,.695f})));
            Paint->SetVisibility(ESlateVisibility::HitTestInvisible);
            auto* PaintSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(*(PaintName.ToString() + TEXT("Size"))));
            PaintSize->SetWidthOverride(346.f);
            PaintSize->SetHeightOverride(29.f);
            PaintSize->SetContent(Paint);
            auto* PaintSlot = Layers->AddChildToOverlay(PaintSize);
            PaintSlot->SetPadding(FMargin(52,0,0,0));
            PaintSlot->SetHorizontalAlignment(HAlign_Left);
            PaintSlot->SetVerticalAlignment(VAlign_Center);

            auto* TextSlot = Layers->AddChildToOverlay(TextLine(TextName, 16, false));
            TextSlot->SetPadding(FMargin(8,3,6,3));
            TextSlot->SetHorizontalAlignment(HAlign_Fill);
            TextSlot->SetVerticalAlignment(VAlign_Center);
            auto* Slot = Content->AddChildToVerticalBox(Objective);
            Slot->SetPadding(FMargin(0,0,12,-4));
            Slot->SetHorizontalAlignment(HAlign_Fill);
        };
        AddObjective(TEXT("QuestObjectiveWash"), TEXT("QuestObjectiveLayers"), TEXT("QuestObjectivePaint"), TEXT("QuestText"));
        AddObjective(TEXT("QuestAdditionalWash"), TEXT("QuestAdditionalLayers"), TEXT("QuestAdditionalPaint"), TEXT("QuestAdditionalText"));
    }
    else if (Kind == TEXT("NPCDirectory")) return UICNPCDirectoryWidget::BuildLayout(Tree);
    else if (Kind == TEXT("GameMenu")) { GameMenu(Tree); return StyleSharedMenu(*Tree); }
    else if (Kind == TEXT("HUD")) {HUD(Tree);EnsureGameClock(Tree);}
    else return false;
    return true;
}
bool EnsureGameplayNotice(UWidgetTree* Tree)
{
    auto* Canvas=Tree?Cast<UCanvasPanel>(Tree->FindWidget(TEXT("HUDCanvas"))):nullptr;
    if (!Canvas) return false;
    if (auto* Legacy=Tree->FindWidget(TEXT("TXT_Notice"))) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    if (Tree->FindWidget(TEXT("HUD_GameplayNotice"))) return true;
    auto* Notice=Child(Tree,TEXT("WBP_IC_GameplayNotice"),TEXT("HUD_GameplayNotice"));
    if (!Notice) return false;
    Notice->SetVisibility(ESlateVisibility::Collapsed);
    auto* Slot=Place(Canvas,Notice,{1,1},{1,1},{-32,-30},FVector2D::ZeroVector);
    Slot->SetAutoSize(true);
    Slot->SetZOrder(16);
    return true;
}
bool EnsureAdventureHUD(UWidgetTree* Tree)
{
    auto* Canvas=Tree?Cast<UCanvasPanel>(Tree->FindWidget(TEXT("HUDCanvas"))):nullptr;if(!Canvas)return false;
    if (auto* Guide = Tree->FindWidget(TEXT("HUD_ControlGuide"))) Tree->RemoveWidget(Guide);
    if(!Tree->FindWidget(TEXT("HUD_WatercolorBorder")))
    {
        auto* Border=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("HUD_WatercolorBorder"));
        auto* BorderSlot=Canvas->AddChildToCanvas(Border);BorderSlot->SetAnchors(FAnchors(0,0,1,1));
        BorderSlot->SetOffsets(FMargin(0));BorderSlot->SetZOrder(-20);
    }
    if (auto* Border = Cast<UImage>(Tree->FindWidget(TEXT("HUD_WatercolorBorder"))))
    {
        Border->SetBrush(ICFirefightHUDLayout::WatercolorBrush(TEXT("PetalBorder")));
        Border->SetColorAndOpacity(FLinearColor(1,1,1,.90f));
        Border->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
    if (auto* Navigation = Cast<UBorder>(Tree->FindWidget(TEXT("HUDNavigationPanel"))))
    {
        Navigation->SetBrushColor(FLinearColor::Transparent);
        Navigation->SetPadding(FMargin(0));
        Navigation->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        if (auto* Slot = Cast<UCanvasPanelSlot>(Navigation->Slot))
        { Slot->SetPosition({18,11}); Slot->SetSize({550,490}); }
        if (!Tree->FindWidget(TEXT("HUDNavigationCanvas")))
        {
            auto* Map = Tree->FindWidget(TEXT("HUD_Minimap"));
            auto* Clock = Cast<UTextBlock>(Tree->FindWidget(TEXT("TXT_GameClock")));
            auto* Wash = Cast<UImage>(Tree->FindWidget(TEXT("HUD_MapWatercolorFrame")));
            if (Map) Map->RemoveFromParent();
            if (Clock) Clock->RemoveFromParent();
            if (Wash) Wash->RemoveFromParent();
            else Wash = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("HUD_MapWatercolorFrame"));

            auto* Layout = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDNavigationCanvas"));
            Layout->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            Navigation->SetContent(Layout);
            Wash->SetBrush(ICFirefightHUDLayout::WatercolorBrush(TEXT("MapWash")));
            Wash->SetVisibility(ESlateVisibility::HitTestInvisible);
            Wash->SetColorAndOpacity(FLinearColor(1,1,1,.94f));
            Place(Layout,Wash,{0,0},{0,0},{-13,-10},{542,490})->SetZOrder(1);
            if (Map) Place(Layout,Map,{0,0},{0,0},{47,51},{252,252});
            if (Clock)
            {
                Clock->SetFont(ICFrontendLayout::StoryFont(22,true));
                Clock->SetColorAndOpacity(FLinearColor(1,.96f,.87f));
                Place(Layout,Clock,{0,0},{0,0},{43,22},{260,35})->SetZOrder(2);
            }
            auto* Region = Frame(Tree,TEXT("HUD_RegionStrip"),FMargin(14,0));
            Region->SetVerticalAlignment(VAlign_Center);
            Region->SetBrush(ICFirefightHUDLayout::WatercolorBrush(TEXT("RegionStrip"), FBox2D({.004f,.377f},{.995f,.632f})));
            Region->SetBrushColor(FLinearColor::White);
            Region->SetVisibility(ESlateVisibility::Collapsed);
            auto* Caption = Label(Tree,TEXT("TXT_HUDRegion"),FText::GetEmpty(),17);
            Caption->SetFont(ICFrontendLayout::StoryFont(17,true));
            Caption->SetJustification(ETextJustify::Center);
            Caption->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
            Caption->SetColorAndOpacity(FLinearColor(.04f,.06f,.13f));
            Region->SetContent(Caption);
            Place(Layout,Region,{0,0},{0,0},{54,293},{238,33})->SetZOrder(2);
        }
    }
    // Also migrate already-authored HUD instances, without rebuilding their other widgets.
    const auto PositionRight = [Tree](const TCHAR* Name, FVector2D Position, FVector2D Size)
    {
        if (auto* Widget = Tree->FindWidget(Name))
            if (auto* Slot = Cast<UCanvasPanelSlot>(Widget->Slot))
            {
                Slot->SetAnchors(FAnchors(1, 0));
                Slot->SetAlignment(FVector2D(1, 0));
                Slot->SetPosition(Position);
                Slot->SetSize(Size);
                Slot->SetAutoSize(false);
            }
    };
    PositionRight(TEXT("HUD_QuestTracker"), {-24, QuestTrackerTop}, {490, QuestTrackerHeight});
    PositionRight(TEXT("HUD_QuickSlots"), {-24, QuickSlotsTop}, {QuickSlotsWidth, 260});
    ICFirefightHUDLayout::PlaceStatusCards(Tree);
    if (!Tree->FindWidget(TEXT("HUD_MenuHint")))
    {
        auto* MenuHint = Frame(Tree, TEXT("HUD_MenuHint"), FMargin(6));
        MenuHint->SetBrushColor(FLinearColor(.025f, .04f, .08f, .72f));
        MenuHint->SetVisibility(ESlateVisibility::HitTestInvisible);
        Place(Canvas, MenuHint, {1, 0}, {1, 0}, {-24, 35}, {190, 50});
    }
    if (!ICFirefightHUDLayout::ConfigureMenuHint(Tree))
    {
        PositionRight(TEXT("HUD_MenuHint"), {-24, 35}, {190, 50});
        if (auto* MenuHint = Cast<UBorder>(Tree->FindWidget(TEXT("HUD_MenuHint"))))
        {
            MenuHint->ClearChildren();
            MenuHint->SetBrush(ICFirefightHUDLayout::WatercolorBrush(TEXT("MenuGlyph"), FBox2D({0,.075f},{1,.927f})));
            MenuHint->SetBrushColor(FLinearColor::White);
            MenuHint->SetPadding(FMargin(0));
            MenuHint->SetVisibility(ESlateVisibility::HitTestInvisible);
        }
    }
    ICMonsterHUDLayout::BuildBoss(*Tree);
    if(!Tree->FindWidget(TEXT("TXT_HouseBuildHint")))
        Place(Canvas, Label(Tree, TEXT("TXT_HouseBuildHint"), FText::GetEmpty(), 22), {.5f, .69f}, {.5f, .5f}, {0, 0}, {680, 50});
    // Existing HUD instances are migrated in place; do not rebuild or remove
    // their runtime bindings when applying the selected legible typeface.
    for(const auto* Name:{TEXT("TXT_GameClock"),TEXT("TXT_Hint"),TEXT("TXT_HouseBuildHint"),TEXT("TextBlock_49")})
        if(auto* Text=Cast<UTextBlock>(Tree->FindWidget(Name)))
        {
            Text->SetFont(ICFrontendLayout::StoryFont(Text->GetFont().Size,true));
            Text->SetShadowColorAndOpacity(FLinearColor(.02f,.03f,.10f,.9f));Text->SetShadowOffset({1,1});
        }
    return true;
}

bool EnsureGameClock(UWidgetTree* Tree)
{
    auto* Canvas=Tree?Cast<UCanvasPanel>(Tree->FindWidget(TEXT("HUDCanvas"))):nullptr;if(!Canvas)return false;
    if(!Tree->FindWidget(TEXT("TXT_GameClock")))
    {
        auto* Clock=Label(Tree,TEXT("TXT_GameClock"),FText::GetEmpty(),18);
        Clock->SetJustification(ETextJustify::Center);Clock->SetVisibility(ESlateVisibility::HitTestInvisible);
        Place(Canvas,Clock,{0,0},{0,0},{32,20},{240,30});
    }
    // Legacy HUD assets still receive a readable fallback. Newly authored HUDs
    // keep the clock and minimap inside HUDNavigationPanel.
    if(!Tree->FindWidget(TEXT("HUDNavigationPanel")))
        if(auto* Map=Tree->FindWidget(TEXT("HUD_Minimap")))if(auto* Slot=Cast<UCanvasPanelSlot>(Map->Slot)){Slot->SetPosition(FVector2D(32,58));Slot->SetSize(FVector2D(276,240));}
    return true;
}
}
