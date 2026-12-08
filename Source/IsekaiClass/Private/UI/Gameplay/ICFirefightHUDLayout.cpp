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
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Brushes/SlateRoundedBoxBrush.h"

namespace ICFirefightHUDLayout
{
namespace
{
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
    // Preserve the runtime widget names and data bindings while authoring a
    // compact, transparent card with a full upper-body portrait.
    (void)Alternate;
    auto* Root=Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("StatusCanvas"));
    Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Tree->RootWidget=Root;
    const float Width=Player?445.f:330.f, Height=Player?194.f:100.f;
    const float PortraitWidth=Player?161.f:96.f, PortraitHeight=Player?182.f:96.f;
    const float RailX=Player?165.f:104.f, RailWidth=Player?260.f:220.f;
    auto* Portrait=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Portrait"));
    Portrait->SetVisibility(ESlateVisibility::Hidden);
    auto* PortraitBox=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("PortraitBox"));
    PortraitBox->SetWidthOverride(PortraitWidth);PortraitBox->SetHeightOverride(PortraitHeight);PortraitBox->SetContent(Portrait);
    At(Root,PortraitBox,{0,0},{PortraitWidth,PortraitHeight});
    auto* Name = Text(Tree, TEXT("TXT_Name"), Player ? 24 : 20);
    auto NameFont = Name->GetFont();
    NameFont.OutlineSettings.OutlineSize = 1;
    NameFont.OutlineSettings.OutlineColor = FLinearColor(.025f, .035f, .075f);
    Name->SetFont(NameFont);
    auto* NameFit = Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("NameFit"));
    NameFit->SetStretch(EStretch::ScaleToFit);
    NameFit->SetStretchDirection(EStretchDirection::DownOnly);
    NameFit->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* NameAlignment = CastChecked<UScaleBoxSlot>(NameFit->SetContent(Name));
    NameAlignment->SetHorizontalAlignment(HAlign_Left);
    NameAlignment->SetVerticalAlignment(VAlign_Center);
    At(Root, NameFit, {RailX, Player ? 26.f : 1.f}, {RailWidth, Player ? 30.f : 27.f});
    const FSlateBrush Fill = WatercolorBrush(TEXT("VitalFill"), FBox2D({.023f, .414f}, {.977f, .585f}));
    const FSlateRoundedBoxBrush Track(FLinearColor(.10f, .12f, .22f, .80f), 6,
        FLinearColor(.69f, .70f, .78f, .78f), 1);
    auto CreateBar=[&](FName Name,FVector2D Pos,FVector2D Extent,FLinearColor Color)
    {
        auto* Value=Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),Name);
        FProgressBarStyle Style;
        Style.BackgroundImage = Track;
        Style.FillImage = Fill;
        Style.EnableFillAnimation=false;Value->SetWidgetStyle(Style);
        Value->SetBarFillStyle(EProgressBarFillStyle::Scale);
        Value->SetFillColorAndOpacity(Color);Value->SetBorderPadding({2,2});Value->SetPercent(0.f);
        At(Root,Value,Pos,Extent);return Value;
    };
    const float BarY=Player?100.f:63.f;
    CreateBar(TEXT("BAR_HP"),{RailX,BarY},{RailWidth,15},{.90f,.36f,.43f});
    const float SegmentWidth=(RailWidth-4.f)/3.f;
    for(int32 Index=0;Index<3;++Index)
        CreateBar(FName(*FString::Printf(TEXT("BAR_MP%d"),Index+1)),
            {RailX+Index*(SegmentWidth+2.f),BarY+18.f},{SegmentWidth,14},{.27f,.56f,.90f})->SetVisibility(ESlateVisibility::Collapsed);
    CreateBar(TEXT("BAR_MP"),{RailX,BarY+18.f},{RailWidth,14},{.27f,.56f,.90f});
    if(Player)CreateBar(TEXT("BAR_SP"),{RailX,BarY+36.f},{RailWidth,14},{1.f,.76f,.31f});
    auto* Prototype=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("StatusEffectPrototype"));
    Prototype->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr, TEXT("/Game/IsekaiClass/UI/SampleUI/MorpheusGUI/textures/Icons/512/t_Star_512.t_Star_512")));
    Prototype->SetVisibility(ESlateVisibility::Collapsed);At(Root,Prototype,{0,0},{24,24});
    auto* EffectsPanel=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("StatusEffectsPanel"));
    EffectsPanel->SetBrushColor(FLinearColor::Transparent);EffectsPanel->SetPadding(FMargin(0));
    auto* Effects=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("StatusEffects"));
    EffectsPanel->SetContent(Effects);
    auto* EffectsSlot=At(Root,EffectsPanel,{RailX,Player?60.f:30.f},{Player?140.f:108.f,32});EffectsSlot->SetZOrder(20);
    auto* Overflow=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("StatusOverflow"));
    Overflow->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.14f,.17f,.31f,.94f), 7.f));Overflow->SetPadding(FMargin(2));Overflow->SetVisibility(ESlateVisibility::Collapsed);
    auto* OverflowText=Text(Tree,TEXT("TXT_StatusOverflow"),11);OverflowText->SetText(FText::FromString(TEXT("+0")));
    OverflowText->SetJustification(ETextJustify::Center);Overflow->SetContent(OverflowText);
    Effects->AddChildToHorizontalBox(Overflow)->SetPadding(FMargin(2,0,0,0));
    auto* Size=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("StatusSize"));
    Size->SetWidthOverride(Width);Size->SetHeightOverride(Height);Size->SetContent(Root);Tree->RootWidget=Size;
    UICCharacterStatusWidget::BuildSkillCooldownOverlay(Tree);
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
    Icon->SetBrushFromMaterial(LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Materials/M_IC_HUDItemSilhouette.M_IC_HUDItemSilhouette")));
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
