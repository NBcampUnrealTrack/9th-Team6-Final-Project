// 수채화 테마의 저장·불러오기 화면 배치를 구성합니다.
// 슬롯 카드나 미리보기가 해당 화면에 들어갈 위치와 스타일을 준비합니다.

#include "ICWatercolorSaveLayout.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateNoResource.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "UI/Save/ICSaveSlotWidget.h"
#include "World/ICAtlasCatalog.h"

namespace ICWatercolorSaveLayout::Private
{
const FColor Ink(58, 67, 111);
const FColor Paper(251, 242, 222);

FSlateBrush Art(const TCHAR* Name)
{
    const FString Path = FString::Printf(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Save/T_IC_Save_%s.T_IC_Save_%s"), Name, Name);
    FSlateBrush Brush;
    Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr, *Path));
    Brush.DrawAs = ESlateBrushDrawType::Image;
    return Brush;
}

void Fill(UCanvasPanel* Canvas, UWidget* Widget)
{
    auto* Slot = Canvas->AddChildToCanvas(Widget);
    Slot->SetAnchors(FAnchors(0, 0, 1, 1));
    Slot->SetOffsets(FMargin(0));
}

void Place(UCanvasPanel* Canvas, UWidget* Widget, const FMargin& Rect)
{
    Canvas->AddChildToCanvas(Widget)->SetOffsets(Rect);
}

UImage* Image(UWidgetTree* Tree, FName Name, const TCHAR* Texture)
{
    auto* Widget = Tree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
    if (Texture) Widget->SetBrush(Art(Texture));
    Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Widget;
}

UTextBlock* Label(UWidgetTree* Tree, FName Name, int32 Size, FColor Color, ETextJustify::Type Align,
                  const TCHAR* Key = nullptr, bool bBold = false)
{
    auto* Widget = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    const auto* Font = LoadObject<UFont>(nullptr, TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_DialogueMyeongjo.FONT_IC_DialogueMyeongjo"));
    Widget->SetFont(Font ? FSlateFontInfo(Font, Size, bBold ? TEXT("Bold") : TEXT("Regular")) : ICFrontendLayout::Font(Size, bBold));
    Widget->SetJustification(Align);
    Widget->SetColorAndOpacity(FLinearColor::FromSRGBColor(Color));
    Widget->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    Widget->SetClipping(EWidgetClipping::ClipToBounds);
    Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
    if (Key) Widget->SetText(ICFrontendLayout::Text(Key));
    return Widget;
}

UButton* Button(UWidgetTree* Tree, FName Name, const TCHAR* Texture,
                TSubclassOf<UButton> Class = UButton::StaticClass())
{
    auto* Widget = Tree->ConstructWidget<UButton>(Class, Name);
    FButtonStyle Style;
    Style.NormalPadding = Style.PressedPadding = FMargin(0);
    Style.Normal = Texture ? Art(Texture) : FSlateBrush(FSlateNoResource());
    Style.Hovered = Style.Pressed = Style.Disabled = Style.Normal;
    if (Texture)
    {
        Style.Hovered.TintColor = FLinearColor(1.16f, 1.12f, 1.03f);
        Style.Pressed.TintColor = FLinearColor(.88f, .82f, .86f);
        Style.Disabled.TintColor = FLinearColor(.76f, .76f, .79f, .73f);
    }
    Widget->SetStyle(Style);
    return Widget;
}

UCanvasPanel* ButtonContent(UWidgetTree* Tree, UButton* Parent)
{
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>();
    Canvas->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Slot = CastChecked<UButtonSlot>(Parent->SetContent(Canvas));
    Slot->SetPadding(FMargin(0));
    Slot->SetHorizontalAlignment(HAlign_Fill);
    Slot->SetVerticalAlignment(VAlign_Fill);
    return Canvas;
}
}

void ICWatercolorSaveLayout::BuildScreen(UWidgetTree* Tree)
{
    using namespace Private;
    auto* Scale = Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("SaveScreenScale"));
    Scale->SetStretch(EStretch::ScaleToFit);
    Tree->RootWidget = Scale;
    auto* Size = Tree->ConstructWidget<USizeBox>();
    Size->SetWidthOverride(1672);
    Size->SetHeightOverride(941);
    Scale->SetContent(Size);
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>();
    Size->SetContent(Canvas);
    Fill(Canvas, Image(Tree, TEXT("IMG_SaveScenery"), TEXT("Scenery")));
    Place(Canvas, Image(Tree, TEXT("IMG_SaveLogo"), TEXT("Logo")), {40, 20, 424, 135});
    Place(Canvas, Image(Tree, TEXT("IMG_SaveRibbon"), TEXT("Ribbon")), {13, 154, 508, 208});
    Place(Canvas, Label(Tree, TEXT("IC_SaveLoad_Title"), 26, Ink, ETextJustify::Center, TEXT("SaveCard_Title"), true),
          {138, 195, 303, 49});

    auto* Deck = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("IC_SaveLoad_CardDeck"));
    Deck->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Fill(Canvas, Deck);
    auto* SlotClass = LoadClass<UICSaveSlotWidget>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_SaveSlot.WBP_IC_SaveSlot_C"));
    if (SlotClass)
    {
        const TCHAR* Names[] = {TEXT("SaveDeckLeft"), TEXT("SaveDeckCenter"), TEXT("SaveDeckRight")};
        const FMargin Positions[] = {{148, 295, 402, 264}, {510, 222, 654, 387}, {1124, 295, 402, 264}};
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
        {
            auto* Card = Tree->ConstructWidget<UICSaveSlotWidget>(SlotClass, Names[Index]);
            Card->SetDesignPreviewSelected(Index == 1);
            auto* Slot = Deck->AddChildToCanvas(Card);
            Slot->SetOffsets(Positions[Index]);
            Slot->SetZOrder(Index == 1 ? 1 : 0);
        }
    }
    auto* LegacyList = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("IC_SaveLoad_SlotList"));
    LegacyList->SetVisibility(ESlateVisibility::Collapsed);
    Place(Canvas, LegacyList, {0, 0, 0, 0});

    for (const TCHAR* Action : {TEXT("Load"), TEXT("Save")})
    {
        const FString Name = FString(TEXT("IC_SaveLoad_")) + Action;
        auto* Primary = Button(Tree, *Name, TEXT("Continue"));
        auto* Caption = Label(Tree, *(Name + TEXT("_Text")), 25, Ink, ETextJustify::Center, Action, true);
        Place(ButtonContent(Tree, Primary), Caption, {207, 34, 138, 44});
        Place(Canvas, Primary, {583, 603, 475, 110});
    }

    auto* Close = Button(Tree, TEXT("IC_SaveLoad_Close"), TEXT("Back"));
    Place(ButtonContent(Tree, Close), Image(Tree, TEXT("IMG_SaveBackArrow"), TEXT("BackArrow")), {29, 14, 34, 24});
    Place(Canvas, Close, {790, 708, 92, 52});

    auto* Delete = Button(Tree, TEXT("IC_SaveLoad_Delete"), nullptr);
    Delete->SetContent(Label(Tree, TEXT("IC_SaveLoad_Delete_Text"), 16, Ink, ETextJustify::Center, TEXT("Save_Delete")));
    Place(Canvas, Delete, {1430, 689, 90, 35});
    auto* Notice = Label(Tree, TEXT("IC_SaveLoad_Notice"), 17, Ink, ETextJustify::Center);
    Notice->SetShadowColorAndOpacity(FLinearColor(1.f, .95f, .82f, .75f));
    Notice->SetShadowOffset({0, 1});
    Place(Canvas, Notice, {421, 764, 830, 47});
}

void ICWatercolorSaveLayout::BuildCard(UWidgetTree* Tree)
{
    using namespace Private;
    auto* Pick = Button(Tree, TEXT("IC_SaveSlot_Button"), nullptr, UICSaveRowButton::StaticClass());
    Tree->RootWidget = Pick;
    auto* Switcher = Tree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("SaveCardLayout"));
    Fill(ButtonContent(Tree, Pick), Switcher);

    for (const bool bCenter : {true, false})
    {
        auto* Face = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), bCenter ? TEXT("SaveCardCenterFace") : TEXT("SaveCardSideFace"));
        Switcher->AddChild(Face);
        const auto Name = [bCenter](const TCHAR* Base)
        {
            return bCenter ? FName(Base) : FName(*(FString(Base) + TEXT("Side")));
        };
        const auto AddArt = [Tree, Face, &Name](const TCHAR* Id, const TCHAR* Texture, const FMargin& Rect)
        {
            Place(Face, Image(Tree, Name(Id), Texture), Rect);
        };
        const FMargin Thumb = bCenter ? FMargin(36, 45, 581, 243) : FMargin(23, 20, 355, 156);
        AddArt(TEXT("SaveCardShadow"), TEXT("Shadow"), bCenter ? FMargin(12, 31, 625, 352) : FMargin(4, 6, 394, 255));
        AddArt(TEXT("SaveCardEmpty"), TEXT("Empty"), Thumb);
        auto* Photo = Image(Tree, Name(TEXT("SaveCardThumbnail")), nullptr);
        Photo->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr, bCenter
            ? TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Save/Regions/T_IC_Save_R01.T_IC_Save_R01")
            : TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Save/Regions/T_IC_Save_R02.T_IC_Save_R02")));
        Place(Face, Photo, Thumb);
        AddArt(TEXT("SaveCardFooter"), bCenter ? TEXT("Footer") : TEXT("SideFooter"),
               bCenter ? FMargin(36, 285, 581, 63) : FMargin(23, 175, 355, 62));
        Fill(Face, Image(Tree, Name(TEXT("SaveCardFrame")), bCenter ? TEXT("SelectedFrame") : TEXT("Frame")));

        if (bCenter)
        {
            AddArt(TEXT("SaveCardFlowers"), TEXT("Flowers"), {520, 230, 97, 57});
            AddArt(TEXT("SaveCardRegionBadge"), TEXT("RegionBadge"), {36, 45, 280, 65});
            auto* RegionName = Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("SaveCardRegionNameFit"));
            RegionName->SetStretch(EStretch::ScaleToFit);
            RegionName->SetStretchDirection(EStretchDirection::DownOnly);
            auto* RegionLabel = Label(Tree, TEXT("SaveCardRegion"), 22, Paper, ETextJustify::Left, nullptr, true);
            if (const auto* Example = ICAtlas::Region(TEXT("R03"))) RegionLabel->SetText(Example->DisplayName);
            auto* RegionSlot = CastChecked<UScaleBoxSlot>(RegionName->SetContent(RegionLabel));
            RegionSlot->SetHorizontalAlignment(HAlign_Left);
            RegionSlot->SetVerticalAlignment(VAlign_Center);
            Place(Face, RegionName, {99, 52, 201, 52});

            auto* ManualBadge = Image(Tree, TEXT("SaveCardSlotBadge"), TEXT("SlotBadge"));
            ManualBadge->SetVisibility(ESlateVisibility::Collapsed);
            Place(Face, ManualBadge, {482, 56, 123, 44});
            auto* ManualName = Label(Tree, TEXT("SaveCardSlotName"), 16, Paper, ETextJustify::Center);
            ManualName->SetVisibility(ESlateVisibility::Collapsed);
            Place(Face, ManualName, {487, 65, 112, 28});
        }

        AddArt(TEXT("SaveCardAutoBadge"), TEXT("AutoBadge"), bCenter ? FMargin(503, 43, 105, 101) : FMargin(301, 17, 72, 69));
        AddArt(TEXT("SaveCardAutoWordmark"), TEXT("AutoWordmark"), bCenter ? FMargin(525, 66, 61, 29) : FMargin(312, 31, 50, 22));
        auto* Footer = Label(Tree, Name(TEXT("IC_SaveSlot_Label")), 19, Paper, ETextJustify::Left, nullptr, true);
        if (const auto* Example = ICAtlas::Region(bCenter ? TEXT("R01") : TEXT("R02"))) Footer->SetText(Example->DisplayName);
        Place(Face, Footer, bCenter ? FMargin(60, 300, 333, 34) : FMargin(41, 189, 220, 33));
        auto* Time = Label(Tree, Name(TEXT("SaveCardTime")), 17, Paper, ETextJustify::Right);
        Time->SetText(FText::AsCultureInvariant(TEXT("07:24:10")));
        Place(Face, Time, bCenter ? FMargin(401, 300, 195, 34) : FMargin(265, 189, 94, 33));
    }
}
