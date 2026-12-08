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
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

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

bool Status(UWidgetTree* Tree, bool Player, bool Alternate)
{
    // Preserve the runtime widget names and data bindings while authoring a
    // compact, transparent card with a full upper-body portrait.
    (void)Alternate;
    auto* Root=Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("StatusCanvas"));
    Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Tree->RootWidget=Root;
    const float Width=Player?445.f:330.f, Height=Player?194.f:100.f;
    const float PortraitWidth=Player?165.f:92.f, PortraitHeight=Player?184.f:94.f;
    const float RailX=Player?175.f:100.f, RailWidth=Player?265.f:225.f;
    auto* Backdrop=Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("StatusBackdrop"));
    Backdrop->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/HUD/T_IC_HUD_Status.T_IC_HUD_Status")));
    Backdrop->SetColorAndOpacity(FLinearColor(.78f,.82f,.94f));
    Backdrop->SetVisibility(ESlateVisibility::HitTestInvisible);
    Backdrop->SetRenderOpacity(.38f);
    auto* BackgroundSlot=At(Root,Backdrop,{RailX-8,Player?38.f:30.f},{RailWidth+14,Player?86.f:68.f});
    BackgroundSlot->SetZOrder(-10);
    auto* Portrait=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Portrait"));
    Portrait->SetVisibility(ESlateVisibility::Hidden);
    auto* PortraitBox=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("PortraitBox"));
    PortraitBox->SetWidthOverride(PortraitWidth);PortraitBox->SetHeightOverride(PortraitHeight);PortraitBox->SetContent(Portrait);
    At(Root,PortraitBox,{0,0},{PortraitWidth,PortraitHeight});
    auto* Name=Text(Tree,TEXT("TXT_Name"),Player?16:13);
    Name->SetText(FText::GetEmpty());Name->SetJustification(ETextJustify::Center);
    Name->SetVisibility(ESlateVisibility::Collapsed);
    At(Root,Name,{0,Player?170.f:78.f},{PortraitWidth,22});
    auto CreateBar=[&](FName Name,FVector2D Pos,FVector2D Size,FLinearColor Color)
    {
        auto* Value=Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),Name);
        FProgressBarStyle Style;
        Style.BackgroundImage.DrawAs=ESlateBrushDrawType::RoundedBox;
        Style.BackgroundImage.TintColor=FLinearColor(.12f,.16f,.29f,.55f);
        Style.BackgroundImage.OutlineSettings.CornerRadii=FVector4(5,5,5,5);
        Style.BackgroundImage.OutlineSettings.RoundingType=ESlateBrushRoundingType::FixedRadius;
        Style.FillImage.DrawAs=ESlateBrushDrawType::RoundedBox;
        Style.FillImage.TintColor=FLinearColor::White;
        Style.FillImage.OutlineSettings.CornerRadii=FVector4(5,5,5,5);
        Style.FillImage.OutlineSettings.RoundingType=ESlateBrushRoundingType::FixedRadius;
        Style.EnableFillAnimation=false;Value->SetWidgetStyle(Style);
        Value->SetFillColorAndOpacity(Color);Value->SetBorderPadding({0,0});Value->SetPercent(0.f);
        At(Root,Value,Pos,Size);return Value;
    };
    const float BarY=Player?100.f:52.f;
    CreateBar(TEXT("BAR_HP"),{RailX,BarY},{RailWidth,10},{.76f,.17f,.18f});
    const float SegmentWidth=(RailWidth-4.f)/3.f;
    for(int32 Index=0;Index<3;++Index)
        CreateBar(FName(*FString::Printf(TEXT("BAR_MP%d"),Index+1)),
            {RailX+Index*(SegmentWidth+2.f),BarY+15.f},{SegmentWidth,9},{.15f,.42f,.83f})->SetVisibility(ESlateVisibility::Collapsed);
    CreateBar(TEXT("BAR_MP"),{RailX,BarY+15.f},{RailWidth,9},{.15f,.42f,.83f});
    if(Player)CreateBar(TEXT("BAR_SP"),{RailX,BarY+29.f},{RailWidth,9},{.76f,.63f,.18f});
    auto* Prototype=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("StatusEffectPrototype"));
    Prototype->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/HUD/T_IC_HUD_Slot.T_IC_HUD_Slot")));
    Prototype->SetVisibility(ESlateVisibility::Collapsed);At(Root,Prototype,{0,0},{24,24});
    auto* EffectsPanel=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("StatusEffectsPanel"));
    EffectsPanel->SetBrushColor(FLinearColor(.12f,.14f,.3f,.25f));EffectsPanel->SetPadding(FMargin(2));
    auto* Effects=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("StatusEffects"));
    EffectsPanel->SetContent(Effects);
    auto* EffectsSlot=At(Root,EffectsPanel,{RailX,Player?60.f:14.f},{Player?140.f:108.f,32});EffectsSlot->SetZOrder(20);
    auto* Overflow=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("StatusOverflow"));
    Overflow->SetBrushColor(FLinearColor(.18f,.22f,.38f,.9f));Overflow->SetPadding(FMargin(2));Overflow->SetVisibility(ESlateVisibility::Collapsed);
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
    Frame->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/HUD/T_IC_HUD_Slot.T_IC_HUD_Slot")));
    Frame->SetColorAndOpacity(FLinearColor(.78f,.82f,.94f));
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
    auto* KeyBadge=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("QuickSlotKeyBadge"));
    KeyBadge->SetBrushColor(FLinearColor(.25f,.3f,.55f,.9f));KeyBadge->SetPadding(FMargin(1));
    auto* Key=Text(Tree,TEXT("TXT_SlotKey"),16);Key->SetText(FText::GetEmpty());Key->SetJustification(ETextJustify::Center);
    KeyBadge->SetContent(Key);auto* KeySlot=At(Root,KeyBadge,{64,18},{24,24});KeySlot->SetZOrder(3);
    return true;
}

bool QuickSlots(UWidgetTree* Tree)
{
    auto* Sample = Source();
    if (!Sample || !Sample->FindWidget(TEXT("CanvasPanel_94"))) return false;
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
