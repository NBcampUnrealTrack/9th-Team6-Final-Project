// 몬스터 이름과 체력처럼 표적 정보를 화면에 배치합니다.
// 전투 중 어떤 요소를 어디에 보여 줄지 결정하는 화면 구성 코드입니다.

#include "UI/Gameplay/ICMonsterHUDLayout.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Data/Text/ICLocalization.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Engine/Texture2D.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"

namespace ICMonsterHUDLayout
{
namespace
{
const FLinearColor TextInk(FColor::FromHex(TEXT("342644")));
constexpr float BossWidth = 640.f;

FText MonsterName(FString Key)
{
    return ICLocalization::Localize(FText::FromStringTable(
        TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"), MoveTemp(Key)));
}

FSlateBrush Paint(const TCHAR* Asset)
{
    FSlateBrush Brush;
    const FString Path = FString::Printf(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/MonsterHUD/%s.%s"), Asset, Asset);
    Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr, *Path));
    Brush.DrawAs = Brush.GetResourceObject() ? ESlateBrushDrawType::Image : ESlateBrushDrawType::NoDrawType;
    return Brush;
}

UCanvasPanelSlot* Place(UCanvasPanel& Canvas, UWidget* Widget, FVector2D Position, FVector2D Extent)
{
    auto* Slot = Canvas.AddChildToCanvas(Widget);
    Slot->SetPosition(Position);
    Slot->SetSize(Extent);
    return Slot;
}

UImage* Image(UWidgetTree& Tree, const TCHAR* Name, const TCHAR* Asset)
{
    auto* Widget = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName(Name));
    Widget->SetBrush(Paint(Asset));
    Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Widget;
}

void StyleText(UTextBlock& Label, const FText& Sample, int32 FontSize, ETextJustify::Type Align)
{
    Label.SetText(Sample);
    Label.SetFont(ICFrontendLayout::StoryFont(FontSize, true));
    Label.SetColorAndOpacity(TextInk);
    Label.SetJustification(Align);
    Label.SetShadowColorAndOpacity(FLinearColor::Transparent);
    Label.SetShadowOffset(FVector2D::ZeroVector);
    Label.SetAutoWrapText(false);
    Label.SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    Label.SetVisibility(ESlateVisibility::HitTestInvisible);
}

void StyleHealth(UProgressBar& Bar, const TCHAR* Track, const TCHAR* Fill, float SampleHealth)
{
    auto Style = Bar.GetWidgetStyle();
    const auto TrackBrush = Paint(Track);
    const auto FillBrush = Paint(Fill);
    if (TrackBrush.GetResourceObject() && FillBrush.GetResourceObject())
    {
        Style.BackgroundImage = TrackBrush;
        Style.FillImage = FillBrush;
        Bar.SetFillColorAndOpacity(FLinearColor::White);
    }
    Style.EnableFillAnimation = false;
    Bar.SetWidgetStyle(Style);
    Bar.SetBarFillType(EProgressBarFillType::LeftToRight);
    Bar.SetBarFillStyle(EProgressBarFillStyle::Mask);
    Bar.SetBorderPadding(FVector2D::ZeroVector);
    Bar.SetPercent(SampleHealth);
}

void AddStatusRow(UWidgetTree& Tree, UCanvasPanel& Parent, const TCHAR* Name, FVector2D Position, FVector2D Size)
{
    const auto* Path = TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_MonsterStatusRow.WBP_IC_MonsterStatusRow_C");
    auto* Class = LoadClass<UICCharacterStatusWidget>(nullptr, Path);
    if (!Class) return;
    auto* Row = Tree.ConstructWidget<UICCharacterStatusWidget>(Class, FName(Name));
    Row->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Scale = Tree.ConstructWidget<UScaleBox>();
    Scale->SetStretch(EStretch::ScaleToFit);
    Scale->SetStretchDirection(EStretchDirection::DownOnly);
    Scale->SetContent(Row);
    auto* InnerSlot = CastChecked<UScaleBoxSlot>(Row->Slot);
    InnerSlot->SetHorizontalAlignment(HAlign_Center);
    InnerSlot->SetVerticalAlignment(VAlign_Center);
    Place(Parent, Scale, Position, Size);
}
}

void BuildOverhead(UWidgetTree& Tree)
{
    auto* Outer = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("MonsterHealthRoot"));
    Outer->SetWidthOverride(OverheadWidth);
    Outer->SetHeightOverride(OverheadHeight);
    Tree.RootWidget = Outer;
    auto* Canvas = Tree.ConstructWidget<UCanvasPanel>();
    Outer->SetContent(Canvas);
    Place(*Canvas, Image(Tree, TEXT("IMG_MonsterHealthPaper"), TEXT("T_IC_MonsterHealthPaper")), {4,0}, {172,36});
    auto* Name = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TXT_MonsterName"));
    StyleText(*Name, MonsterName(TEXT("MON_R01_001.NAME")), 15, ETextJustify::Center);
    Place(*Canvas, Name, {7,6}, {166,28});
    auto* Health = Tree.ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("BAR_MonsterHP"));
    StyleHealth(*Health, TEXT("T_IC_MonsterHPSegments"), TEXT("T_IC_MonsterHPFill"), .68f);
    Place(*Canvas, Health, {10,37}, {160,9});
    AddStatusRow(Tree, *Canvas, TEXT("MonsterStatusEffects"), {9,49}, {162,25});
}

bool BuildBoss(UWidgetTree& Tree)
{
    auto* Root = Cast<UCanvasPanel>(Tree.RootWidget);
    if (!Root) return false;
    if (Tree.FindWidget(TEXT("IMG_BossCombatPaper"))) return true;

    auto* Canvas = Cast<UCanvasPanel>(Tree.FindWidget(TEXT("HUD_BossBar")));
    auto* Health = Cast<UProgressBar>(Tree.FindWidget(TEXT("BAR_BossHP")));
    auto* Name = Cast<UTextBlock>(Tree.FindWidget(TEXT("TXT_BossName")));
    auto* Amount = Cast<UTextBlock>(Tree.FindWidget(TEXT("TXT_BossHP")));
    if (!Canvas) Canvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUD_BossBar"));
    if (!Health) Health = Tree.ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("BAR_BossHP"));
    if (!Name) Name = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TXT_BossName"));
    if (!Amount) Amount = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TXT_BossHP"));
    Health->RemoveFromParent();
    Name->RemoveFromParent();
    Amount->RemoveFromParent();
    if (Canvas->GetChildrenCount() > 0)
    {
        TArray<UWidget*> Retired;
        UWidgetTree::GetChildWidgets(Canvas, Retired);
        Canvas->ClearChildren();
        auto* DiscardedTree = NewObject<UWidgetTree>(GetTransientPackage(), NAME_None, RF_Transient);
        for (auto* Child : Retired)
            UWidgetTree::TryMoveWidgetToNewTree(Child, DiscardedTree);
    }
    Canvas->RemoveFromParent();
    auto* Slot = Place(*Root, Canvas, {0,21}, {BossWidth,110});
    Slot->SetAnchors(FAnchors(.5f, 0.f));
    Slot->SetAlignment({.5f,0.f});
    Slot->SetZOrder(6);
    Canvas->SetRenderTransformPivot({.5f,0.f});
    Canvas->SetRenderScale({1.17f,1.17f});

    Place(*Canvas, Image(Tree, TEXT("IMG_BossCombatPaper"), TEXT("T_IC_MonsterHealthPaper")), {0,0}, {BossWidth,89});
    Place(*Canvas, Image(Tree, TEXT("IMG_BossCombatSeal"), TEXT("T_IC_BossHealthSeal")), {48,25}, {13,13});
    StyleText(*Name, MonsterName(TEXT("MON_R01_BOSS_001.NAME")), 17, ETextJustify::Left);
    Place(*Canvas, Name, {71,16}, {378,34});
    StyleText(*Amount, FText::AsCultureInvariant(TEXT("6,820 / 10,430")), 12, ETextJustify::Right);
    Place(*Canvas, Amount, {427,22}, {164,28});
    StyleHealth(*Health, TEXT("T_IC_BossHPSegments"), TEXT("T_IC_BossHPFill"), .654f);
    Place(*Canvas, Health, {49,53}, {542,15});
    AddStatusRow(Tree, *Canvas, TEXT("BossStatusEffects"), {140,80}, {360,25});
    Canvas->SetVisibility(ESlateVisibility::Collapsed);
    return true;
}

void BuildStatusRow(UWidgetTree& Tree)
{
    auto* Root = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("MonsterStatusRow"));
    Tree.RootWidget = Root;
    auto* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("StatusEffects"));
    auto* RowSlot = Root->AddChildToOverlay(Row);
    RowSlot->SetHorizontalAlignment(HAlign_Center);
    RowSlot->SetVerticalAlignment(VAlign_Center);

    auto* Prototype = Tree.ConstructWidget<UImage>(UImage::StaticClass(), TEXT("StatusEffectPrototype"));
    Prototype->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Shield.T_IC_Status_Shield")));
    Prototype->SetVisibility(ESlateVisibility::Collapsed);
    Root->AddChildToOverlay(Prototype);

    auto* Overflow = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("StatusOverflow"));
    Overflow->SetBrush(FSlateRoundedBoxBrush(FLinearColor(FColor::FromHex(TEXT("3C3050"))), 6.f));
    Overflow->SetPadding(FMargin(4,2));
    auto* Count = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TXT_StatusOverflow"));
    StyleText(*Count, FText::GetEmpty(), 10, ETextJustify::Center);
    Count->SetColorAndOpacity(FLinearColor::White);
    Overflow->SetContent(Count);
    Overflow->SetVisibility(ESlateVisibility::Collapsed);
    Row->AddChildToHorizontalBox(Overflow);
}

FText ResolveName(const AICEnemyBase& Enemy)
{
    const auto& Definition = Enemy.GetMonsterDefinition();
    if (!Definition.NameKey.IsEmpty()) return MonsterName(Definition.NameKey);
    return Definition.ID.IsNone() ? FText::GetEmpty() : FText::FromName(Definition.ID);
}
}
