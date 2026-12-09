#include "UI/Gameplay/ICGameplayLayout.h"
#include "UI/Gameplay/ICFirefightHUDLayout.h"
#include "UI/Gameplay/ICControlGuide.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "UI/Gameplay/ICMovementCooldownWidget.h"
#include "UI/Gameplay/ICPartyMenuWidget.h"
#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Quest/ICQuestMenuWidget.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "UI/Codex/ICNPCDirectoryWidget.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICUITheme.h"
#include "Blueprint/WidgetTree.h"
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
#include "Components/ScrollBox.h"
#include "Components/GridPanel.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/WidgetSwitcherSlot.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"

namespace ICGameplayLayout
{
namespace
{
const FLinearColor Ink(.018f, .027f, .044f, .96f);
const FLinearColor Paper(.9f, .92f, .95f);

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
    for (int32 Index = 0; Index < 3; ++Index)
        if (auto* Widget = Cast<UICCharacterStatusWidget>(Child(Tree, Index == 1 ? TEXT("WBP_IC_CompanionStatusAlternate") : TEXT("WBP_IC_CompanionStatus"), FName(*FString::Printf(TEXT("Companion%d"), Index + 1)))))
        {
            Widget->DisplayName = FText::GetEmpty();
            Widget->Portrait = nullptr;
            Widget->SetVisibility(ESlateVisibility::Collapsed);
            auto* Wrapper = Size(Tree, Widget, 330, 100);
            Wrapper->SetVisibility(ESlateVisibility::Collapsed);
            Row(Stack, Wrapper, 0);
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

void GameMenu(UWidgetTree* Tree)
{
    auto* Root = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MenuCanvas"));
    Tree->RootWidget = Root;
    Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Dim = Frame(Tree, TEXT("MenuDim"), FMargin(0));
    Dim->SetBrushColor(FLinearColor(0, 0, 0, .45f));
    auto* DimSlot = Root->AddChildToCanvas(Dim);
    DimSlot->SetAnchors(FAnchors(0, 0, 1, 1));
    DimSlot->SetOffsets(FMargin(0));
    auto* Card = Frame(Tree, TEXT("MenuCard"), FMargin(28));
    auto* CardSlot = Root->AddChildToCanvas(Card);
    CardSlot->SetAnchors(FAnchors(0, 0, 1, 1)); CardSlot->SetOffsets(FMargin(64,40,64,40));
    Card->SetBrushColor(FLinearColor(.018f, .027f, .044f, 1.f));
    auto* Column = Tree->ConstructWidget<UVerticalBox>();
    Card->SetContent(Column);
    Row(Column, Label(Tree, TEXT("TXT_MenuTitle"), ICFrontendLayout::Text(TEXT("Menu")), 32), 18);
    auto* HeaderRule=Frame(Tree,TEXT("MenuHeaderRule"),FMargin(0));HeaderRule->SetBrushColor(FLinearColor(.15f,.5f,.6f,.4f));Row(Column,Size(Tree,HeaderRule,0,1),22);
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
    Row(Column, Tabs, 16);
    auto* Body = Frame(Tree, TEXT("MenuContent"), FMargin(20));
    Body->SetBrushColor(FLinearColor(.025f, .038f, .06f));
    auto* BodySlot = Column->AddChildToVerticalBox(Body);
    BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* NavigationHint=Label(Tree,TEXT("TXT_Navigation"),FText::GetEmpty(),14);
    auto* NavigationSlot=Column->AddChildToVerticalBox(NavigationHint);NavigationSlot->SetPadding(FMargin(0,10,0,0));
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
            Width->SetWidthOverride(620);
            Width->SetContent(Content);
            Place(Page, Width, {.5f, .5f}, {.5f, .5f}, {0, 0}, {620, 400})->SetAutoSize(true);
            auto* Message = Label(Tree, TEXT("TXT_SessionMessage"), FText::GetEmpty(), 22);
            Message->SetAutoWrapText(true);
            Message->SetVisibility(ESlateVisibility::Collapsed);
            Row(Content, Message, 16);
            auto* Actions = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MenuActions"));
            for (const auto* Key : {TEXT("Resume"), TEXT("Save"), TEXT("Load"), TEXT("GameSettings"), TEXT("ReturnToTitle"), TEXT("Quit")})
                Row(Actions, Size(Tree,Button(Tree, FName(*FString::Printf(TEXT("BTN_%s"), Key)), ICFrontendLayout::Text(Key)),620,62), 14);
            Row(Content, Actions, 0);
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
    Add(TEXT("WBP_IC_QuestTracker"), TEXT("HUD_QuestTracker"), {1, 0}, {1, 0}, {-24, 110}, {490, 132});
    Add(TEXT("WBP_IC_QuickSlots"), TEXT("HUD_QuickSlots"), {1, 0}, {1, 0}, {-24, 246}, {90, 260});
    ICFirefightHUDLayout::Target(Tree, Canvas);
    Add(TEXT("WBP_IC_MovementCooldown"), TEXT("HUD_MovementCooldown"), {0, 0}, {.5f, .5f}, {0, 0},
        FVector2D(UICRadialCooldownBar::Diameter));
    if(auto* Feedback=Child(Tree,TEXT("WBP_IC_CombatFeedback"),TEXT("HUD_CombatFeedback")))
    {
        Feedback->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* Placement=Canvas->AddChildToCanvas(Feedback);Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(0));Placement->SetZOrder(5);
    }
    Place(Canvas, Label(Tree, TEXT("TXT_Hint"), FText::GetEmpty(), 22), {.5f, .76f}, {.5f, .5f}, {0, 0}, {680, 50});
    Place(Canvas, Label(Tree, TEXT("TXT_HouseBuildHint"), FText::GetEmpty(), 22), {.5f, .69f}, {.5f, .5f}, {0, 0}, {680, 50});
    Place(Canvas, Label(Tree, TEXT("TXT_Notice"), FText::GetEmpty(), 18), {.5f, .9f}, {.5f, .5f}, {0, 0}, {700, 50});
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
    else if (Kind == TEXT("NPCGiftPicker"))
    {
        auto* Canvas=Tree->ConstructWidget<UCanvasPanel>();Tree->RootWidget=Canvas;
        auto* Shade=Frame(Tree,TEXT("GiftDim"),FMargin(0));Shade->SetBrushColor(FLinearColor(0,0,0,.65f));
        auto* ShadeSlot=Canvas->AddChildToCanvas(Shade);ShadeSlot->SetAnchors(FAnchors(0,0,1,1));ShadeSlot->SetOffsets(FMargin(0));
        auto* Card=Frame(Tree,TEXT("GiftCard"),FMargin(24));Place(Canvas,Card,{.5f,.5f},{.5f,.5f},{0,0},{820,650});
        auto* Content=Tree->ConstructWidget<UVerticalBox>();Card->SetContent(Content);
        Row(Content,Label(Tree,TEXT("GiftTitle"),FText::FromString(TEXT("선물 인벤토리")),26),16);
        auto* Status=Label(Tree,TEXT("GiftStatus"),FText::FromString(TEXT("선물할 아이템을 선택하세요.")),18);
        Status->SetAutoWrapText(true);Row(Content,Status,14);
        auto* Body=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("GiftBody"));
        auto* BodySlot=Content->AddChildToVerticalBox(Body);BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));BodySlot->SetPadding(FMargin(0,0,0,14));
        auto* Scroll=Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("GiftScroll"));
        Scroll->AddChild(Tree->ConstructWidget<UGridPanel>(UGridPanel::StaticClass(),TEXT("GiftGrid")));
        Body->AddChildToHorizontalBox(Size(Tree,Scroll,420,420))->SetPadding(FMargin(0,0,18,0));
        auto* Detail=Tree->ConstructWidget<UVerticalBox>();auto* DetailSlot=Body->AddChildToHorizontalBox(Detail);DetailSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        auto* Image=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("GiftSelectedIcon"));Row(Detail,Size(Tree,Image,112,112),16);
        auto* Name=Label(Tree,TEXT("GiftSelectedName"),FText::GetEmpty(),22);Name->SetAutoWrapText(true);Row(Detail,Name,12);
        Row(Detail,Label(Tree,TEXT("GiftSelectedCount"),FText::GetEmpty(),18),16);
        auto* Description=Label(Tree,TEXT("GiftDescription"),FText::GetEmpty(),17);Description->SetAutoWrapText(true);
        auto* DescriptionScroll=Tree->ConstructWidget<UScrollBox>();DescriptionScroll->AddChild(Description);Row(Detail,Size(Tree,DescriptionScroll,290,180),0);
        Row(Content,Button(Tree,TEXT("BTN_GiftBack"),FText::FromString(TEXT("돌아가기"))),12);
        Row(Content,Label(Tree,TEXT("GiftHelp"),FText::FromString(TEXT("WASD  아이템 이동     G/F  선택     ESC  돌아가기")),16),0);
        if(auto* Confirm=Child(Tree,TEXT("WBP_IC_ItemConfirm"),TEXT("GiftConfirm")))
        {auto* Placement=Canvas->AddChildToCanvas(Confirm);Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(0));Placement->SetZOrder(10);Confirm->SetVisibility(ESlateVisibility::Collapsed);}
    }
    else if (Kind == TEXT("GatherProgress"))
    {
        auto* Canvas=Tree->ConstructWidget<UCanvasPanel>();Tree->RootWidget=Canvas;
        auto* Card=Frame(Tree,TEXT("GatherProgressCard"),FMargin(20,14));
        Place(Canvas,Card,{.5f,.68f},{.5f,.5f},{0,0},{380,114});
        auto* Content=Tree->ConstructWidget<UVerticalBox>();Card->SetContent(Content);
        auto* Name=Label(Tree,TEXT("TXT_GatherName"),FText::FromString(TEXT("채집 중")),20);
        Name->SetJustification(ETextJustify::Center);Row(Content,Name,10);
        auto* Bar=Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),TEXT("BAR_GatherProgress"));
        auto Style=Bar->GetWidgetStyle();Style.BackgroundImage.TintColor=FLinearColor(.035f,.055f,.07f,1);
        Bar->SetWidgetStyle(Style);Bar->SetFillColorAndOpacity(FLinearColor(.3f,.9f,.55f));
        Bar->SetBarFillType(EProgressBarFillType::LeftToRight);Bar->SetPercent(0);Row(Content,Size(Tree,Bar,340,20),8);
        auto* Hint=Label(Tree,TEXT("TXT_GatherCancel"),FText::FromString(TEXT("이동 / F / ESC  취소")),14);
        Hint->SetJustification(ETextJustify::Center);Hint->SetColorAndOpacity(FLinearColor(.55f,.63f,.7f));Row(Content,Hint,0);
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
        Tree->RootWidget=Size(Tree,Text,70,80);
    }
    else if (Kind == TEXT("MonsterHealthBar"))
    {
        auto* Bar=Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),TEXT("BAR_MonsterHP"));
        auto Style=Bar->GetWidgetStyle();Style.BackgroundImage.TintColor=FLinearColor(.015f,.015f,.025f,.9f);Bar->SetWidgetStyle(Style);
        Bar->SetFillColorAndOpacity(FLinearColor(.8f,.13f,.12f));Bar->SetPercent(1);
        Bar->SetBorderPadding({2,2});Tree->RootWidget=Size(Tree,Bar,180,14);
    }
    else if (Kind == TEXT("RewardNotice"))
    {
        auto* Stack=Tree->ConstructWidget<UVerticalBox>();Tree->RootWidget=Stack;
        auto* Gold=Label(Tree,TEXT("TXT_Gold"),FText::GetEmpty(),24);Gold->SetColorAndOpacity(FLinearColor(1,.8f,.2f));Row(Stack,Gold,4);
        auto* Items=Label(Tree,TEXT("TXT_Items"),FText::GetEmpty(),22);Items->SetAutoWrapText(true);Row(Stack,Items,0);
        auto* Essence=Label(Tree,TEXT("TXT_Essence"),FText::GetEmpty(),22);Essence->SetColorAndOpacity(FLinearColor(.55f,.85f,1));Row(Stack,Essence,0);
    }
    else if (Kind == TEXT("Minimap"))
    {
        auto* Black = Frame(Tree, TEXT("MinimapPlaceholder"), FMargin(0));
        Black->SetBrushColor(FLinearColor::Black);
        Tree->RootWidget = Size(Tree, Black, 240, 240);
    }
    else if (Kind == TEXT("QuestTracker"))
    {
        auto* Card = Frame(Tree, TEXT("QuestTrackerCard"), FMargin(62,25,50,15));
        Card->SetBrush(ICFirefightHUDLayout::WatercolorBrush(TEXT("QuestSwash"), FBox2D({.021f,.174f},{.979f,.835f})));
        Card->SetBrushColor(FLinearColor::White);
        Tree->RootWidget = Card;
        auto* Content = Tree->ConstructWidget<UVerticalBox>();
        Card->SetContent(Content);
        const auto TextLine = [&](FName Name, int32 FontSize, bool bTitle)
        {
            auto* Line = Tree->ConstructWidget<UHorizontalBox>();
            auto* Diamond = Label(Tree, NAME_None, FText::AsCultureInvariant(TEXT("◇")), FontSize);
            Diamond->SetFont(ICFrontendLayout::StoryFont(FontSize, true));
            Diamond->SetColorAndOpacity(FLinearColor(.98f,.85f,.60f));
            Line->AddChildToHorizontalBox(Diamond)->SetPadding(FMargin(bTitle?0.f:11.f,0,11,0));
            auto* Text = Label(Tree, Name, FText::GetEmpty(), FontSize);
            Text->SetFont(ICFrontendLayout::StoryFont(FontSize,bTitle));
            Text->SetColorAndOpacity(FLinearColor(1,.97f,.91f));
            Text->SetShadowColorAndOpacity(FLinearColor(.02f,.03f,.11f,.86f));
            Text->SetShadowOffset({1,1});
            Text->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
            Line->AddChildToHorizontalBox(Text)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
            Row(Content,Line,bTitle?5:0);
        };
        TextLine(TEXT("QuestHeading"), 22, true);
        auto* Rule = Frame(Tree, TEXT("QuestTrackerRule"), FMargin(0));
        Rule->SetBrushColor(FLinearColor(.88f,.77f,.57f,.50f));
        Row(Content, Size(Tree,Rule,1,1), 3);
        TextLine(TEXT("QuestText"), 18, false);
    }
    else if (Kind == TEXT("NPCDirectory")) return UICNPCDirectoryWidget::BuildLayout(Tree);
    else if (Kind == TEXT("GameMenu")) GameMenu(Tree);
    else if (Kind == TEXT("HUD")) {HUD(Tree);EnsureGameClock(Tree);}
    else return false;
    return true;
}
bool EnsureAdventureHUD(UWidgetTree* Tree)
{
    auto* Canvas=Tree?Cast<UCanvasPanel>(Tree->FindWidget(TEXT("HUDCanvas"))):nullptr;if(!Canvas)return false;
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
    PositionRight(TEXT("HUD_QuestTracker"), {-24, 110}, {490, 132});
    PositionRight(TEXT("HUD_QuickSlots"), {-24, 246}, {90, 260});
    if(auto* Player=Tree->FindWidget(TEXT("HUD_PlayerStatus")))
        if(auto* Slot=Cast<UCanvasPanelSlot>(Player->Slot))
        {Slot->SetAnchors(FAnchors(0,1));Slot->SetAlignment({0,1});Slot->SetPosition({32,-24});Slot->SetSize({445,194});Slot->SetAutoSize(false);}
    if(auto* Companions=Tree->FindWidget(TEXT("HUD_Companions")))
        if(auto* Slot=Cast<UCanvasPanelSlot>(Companions->Slot))
        {Slot->SetAnchors(FAnchors(0,1));Slot->SetAlignment({0,1});Slot->SetPosition({32,-230});Slot->SetSize({330,300});Slot->SetAutoSize(true);}
    if (!Tree->FindWidget(TEXT("HUD_MenuHint")))
    {
        auto* MenuHint = Frame(Tree, TEXT("HUD_MenuHint"), FMargin(6));
        MenuHint->SetBrushColor(FLinearColor(.025f, .04f, .08f, .72f));
        MenuHint->SetVisibility(ESlateVisibility::HitTestInvisible);
        Place(Canvas, MenuHint, {1, 0}, {1, 0}, {-24, 35}, {190, 50});
    }
    PositionRight(TEXT("HUD_MenuHint"), {-24, 35}, {190, 50});
    if (auto* MenuHint = Cast<UBorder>(Tree->FindWidget(TEXT("HUD_MenuHint"))))
    {
        MenuHint->ClearChildren();
        MenuHint->SetBrush(ICFirefightHUDLayout::WatercolorBrush(TEXT("MenuGlyph"), FBox2D({0,.075f},{1,.927f})));
        MenuHint->SetBrushColor(FLinearColor::White);
        MenuHint->SetPadding(FMargin(0));
        MenuHint->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
    if(!Tree->FindWidget(TEXT("HUD_BossBar")))
    {
        auto* Boss=Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("HUD_BossBar"));
        auto* BossSlot=Place(Canvas,Boss,{.5f,0},{.5f,0},{0,26},{720,78});BossSlot->SetZOrder(6);
        auto* Frame=Tree->ConstructWidget<UBorder>();Frame->SetBrushColor(FLinearColor(.2f,.12f,.08f,.95f));
        Place(Boss,Frame,{0,0},{0,0},{0,29},{720,29});
        auto* HP=Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),TEXT("BAR_BossHP"));
        HP->SetFillColorAndOpacity(FLinearColor(.82f,.09f,.12f));HP->SetPercent(1.f);
        Place(Boss,HP,{0,0},{0,0},{3,32},{714,23});
        auto* Name=Label(Tree,TEXT("TXT_BossName"),FText::GetEmpty(),23);Name->SetColorAndOpacity(FLinearColor(1,.8f,.47f));
        Place(Boss,Name,{0,0},{0,0},{0,0},{520,30});
        auto* Health=Label(Tree,TEXT("TXT_BossHP"),FText::GetEmpty(),16);Health->SetJustification(ETextJustify::Right);
        Place(Boss,Health,{0,0},{0,0},{500,4},{220,25});Boss->SetVisibility(ESlateVisibility::Collapsed);
    }
    if(!Tree->FindWidget(TEXT("TXT_HouseBuildHint")))
        Place(Canvas, Label(Tree, TEXT("TXT_HouseBuildHint"), FText::GetEmpty(), 22), {.5f, .69f}, {.5f, .5f}, {0, 0}, {680, 50});
    if(!Tree->FindWidget(TEXT("HUD_ControlGuide")))ICControlGuide::Build(Tree,Canvas);
    // Existing HUD instances are migrated in place; do not rebuild or remove
    // their runtime bindings when applying the selected legible typeface.
    for(const auto* Name:{TEXT("TXT_GameClock"),TEXT("TXT_Hint"),TEXT("TXT_Notice"),TEXT("TXT_HouseBuildHint"),
        TEXT("TXT_BossName"),TEXT("TXT_BossHP"),TEXT("TXT_GuideTitle"),TEXT("TXT_GuideBody"),TEXT("TXT_GuideNext"),TEXT("TextBlock_49")})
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
