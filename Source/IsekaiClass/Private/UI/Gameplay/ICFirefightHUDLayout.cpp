// 전투 HUD에 필요한 위젯 배치와 표시 영역을 구성합니다.
// 전투 정보가 화면에서 서로 겹치지 않도록 공통 배치값을 정합니다.

#include "UI/Gameplay/ICFirefightHUDLayout.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Components/WrapBox.h"
#include "UI/Framework/ICText.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Brushes/SlateRoundedBoxBrush.h"

namespace ICFirefightHUDLayout
{
namespace
{
constexpr float PlayerStatusScale = 1.5f;
constexpr float PlayerEffectsWidth = 392.f;

UWidgetTree* Source()
{
    auto* Class = LoadClass<UUserWidget>(nullptr, TEXT("/Game/IsekaiClass/UI/SampleUI/FirefightUI/Blueprints/UserInterface/BP_Firefight_HUD.BP_Firefight_HUD_C"));
    auto* Generated = Cast<UWidgetBlueprintGeneratedClass>(Class);
    return Generated ? Generated->GetWidgetTreeArchetype() : nullptr;
}
UCanvasPanelSlot* At(UCanvasPanel* Parent, UWidget* Widget, FVector2D Position, FVector2D Size)
{
    auto* Slot = Parent->AddChildToCanvas(Widget);
    Slot->SetPosition(Position); Slot->SetSize(Size);
    return Slot;
}
void Layout(UCanvasPanelSlot* To, const UCanvasPanelSlot* From)
{
    To->SetLayout(From->GetLayout()); To->SetAutoSize(From->GetAutoSize()); To->SetZOrder(From->GetZOrder());
}
// Copy designer widgets and their slots; none of the sample HUD's gameplay graphs are imported.
UWidget* Copy(UWidgetTree* Tree, UWidget* From, FName Name = NAME_None)
{
    if (!From) return nullptr;
    if (Name.IsNone()) Name = From->GetFName();
    if (auto* Canvas = Cast<UCanvasPanel>(From))
    {
        auto* Result = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), Name);
        Result->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        Result->SetRenderTransform(Canvas->GetRenderTransform());
        for (auto* Child : Canvas->GetAllChildren())
            if (auto* NewChild = Copy(Tree, Child))
                Layout(Result->AddChildToCanvas(NewChild), CastChecked<UCanvasPanelSlot>(Child->Slot));
        return Result;
    }
    auto* Result = DuplicateObject<UWidget>(From, Tree, Name);
    Result->Slot = nullptr;
    Result->SetVisibility(ESlateVisibility::HitTestInvisible);
    if (auto* Image = Cast<UImage>(Result))
    {
        auto Brush = Image->GetBrush();
        if (auto* Texture = Cast<UTexture2D>(Brush.GetResourceObject()); Texture && Brush.ImageSize.IsZero())
        { Brush.ImageSize = FVector2D(Texture->GetSizeX(), Texture->GetSizeY()); Image->SetBrush(Brush); }
    }
    return Result;
}
UUserWidget* Child(UWidgetTree* Tree, const TCHAR* Asset, FName Name)
{
    const FString Path = FString::Printf(TEXT("/Game/IsekaiClass/UI/Widget/%s.%s_C"), Asset, Asset);
    auto* Class = LoadClass<UUserWidget>(nullptr, *Path);
    return Class ? Tree->ConstructWidget<UUserWidget>(Class, Name) : nullptr;
}
UTextBlock* Text(UWidgetTree* Tree, FName Name, int32 Size)
{
    auto* Result = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Result->SetFont(ICFrontendLayout::StoryFont(Size, true));
    Result->SetColorAndOpacity(FLinearColor::White);
    Result->SetShadowColorAndOpacity(FLinearColor::Black); Result->SetShadowOffset({1, 1});
    Result->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Result;
}
}

FSlateBrush WatercolorBrush(const TCHAR* Asset, FBox2D Region)
{
    const FString Path = FString::Printf(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/HUD/T_IC_HUD_%s.T_IC_HUD_%s"), Asset, Asset);
    FSlateBrush Brush;
    Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr, *Path));
    Brush.DrawAs = ESlateBrushDrawType::Image;
    if (Region.bIsValid) Brush.SetUVRegion(Region);
    return Brush;
}

bool Status(UWidgetTree* Tree, bool Player, bool Alternate)
{
    (void)Alternate;
    auto* Root = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("StatusCanvas"));
    Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    const FVector2D CardSize = Player ? PlayerStatusSize : CompanionStatusSize;
    const float RailX = Player ? 228.f : 195.f;
    const float RailWidth = Player ? 221.f : 208.f;
    const FSoftObjectPath PortraitPath(Player
        ? TEXT("/Game/IsekaiClass/Player/Portrait/Male.Male")
        : TEXT("/Game/IsekaiClass/NPC/FinalVRoid/R01/NPC_R01_002/T_Portrait.T_Portrait"));

    const auto Art = [Tree, Root](const TCHAR* Name, const TCHAR* Texture, FVector2D Pos, FVector2D Extent, int32 Z)
    {
        auto* Widget = Tree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
        Widget->SetBrush(WatercolorBrush(Texture));
        Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
        At(Root, Widget, Pos, Extent)->SetZOrder(Z);
    };
    Art(TEXT("StatusWash"), TEXT("StatusRail"), Player ? FVector2D(107,92) : FVector2D(93,49),
        Player ? FVector2D(430,126) : FVector2D(354,99), 0);

    const FVector2D PortraitSize = Player ? FVector2D(192,160) : FVector2D(152,111);
    auto* Portrait = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_Portrait"));
    FSlateBrush PortraitBrush;
    PortraitBrush.DrawAs = ESlateBrushDrawType::Image;
    PortraitBrush.SetResourceObject(PortraitPath.TryLoad());
    PortraitBrush.SetUVRegion(FBox2D({.09f,.035f},{.91f,.78f}));
    Portrait->SetBrush(PortraitBrush);
    Portrait->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* PortraitBox = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PortraitBox"));
    PortraitBox->SetContent(Portrait);
    At(Root, PortraitBox, Player ? FVector2D(18,1) : FVector2D(19,0), PortraitSize)->SetZOrder(1);
    Art(TEXT("NameWash"), Player ? TEXT("PlayerNameStarflower") : TEXT("StatusName"),
        Player ? FVector2D(0,126) : FVector2D(0,78),
        Player ? FVector2D(219,94) : FVector2D(185,72), 3);
    auto* Name = Text(Tree, TEXT("TXT_Name"), Player ? 24 : 22);
    Name->SetJustification(ETextJustify::Center);
    Name->SetColorAndOpacity(FLinearColor::FromSRGBColor(FColor(255,249,233)));
    Name->SetText(FText::AsCultureInvariant(Player ? TEXT("새벽의별지기\n은빛숲여행자") : TEXT("리세아")));
    auto* NameFit = Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("NameFit"));
    NameFit->SetStretch(EStretch::ScaleToFit);
    NameFit->SetStretchDirection(EStretchDirection::DownOnly);
    NameFit->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* NameSlot = CastChecked<UScaleBoxSlot>(NameFit->SetContent(Name));
    NameSlot->SetHorizontalAlignment(HAlign_Center);
    NameSlot->SetVerticalAlignment(VAlign_Center);
    At(Root, NameFit, Player ? FVector2D(17,145) : FVector2D(11,91),
        Player ? FVector2D(173,62) : FVector2D(151,49))->SetZOrder(4);

    auto* Rail = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ResourceRail"));
    Rail->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    At(Root, Rail, {RailX, Player ? 116.f : 66.f}, {RailWidth, Player ? 90.f : 66.f})->SetZOrder(2);
    const FSlateRoundedBoxBrush Track(FLinearColor::FromSRGBColor(FColor(143,128,167,191)), 5);
    const FSlateRoundedBoxBrush Fill(FLinearColor::White, 5);
    const auto CreateBar = [&](FName Name, FVector2D Pos, FVector2D Extent, FColor Color)
    {
        auto* Value = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), Name);
        FProgressBarStyle Style;
        Style.BackgroundImage = Track;
        Style.FillImage = Fill;
        Style.EnableFillAnimation = false;
        Value->SetWidgetStyle(Style);
        Value->SetBarFillStyle(EProgressBarFillStyle::Scale);
        Value->SetFillColorAndOpacity(FLinearColor::FromSRGBColor(Color));
        Value->SetBorderPadding(FVector2D::ZeroVector);
        At(Rail, Value, Pos, Extent);
        return Value;
    };
    struct FVitalStyle { const TCHAR* Key; FColor Tint; int32 Current; int32 Max; };
    const FVitalStyle Vitals[] = {
        {TEXT("HP"), FColor(190,105,121), Player ? 200 : 142, Player ? 300 : 180},
        {TEXT("MP"), FColor(99,136,189), Player ? 54 : 38, Player ? 80 : 60},
        {TEXT("SP"), FColor(176,138,73), 196, 300}
    };
    for (int32 Index = 0; Index < (Player ? 3 : 2); ++Index)
    {
        const FVitalStyle& Vital = Vitals[Index];
        const float Y = Index * 26.f;
        auto* Bar = CreateBar(FName(*(FString(TEXT("BAR_")) + Vital.Key)), {0,Y+8.f}, {RailWidth,10}, Vital.Tint);
        Bar->SetPercent(float(Vital.Current) / Vital.Max);
        auto* Value = Text(Tree, FName(*(FString(TEXT("VALUE_")) + Vital.Key)), 17);
        Value->SetText(ICText::FormatText(TEXT("HUDResourceValue"), FText::AsCultureInvariant(Vital.Key), Vital.Current, Vital.Max));
        Value->SetColorAndOpacity(FLinearColor::Black);
        Value->SetShadowOffset(FVector2D::ZeroVector);
        Value->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
        At(Rail, Value, {9,Y+1.f}, {RailWidth-14,26})->SetZOrder(1);
    }
    const float SegmentWidth = (RailWidth-4.f)/3.f;
    for (int32 Index = 0; Index < 3; ++Index)
        CreateBar(FName(*FString::Printf(TEXT("BAR_MP%d"),Index+1)), {Index*(SegmentWidth+2.f),34.f}, {SegmentWidth,10}, Vitals[1].Tint)
            ->SetVisibility(ESlateVisibility::Collapsed);

    auto* Prototype = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("StatusEffectPrototype"));
    Prototype->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Shield.T_IC_Status_Shield")));
    Prototype->SetVisibility(ESlateVisibility::HitTestInvisible);
    At(Root, Prototype, {RailX, Player ? 26.f : 0.f}, {24,24})->SetZOrder(5);
    auto* EffectsPanel = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("StatusEffectsPanel"));
    EffectsPanel->SetBrushColor(FLinearColor::Transparent);
    EffectsPanel->SetPadding(FMargin(0));
    EffectsPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Effects = Tree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass(), TEXT("StatusEffects"));
    Effects->SetInnerSlotPadding({3,2});
    EffectsPanel->SetContent(Effects);
    if (Player)
    {
        Effects->SetOrientation(Orient_Horizontal);
        Effects->SetExplicitWrapSize(true);
        Effects->SetWrapSize(PlayerEffectsWidth);
        At(Rail, EffectsPanel, {0,-32}, {PlayerEffectsWidth,28})->SetZOrder(6);
    }
    else
    {
        At(Root, EffectsPanel, {RailX,0}, {CardSize.X-RailX-18,59})->SetZOrder(6);
    }
    auto* Overflow = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("StatusOverflow"));
    Overflow->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.14f,.17f,.31f,.94f), 7.f));
    Overflow->SetPadding(FMargin(5,2));
    Overflow->SetVisibility(ESlateVisibility::Collapsed);
    auto* OverflowText = Text(Tree, TEXT("TXT_StatusOverflow"), 11);
    OverflowText->SetJustification(ETextJustify::Center);
    Overflow->SetContent(OverflowText);
    Effects->AddChildToWrapBox(Overflow);

    auto* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("StatusSize"));
    Size->SetWidthOverride(CardSize.X);
    Size->SetHeightOverride(CardSize.Y);
    Size->SetContent(Root);
    Tree->RootWidget = Size;
    UICCharacterStatusWidget::BuildSkillCooldownOverlay(Tree);
    return true;
}

bool PlaceStatusCards(UWidgetTree* Tree)
{
    auto* Player = Tree ? Tree->FindWidget(TEXT("HUD_PlayerStatus")) : nullptr;
    auto* Companions = Tree ? Tree->FindWidget(TEXT("HUD_Companions")) : nullptr;
    auto* PlayerSlot = Player ? Cast<UCanvasPanelSlot>(Player->Slot) : nullptr;
    auto* CompanionSlot = Companions ? Cast<UCanvasPanelSlot>(Companions->Slot) : nullptr;
    if (!PlayerSlot || !CompanionSlot) return false;

    for (auto* Slot : {PlayerSlot, CompanionSlot})
    {
        Slot->Modify();
        Slot->SetAnchors(FAnchors(0,1));
        Slot->SetAlignment({0,1});
        Slot->SetAutoSize(true);
    }
    PlayerSlot->SetPosition({32,-24});
    PlayerSlot->SetSize(PlayerStatusSize);
    Player->SetRenderTransformPivot({0,1});
    Player->SetRenderScale({PlayerStatusScale,PlayerStatusScale});
    CompanionSlot->SetPosition({32,-24-PlayerStatusSize.Y*PlayerStatusScale+12});
    CompanionSlot->SetSize(CompanionStatusSize);
    return true;
}

bool ConfigureMenuHint(UWidgetTree* Tree)
{
    auto* Hint = Tree ? Cast<UBorder>(Tree->FindWidget(TEXT("HUD_MenuHint"))) : nullptr;
    auto* Slot = Hint ? Cast<UCanvasPanelSlot>(Hint->Slot) : nullptr;
    if (!Slot) return false;
    auto Brush = WatercolorBrush(TEXT("MenuHintWatercolor"));
    if (!Brush.GetResourceObject()) Brush = WatercolorBrush(TEXT("MenuHintRounded"));
    if (!Brush.GetResourceObject()) return false;

    Hint->Modify();
    Hint->ClearChildren();
    Hint->SetBrush(Brush);
    Hint->SetBrushColor(FLinearColor::White);
    Hint->SetPadding(FMargin(0));
    Hint->SetVisibility(ESlateVisibility::HitTestInvisible);
    Slot->Modify();
    Slot->SetAnchors(FAnchors(1,0));
    Slot->SetAlignment({1,0});
    Slot->SetPosition({-39,18});
    Slot->SetSize({316,90});
    Slot->SetAutoSize(false);
    return true;
}

bool QuickSlot(UWidgetTree* Tree)
{
    auto* Root=Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("QuickSlotCanvas"));
    Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);Tree->RootWidget=Root;
    auto* Frame=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("QuickSlotWatercolorFrame"));
    const FSlateBrush SlotArt = WatercolorBrush(TEXT("BlankSlot"), FBox2D({.057f, .062f}, {.945f, .945f}));
    Frame->SetBrush(SlotArt);
    Frame->SetColorAndOpacity(FLinearColor(.73f,.76f,.89f,.92f));
    Frame->SetVisibility(ESlateVisibility::HitTestInvisible);At(Root,Frame,{0,0},{60,60});
    auto* Icon=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_ItemIcon"));
    Icon->SetVisibility(ESlateVisibility::Collapsed);auto* IconSlot=At(Root,Icon,{7,7},{46,46});IconSlot->SetZOrder(1);
    auto* Overlay=Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),TEXT("BAR_ItemCooldown"));
    FProgressBarStyle Style;Style.BackgroundImage.DrawAs=ESlateBrushDrawType::NoDrawType;
    Style.FillImage.DrawAs=ESlateBrushDrawType::RoundedBox;Style.FillImage.TintColor=FLinearColor::White;
    Style.FillImage.OutlineSettings.CornerRadii=FVector4(7,7,7,7);
    Style.FillImage.OutlineSettings.RoundingType=ESlateBrushRoundingType::FixedRadius;
    Overlay->SetWidgetStyle(Style);Overlay->SetBorderPadding({0,0});Overlay->SetPercent(0.f);
    Overlay->SetVisibility(ESlateVisibility::Hidden);
    auto* OverlaySlot=At(Root,Overlay,{7,7},{46,46});OverlaySlot->SetZOrder(2);
    auto* Count=Text(Tree,TEXT("TXT_Count"),15);Count->SetJustification(ETextJustify::Right);
    auto* CountSlot=At(Root,Count,{29,35},{25,20});CountSlot->SetZOrder(3);
    auto* Cooldown=Text(Tree,TEXT("TXT_ItemCooldown"),19);Cooldown->SetJustification(ETextJustify::Center);
    Cooldown->SetVisibility(ESlateVisibility::Hidden);auto* CDSlot=At(Root,Cooldown,{7,15},{46,27});CDSlot->SetZOrder(4);
    auto* KeyArt=Tree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(),TEXT("QuickSlotKeyArt"));
    KeyArt->SetVisibility(ESlateVisibility::HitTestInvisible);
    for(int32 Number=1;Number<=4;++Number)
    {
        const FString Asset=FString::Printf(TEXT("SlotKey%d"),Number);
        auto* Badge=Tree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*FString::Printf(TEXT("IMG_%s"),*Asset)));
        Badge->SetBrush(WatercolorBrush(*Asset));
        KeyArt->AddChild(Badge);
    }
    auto* KeyBadge=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("QuickSlotGamepadBadge"));
    KeyBadge->SetBrush(SlotArt);KeyBadge->SetBrushColor(FLinearColor(.38f,.42f,.63f));KeyBadge->SetPadding(FMargin(1));
    auto* Key=Text(Tree,TEXT("TXT_SlotKey"),16);Key->SetText(FText::GetEmpty());Key->SetJustification(ETextJustify::Center);
    KeyBadge->SetContent(Key);
    KeyBadge->SetVerticalAlignment(VAlign_Center);
    KeyArt->AddChild(KeyBadge);
    At(Root,KeyArt,{64,17},{26,26})->SetZOrder(3);
    return true;
}

bool QuickSlots(UWidgetTree* Tree)
{
    auto* Root = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CanvasPanel_94"));
    Tree->RootWidget = Root;
    // Preserve the individual slot widget and its bindings; only arrange the four cells vertically.
    for (int32 Index = 0; Index < 4; ++Index)
        if (auto* Cell = Child(Tree, TEXT("WBP_IC_QuickSlot"), FName(*FString::Printf(TEXT("QuickSlot%d"), Index + 1))))
        {
            auto* Slot = At(Root, Cell, {0, Index * 65.f}, {90, 63});
            Slot->SetAnchors(FAnchors(0, 0));
        }
    return true;
}

void Target(UWidgetTree* Tree, UCanvasPanel* HUD)
{
    auto* Sample = Source();
    auto* Panel = Sample ? Cast<UCanvasPanel>(Sample->FindWidget(TEXT("CanvasPanel"))) : nullptr;
    if (!Panel) return;
    auto* Root = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUD_TargetInfo"));
    for (const TCHAR* Key : {TEXT("Image_65"), TEXT("Image_66"), TEXT("TextBlock_49"), TEXT("ProgressBar_13")})
        if (auto* Original = Sample->FindWidget(Key))
        {
            auto* Widget = Copy(Tree, Original);
            Layout(Root->AddChildToCanvas(Widget), CastChecked<UCanvasPanelSlot>(Original->Slot));
            if (auto* TextWidget = Cast<UTextBlock>(Widget)) { TextWidget->SetFont(ICFrontendLayout::StoryFont(13,true)); TextWidget->SetText(FText::GetEmpty()); }
        }
    Root->SetVisibility(ESlateVisibility::Collapsed);
    auto* Slot = At(HUD, Root, {0, 72}, {85, 32}); Slot->SetAnchors(FAnchors(.5f, 0)); Slot->SetAlignment({.5f, 0});
    Root->SetRenderScale({2, 2}); Slot->SetZOrder(4);
}
}
