#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Save/ICSaveSlotWidget.h"
#include "UI/Gameplay/ICMovementCooldownWidget.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "UI/Framework/ICDisplayPolicy.h"
#include "UI/Settings/ICSettingsLayout.h"
#include "UI/Settings/ICUnstuckWidget.h"
#include "UI/Life/ICCraftingStationWidget.h"
#include "UI/Life/ICEnhancementWidget.h"
#include "UI/Life/ICLifeWidgets.h"
#include "UI/Life/ICStorageWidget.h"
#include "UI/Codex/ICPetActivitiesWidget.h"
#include "UI/Dialogue/ICStoryTextWidget.h"
#include "UI/Map/ICMapWidget.h"
#include "UI/Map/ICAtlasMapView.h"
#include "UI/Map/ICMapPlayerMarkerShape.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/SafeZone.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/Throbber.h"
#include "Components/CircularThrobber.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/InputKeySelector.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "Styling/CoreStyle.h"
#include "Engine/Font.h"
#include "UI/CharacterCreate/ICNameKeyButton.h"
#include "UI/CharacterCreate/ICCharacterCreateWidget.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"

namespace ICFrontendLayout
{
FSlateFontInfo Font(int32 Size, bool Bold)
{
    auto* Asset = LoadObject<UFont>(nullptr, TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_UI.FONT_IC_UI"));
    return Asset ? FSlateFontInfo(Asset, Size, Bold ? TEXT("Bold") : TEXT("Regular"))
                 : FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), Size);
}
FSlateFontInfo StoryFont(int32 Size, bool Bold)
{
    auto* Asset=LoadObject<UFont>(nullptr,TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_StoryPlex.FONT_IC_StoryPlex"));
    return Asset?FSlateFontInfo(Asset,Size,Bold?TEXT("Bold"):TEXT("Regular")):Font(Size,Bold);
}
FText Text(const TCHAR* Key)
{
    return FText::FromStringTable(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.ST_IC_UI"), Key);
}
static UTextBlock* Label(UWidgetTree* Tree, FName Name, const FText& Value, int32 Size = 20)
{
    auto* Widget = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Widget->SetText(Value);
    Widget->SetFont(Font(Size, Size >= 28));
    Widget->SetColorAndOpacity(FSlateColor(FLinearColor(.92f, .91f, .86f)));
    Widget->SetAutoWrapText(true);
    Widget->SetWrapTextAt(600.f);
    Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Widget;
}
static void Row(UVerticalBox* Box, UWidget* Widget, float Bottom = 14.f)
{
    auto* Slot = Box->AddChildToVerticalBox(Widget);
    Slot->SetPadding(FMargin(0, 0, 0, Bottom));
    Slot->SetHorizontalAlignment(HAlign_Fill);
}
static UButton* Button(UWidgetTree* Tree, FName Name, const TCHAR* Key,bool WithCaption=true,TSubclassOf<UButton> ButtonClass=UButton::StaticClass())
{
    auto* Widget = Tree->ConstructWidget<UButton>(ButtonClass, Name);
    FButtonStyle Style = Widget->GetStyle();
    auto Brush = [](FLinearColor Color) {
        FSlateBrush Result;
        Result.DrawAs = ESlateBrushDrawType::RoundedBox;
        Result.TintColor = Color;
        Result.OutlineSettings.CornerRadii = FVector4(7, 7, 7, 7);
        Result.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
        return Result;
    };
    Style.Normal = Brush(FLinearColor(.075f, .10f, .15f));
    Style.Hovered = Brush(FLinearColor(.20f, .25f, .32f));
    Style.Pressed = Brush(FLinearColor(.34f, .28f, .17f));
    Style.Disabled = Brush(FLinearColor(.055f, .065f, .085f));
    Style.NormalPadding = FMargin(20, 15);
    Style.PressedPadding = FMargin(20, 15);
    Widget->SetStyle(Style);
    if(WithCaption)Widget->AddChild(Label(Tree, FName(*(Name.ToString() + TEXT("_Text"))), Text(Key)));
    return Widget;
}
static UVerticalBox* Card(UWidgetTree* Tree, float Width = 680.f)
{
    auto* Background = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
    Background->SetBrushColor(FLinearColor(.018f, .026f, .045f, 1.f));
    Background->SetPadding(FMargin(24));
    Tree->RootWidget = Background;
    auto* Safe = Tree->ConstructWidget<USafeZone>(USafeZone::StaticClass(), TEXT("SafeZone"));
    Background->SetContent(Safe);
    auto* Scale = Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("FormScale"));
    Scale->SetStretch(EStretch::ScaleToFit);
    Scale->SetStretchDirection(EStretchDirection::DownOnly);
    Safe->SetContent(Scale);
    auto* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("FormWidth"));
    Size->SetWidthOverride(Width);
    Scale->SetContent(Size);
    auto* Panel = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Card"));
    Panel->SetBrushColor(FLinearColor(.035f, .048f, .075f));
    Panel->SetPadding(FMargin(40, 32));
    Size->SetContent(Panel);
    auto* Box = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Form"));
    Panel->SetContent(Box);
    return Box;
}
static void Fill(UOverlay* Parent, UWidget* Child)
{
    if (Child->IsA<UCanvasPanel>() || Child->IsA<UOverlay>())
        Child->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Slot = Parent->AddChildToOverlay(Child);
    Slot->SetHorizontalAlignment(HAlign_Fill);
    Slot->SetVerticalAlignment(VAlign_Fill);
}
static void Portraits(UWidgetTree* Tree,UVerticalBox* Box,const TCHAR* Prefix,float Width,float Height,float Gap=14)
{
    auto* Line=Tree->ConstructWidget<UHorizontalBox>();
    for(int32 I=0;I<4;++I)
    {
        auto* Size=Tree->ConstructWidget<USizeBox>();Size->SetWidthOverride(Width);Size->SetHeightOverride(Height);
        auto* Frame=Tree->ConstructWidget<UBorder>();Frame->SetBrushColor(FLinearColor(.08f,.10f,.14f));Frame->SetPadding(FMargin(0));Size->SetContent(Frame);
        auto* Overlay=Tree->ConstructWidget<UOverlay>();Frame->SetContent(Overlay);
        auto* Empty=Label(Tree,FName(*FString::Printf(TEXT("%s%d_Empty"),Prefix,I)),Text(TEXT("Save_EmptyPortrait")),20);
        auto* EmptySlot=Overlay->AddChildToOverlay(Empty);EmptySlot->SetHorizontalAlignment(HAlign_Center);EmptySlot->SetVerticalAlignment(VAlign_Center);
        auto* Image=Tree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*FString::Printf(TEXT("%s%d"),Prefix,I)));
        Image->SetVisibility(ESlateVisibility::Hidden);
        auto* ImageSlot=Overlay->AddChildToOverlay(Image);ImageSlot->SetHorizontalAlignment(HAlign_Fill);ImageSlot->SetVerticalAlignment(VAlign_Fill);
        Line->AddChildToHorizontalBox(Size)->SetPadding(FMargin(0,0,10,0));
    }
    Row(Box,Line,Gap);
}
static UVerticalBox* SavePanel(UWidgetTree* Tree,float Width,float Height,bool Modal)
{
    auto* Root=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("SaveBackground"));
    Root->SetBrushColor(Modal?FLinearColor(.10f,.11f,.14f,.92f):FLinearColor(.27f,.28f,.31f,1.f));Root->SetPadding(FMargin(32));
    Tree->RootWidget=Root;
    auto* Layers=Tree->ConstructWidget<UOverlay>();Root->SetContent(Layers);
    // A future photograph can be assigned to this slot without modifying save data.
    auto* Scenery=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_SaveScenery"));
    Scenery->SetVisibility(ESlateVisibility::Collapsed);Fill(Layers,Scenery);
    auto* Safe=Tree->ConstructWidget<USafeZone>();Fill(Layers,Safe);
    auto* Scale=Tree->ConstructWidget<UScaleBox>();Scale->SetStretch(EStretch::ScaleToFit);Scale->SetStretchDirection(EStretchDirection::DownOnly);Safe->SetContent(Scale);
    auto* Size=Tree->ConstructWidget<USizeBox>();Size->SetWidthOverride(Width);Size->SetHeightOverride(Height);Scale->SetContent(Size);
    auto* Card=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("SaveWatercolorPanel"));
    if(auto* Paper=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorPanel.T_IC_WatercolorPanel")))
    {FSlateBrush Brush;Brush.SetResourceObject(Paper);Brush.DrawAs=ESlateBrushDrawType::Image;Card->SetBrush(Brush);}
    Card->SetBrushColor(FLinearColor(.36f,.40f,.56f,.96f));Card->SetPadding(FMargin(32));Size->SetContent(Card);
    auto* Box=Tree->ConstructWidget<UVerticalBox>();Card->SetContent(Box);return Box;
}
static void SaveActions(UWidgetTree* Tree,UVerticalBox* Box,const TArray<TPair<FName,const TCHAR*>>& Actions,FName Name=NAME_None)
{
    auto* Bar=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),Name);
    for(const auto& Action:Actions)
    {
        auto* ActionButton=Button(Tree,Action.Key,Action.Value);
        if(auto* Ribbon=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorButton.T_IC_WatercolorButton")))
        {
            auto Style=ActionButton->GetStyle();FSlateBrush Brush;Brush.SetResourceObject(Ribbon);Brush.DrawAs=ESlateBrushDrawType::Image;
            Style.Normal=Style.Hovered=Style.Pressed=Style.Disabled=Brush;
            Style.Hovered.TintColor=FLinearColor(1.f,.88f,.72f,1.f);Style.Pressed.TintColor=FLinearColor(.80f,.78f,.90f,1.f);
            Style.Disabled.TintColor=FLinearColor(.5f,.5f,.5f,.5f);ActionButton->SetStyle(Style);
            if(auto* Caption=Cast<UTextBlock>(ActionButton->GetContent()))Caption->SetColorAndOpacity(FLinearColor(.10f,.13f,.26f));
        }
        auto* Slot=Bar->AddChildToHorizontalBox(ActionButton);
        Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Slot->SetPadding(FMargin(0,0,12,0));
    }
    Row(Box,Bar,0);
}
static void BuildSave(UWidgetTree* Tree,FName Kind)
{
    if(Kind==TEXT("SaveSlot"))
    {
        auto* Size=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("SlotSize"));Size->SetHeightOverride(220);Tree->RootWidget=Size;
        auto* Pick=Button(Tree,TEXT("IC_SaveSlot_Button"),TEXT("Save_EmptySlot"),false,UICSaveRowButton::StaticClass());Size->SetContent(Pick);
        auto* Line=Tree->ConstructWidget<UVerticalBox>();
        auto* Content=Cast<UButtonSlot>(Pick->SetContent(Line));Content->SetHorizontalAlignment(HAlign_Fill);Content->SetVerticalAlignment(VAlign_Fill);Content->SetPadding(FMargin(10));
        auto* Preview=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("SaveSlotPreview"));
        Preview->SetBrushColor(FLinearColor(.10f,.12f,.10f,1.f));
        auto* PreviewSlot=Line->AddChildToVerticalBox(Preview);PreviewSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));PreviewSlot->SetPadding(FMargin(0,0,0,8));
        auto* Summary=Label(Tree,TEXT("IC_SaveSlot_Label"),Text(TEXT("Save_EmptySlot")),18);
        Summary->SetAutoWrapText(false);Summary->SetWrapTextAt(0);Summary->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
        Line->AddChildToVerticalBox(Summary)->SetPadding(FMargin(0,0,0,6));
        auto* Faces=Tree->ConstructWidget<UVerticalBox>();Line->AddChildToVerticalBox(Faces);
        Portraits(Tree,Faces,TEXT("IC_SaveSlot_Party"),32,40,0);
        return;
    }
    if(Kind==TEXT("SaveConfirm"))
    {
        auto* Box=SavePanel(Tree,1000,600,true);
        Row(Box,Label(Tree,TEXT("SaveConfirmTitle"),Text(TEXT("Save_Confirm")),36),20);
        auto* Scroll=Tree->ConstructWidget<UScrollBox>();
        auto* Summary=Label(Tree,TEXT("IC_LoadConfirm_Summary"),FText::GetEmpty(),22);Summary->SetWrapTextAt(890);Scroll->AddChild(Summary);
        auto* SummarySlot=Box->AddChildToVerticalBox(Scroll);SummarySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));SummarySlot->SetPadding(FMargin(0,0,20,0));
        SaveActions(Tree,Box,{{TEXT("IC_LoadConfirm_Confirm"),TEXT("Save_Confirm")},{TEXT("IC_LoadConfirm_Cancel"),TEXT("Save_Cancel")}});
        return;
    }
    auto* Box=SavePanel(Tree,1560,760,false);
    Row(Box,Label(Tree,TEXT("IC_SaveLoad_Title"),Text(TEXT("Save")),36),14);
    auto* Caption=Label(Tree,TEXT("SaveListCaption"),NSLOCTEXT("ICSaveUI","Columns","저장 위치 · 플레이어 · 지역 · 플레이 시간 · 저장 시각"),16);
    Caption->SetColorAndOpacity(FLinearColor(.48f,.69f,.77f));Row(Box,Caption,20);
    auto* Scroll=Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("IC_SaveLoad_Scroll"));
    Scroll->SetScrollbarThickness(FVector2D(3,3));
    auto* MainSlot=Box->AddChildToVerticalBox(Scroll);MainSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));MainSlot->SetPadding(FMargin(0,0,0,14));
    auto* SlotList=Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("IC_SaveLoad_SlotList"));
    Scroll->AddChild(SlotList);
    auto* Carousel=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("IC_SaveLoad_Carousel"));
    SlotList->AddChildToVerticalBox(Carousel)->SetHorizontalAlignment(HAlign_Fill);
    // Existing save metadata, not a generated or inferred map preview.
    auto* Detail=Label(Tree,TEXT("IC_SaveLoad_Detail"),FText::GetEmpty(),18);
    Detail->SetWrapTextAt(1400);Row(Box,Detail,10);
    auto* Notice=Label(Tree,TEXT("IC_SaveLoad_Notice"),FText::GetEmpty(),16);Notice->SetWrapTextAt(1450);Row(Box,Notice,12);
    auto* Help=Label(Tree,TEXT("SaveHelp"),NSLOCTEXT("ICSaveUI","VerticalControls","W/S · ↑/↓  선택     F/G  확인     Delete  삭제     ESC  뒤로"),16);
    Help->SetColorAndOpacity(FLinearColor(.48f,.76f,.84f));Row(Box,Help,0);
    SaveActions(Tree,Box,{{TEXT("IC_SaveLoad_Save"),TEXT("Save")},{TEXT("IC_SaveLoad_Load"),TEXT("Load")},
        {TEXT("IC_SaveLoad_Delete"),TEXT("Delete")},{TEXT("IC_SaveLoad_Close"),TEXT("Close")}},TEXT("SaveActionBar"));

}
void Build(UWidgetTree* Tree, FName Kind)
{
    if(Kind==TEXT("Crosshair"))
    {
        auto* Canvas=Tree->ConstructWidget<UCanvasPanel>();Tree->RootWidget=Canvas;
        for(const FVector2D Axis:{FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1)})
        for(int32 Layer=0;Layer<2;++Layer)
        {
            auto* Bar=Tree->ConstructWidget<UBorder>();Bar->SetBrushColor(Layer?FLinearColor(1,1,1,.9f):FLinearColor(0,0,0,.85f));
            auto* S=Canvas->AddChildToCanvas(Bar);S->SetAnchors(FAnchors(.5,.5));S->SetAlignment({.5,.5});S->SetPosition(Axis*6);
            S->SetSize(Axis.X?FVector2D(6,Layer?1:3):FVector2D(Layer?1:3,6));
        }
        return;
    }
    if(Kind==TEXT("MapPlayerMarker"))
    {
        Tree->RootWidget=Tree->ConstructWidget<UICMapPlayerMarkerShape>(UICMapPlayerMarkerShape::StaticClass(),TEXT("PlayerDirectionMarker"));
        return;
    }
    if(Kind==TEXT("MapActorMarker"))
    {
        auto* Root=Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(),TEXT("ActorMarkerLayout"));
        Tree->RootWidget=Root;
        const FName Names[]={TEXT("BuildingMarker"),TEXT("NPCMarker"),TEXT("MonsterMarker")};
        const TCHAR* Glyphs[]={TEXT("■"),TEXT("●"),TEXT("◆")};
        const FLinearColor Colors[]={{1.f,.7f,.18f},{.2f,.85f,1.f},{1.f,.2f,.18f}};
        for(int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
        {
            auto* Marker=Label(Tree,Names[Index],FText::AsCultureInvariant(Glyphs[Index]),15);
            Marker->SetFont(Font(15,true));
            Marker->SetAutoWrapText(false);
            Marker->SetJustification(ETextJustify::Center);
            Marker->SetColorAndOpacity(Colors[Index]);
            Marker->SetShadowColorAndOpacity(FLinearColor::Black);
            Marker->SetShadowOffset({1,1});
            Marker->SetVisibility(ESlateVisibility::Collapsed);
            Fill(Root,Marker);
        }
        return;
    }
    if(Kind==TEXT("MasteryRow"))
    {
        auto* Root=Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("MasteryRowLayout"));
        Tree->RootWidget=Root;
        auto* Name=Label(Tree,TEXT("MasteryName"),FText::GetEmpty(),20);
        Row(Root,Name,5);
        auto* Bar=Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),TEXT("MasteryProgress"));
        Bar->SetFillColorAndOpacity(FLinearColor(.24f,.75f,.62f));
        Row(Root,Bar,5);
        auto* Detail=Label(Tree,TEXT("MasteryDetail"),FText::GetEmpty(),15);
        Detail->SetColorAndOpacity(FLinearColor(.75f,.79f,.67f));
        Row(Root,Detail,0);
        return;
    }
    if(Kind==TEXT("MapPortalMarker"))
    {
        auto* Size=Tree->ConstructWidget<USizeBox>();Size->SetWidthOverride(220);Size->SetHeightOverride(30);Tree->RootWidget=Size;
        auto* Canvas=Tree->ConstructWidget<UCanvasPanel>();Size->SetContent(Canvas);
        const TCHAR* Names[]={TEXT("PortalUnlocked"),TEXT("PortalLocked"),TEXT("PortalSelected")};
        const FLinearColor Colors[]={FLinearColor(.25f,.85f,1),FLinearColor(.4f,.4f,.45f),FLinearColor(1,.8f,.25f)};
        for(int32 I=0;I<3;++I){auto* Marker=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),Names[I]);Marker->SetBrushColor(Colors[I]);auto* S=Canvas->AddChildToCanvas(Marker);S->SetAlignment({.5,.5});S->SetSize({22,22});}
        auto* Text=Label(Tree,TEXT("TXT_Label"),FText::GetEmpty(),20);auto* S=Canvas->AddChildToCanvas(Text);S->SetPosition({17,-14});S->SetSize({200,30});return;
    }
    if(Kind==TEXT("LoadingMovie"))
    {
        auto* Black=Tree->ConstructWidget<UBorder>();Black->SetBrushColor(FLinearColor::Black);Tree->RootWidget=Black;
        auto* Body=Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("MovieBody"));Black->SetContent(Body);Black->SetHorizontalAlignment(HAlign_Center);Black->SetVerticalAlignment(VAlign_Center);
        Row(Body,Label(Tree,TEXT("TXT_Title"),Text(TEXT("Title")),36),28);
        auto* Spinner=Tree->ConstructWidget<UCircularThrobber>(UCircularThrobber::StaticClass(),TEXT("LoadingSpinner"));
        Body->AddChildToVerticalBox(Spinner)->SetHorizontalAlignment(HAlign_Center);
        auto* Status=Label(Tree,TEXT("TXT_Loading"),Text(TEXT("Loading")),20);Status->SetJustification(ETextJustify::Center);
        Row(Body,Status,0);return;
    }
    if(Kind==TEXT("ActionRow"))
    {
        auto* Pick=Button(Tree,TEXT("BTN_Select"),TEXT("Save_Confirm"),false);Tree->RootWidget=Pick;
        auto* Text=Label(Tree,TEXT("TXT_Label"),FText::GetEmpty(),18);Text->SetWrapTextAt(0);
        auto* S=Cast<UButtonSlot>(Pick->SetContent(Text));S->SetPadding(FMargin(14,9));S->SetHorizontalAlignment(HAlign_Fill);return;
    }
    if(Kind==TEXT("TextLine")){Tree->RootWidget=Label(Tree,TEXT("TXT_Label"),FText::GetEmpty(),18);return;}
    if(Kind==TEXT("KeyBindingRow"))
    {
        auto* Frame=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("Frame"));Frame->SetPadding(FMargin(22,16));Frame->SetBrushColor(FLinearColor(.80f,.82f,.91f,.88f));Tree->RootWidget=Frame;
        auto* Line=Tree->ConstructWidget<UHorizontalBox>();Frame->SetContent(Line);
        auto* Caption=Label(Tree,TEXT("TXT_Label"),FText::GetEmpty(),18);Caption->SetColorAndOpacity(FLinearColor(.16f,.20f,.36f));
        Line->AddChildToHorizontalBox(Caption)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        auto* Width=Tree->ConstructWidget<USizeBox>();Width->SetWidthOverride(280);Width->SetHeightOverride(38);Line->AddChildToHorizontalBox(Width);
        auto* Selector=Tree->ConstructWidget<UInputKeySelector>(UInputKeySelector::StaticClass(),TEXT("SEL_Key"));Selector->SetAllowModifierKeys(false);Selector->SetAllowGamepadKeys(false);Selector->SetEscapeKeys({EKeys::Escape});
        auto Style=Selector->GetTextStyle();Style.SetFont(Font(17));Selector->SetTextStyle(Style);Selector->SetKeySelectionText(NSLOCTEXT("ICSettings","PressKey","새 키를 누르세요…"));Width->SetContent(Selector);return;
    }
    if(Kind==TEXT("StatusEffect"))
    {
        auto* Frame=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("Frame"));Frame->SetPadding(FMargin(2));Tree->RootWidget=Frame;
        auto* Layer=Tree->ConstructWidget<UOverlay>();Frame->SetContent(Layer);
        auto* Size=Tree->ConstructWidget<USizeBox>();Size->SetWidthOverride(24);Size->SetHeightOverride(24);Layer->AddChildToOverlay(Size);
        auto* Icon=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Icon"));Size->SetContent(Icon);
        auto* Count=Label(Tree,TEXT("TXT_Count"),FText::GetEmpty(),10);Count->SetFont(StoryFont(10,true));Count->SetShadowColorAndOpacity(FLinearColor::Black);Count->SetShadowOffset({1,1});auto* S=Layer->AddChildToOverlay(Count);S->SetHorizontalAlignment(HAlign_Right);S->SetVerticalAlignment(VAlign_Bottom);return;
    }
    if(Kind==TEXT("QuestReward"))
    {
        auto* Frame=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("Frame"));Frame->SetPadding(FMargin(12,8));Tree->RootWidget=Frame;
        auto* Line=Tree->ConstructWidget<UHorizontalBox>();Frame->SetContent(Line);
        auto* Size=Tree->ConstructWidget<USizeBox>();Size->SetWidthOverride(36);Size->SetHeightOverride(36);auto* S=Line->AddChildToHorizontalBox(Size);S->SetPadding(FMargin(0,0,12,0));S->SetVerticalAlignment(VAlign_Center);
        auto* Layer=Tree->ConstructWidget<UOverlay>();Size->SetContent(Layer);Fill(Layer,Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Icon")));
        auto* Badge=Label(Tree,TEXT("TXT_Badge"),FText::GetEmpty(),16);auto* BS=Layer->AddChildToOverlay(Badge);BS->SetHorizontalAlignment(HAlign_Center);BS->SetVerticalAlignment(VAlign_Center);
        auto* Text=Label(Tree,TEXT("TXT_Label"),FText::GetEmpty(),17);auto* TS=Line->AddChildToHorizontalBox(Text);TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));TS->SetVerticalAlignment(VAlign_Center);return;
    }
    if(Kind==TEXT("Prologue"))
    {
        auto* Black=Tree->ConstructWidget<UBorder>();Black->SetBrushColor(FLinearColor::Black);Black->SetPadding(FMargin(0));Tree->RootWidget=Black;
        auto* Canvas=Tree->ConstructWidget<UCanvasPanel>();Black->SetContent(Canvas);
        auto Place=[&](UWidget* W,FVector2D Anchor,FVector2D Size)
        {auto* S=Canvas->AddChildToCanvas(W);S->SetAnchors(FAnchors(Anchor.X,Anchor.Y));S->SetAlignment(FVector2D(.5,.5));if(Size.IsZero())S->SetAutoSize(true);else S->SetSize(Size);};
        auto* Text=Label(Tree,TEXT("LineText"),FText::GetEmpty(),27);Text->SetJustification(ETextJustify::Center);Text->SetAutoWrapText(false);Place(Text,{.5,.5},{});
        auto* Prompt=Label(Tree,TEXT("Prompt"),FText::GetEmpty(),16);Prompt->SetAutoWrapText(false);Prompt->SetWrapTextAt(0);Place(Prompt,{.5,.72},{});
        auto* Skip=Label(Tree,TEXT("SkipPrompt"),FText::GetEmpty(),16);Skip->SetAutoWrapText(false);Skip->SetWrapTextAt(0);Place(Skip,{.5,.91},{});
        auto* Arc=Tree->ConstructWidget<UICRadialCooldownBar>(UICRadialCooldownBar::StaticClass(),TEXT("SkipGauge"));Arc->StartAngleDegrees=-90;Arc->SweepAngleDegrees=180;Arc->Thickness=5;Arc->FillColor=FLinearColor(.44,.83,.9);Arc->Progress=0;Place(Arc,{.5,.86},{76,76});
        return;
    }
    if(Kind==TEXT("PetActivities")){UICPetActivitiesWidget::BuildLayout(Tree);return;}
    if(Kind==TEXT("StoryText")){UICStoryTextWidget::BuildLayout(Tree);return;}
    if(Kind==TEXT("SleepSummary")){UICSleepSummaryWidget::BuildLayout(Tree);return;}
    if(Kind==TEXT("CraftingStation")){UICCraftingStationWidget::BuildLayout(Tree);return;}
    if(Kind==TEXT("CookingStation")){UICCraftingStationWidget::BuildLayout(Tree,Kind);return;}
    if(Kind==TEXT("WatercolorRecipeChoice")){UICRecipeChoiceButton::BuildLayout(Tree);return;}
    if(Kind==TEXT("SmokeStation")||Kind==TEXT("FermentStation")||Kind==TEXT("DryStation"))
    {UICCraftingStationWidget::BuildLayout(Tree,Kind);return;}
    if(Kind==TEXT("Enhancement")){UICEnhancementWidget::BuildLayout(Tree);return;}
    if(Kind==TEXT("Shop")){UICShopWidget::BuildLayout(Tree);return;}
    if(Kind==TEXT("Storage")){UICStorageWidget::BuildLayout(Tree);return;}
    if(Kind==TEXT("Map")||Kind==TEXT("Minimap")){UICMapWidget::BuildLayout(Tree,Kind==TEXT("Minimap"));return;}
    if(Kind==TEXT("AtlasMapView")){UICAtlasMapView::BuildLayout(Tree);return;}
    if(Kind==TEXT("StorageTransferPopup")){UICStorageTransferPopup::BuildLayout(Tree);return;}
    if(Kind==TEXT("SeedPicker")){UICSeedPickerWidget::BuildLayout(Tree);return;}
    if(Kind==TEXT("SleepFade")){UICSleepFadeWidget::BuildLayout(Tree);return;}
    if(Kind==TEXT("Unstuck")){UICUnstuckWidget::BuildLayout(Tree);return;}
    if (!Tree || Tree->RootWidget)
        return;
    if (ICGameplayLayout::Build(Tree, Kind))
        return;
    if(Kind==TEXT("SaveLoad")||Kind==TEXT("SaveConfirm")||Kind==TEXT("SaveSlot"))
    {
        BuildSave(Tree,Kind);return;
    }
    if(Kind==TEXT("Settings"))
    {
        ICSettingsLayout::Build(Tree);
        return;
    }
    if(Kind==TEXT("Death"))
    {
        auto* Background=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("DeathBackground"));
        Background->SetBrushColor(FLinearColor(.18f,.20f,.28f,.96f));Background->SetPadding(FMargin(0));Tree->RootWidget=Background;
        auto* Canvas=Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("DeathCanvas"));Background->SetContent(Canvas);
        auto* Width=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("DeathContent"));Width->SetWidthOverride(1000);Width->SetHeightOverride(410);
        auto* Placement=Canvas->AddChildToCanvas(Width);Placement->SetAnchors(FAnchors(.5f,.5f));Placement->SetAlignment({.5f,.5f});Placement->SetAutoSize(true);
        auto* Panel=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("DeathWatercolorPanel"));
        if(auto* Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorDeath.T_IC_WatercolorDeath")))
        {FSlateBrush Brush;Brush.SetResourceObject(Texture);Brush.DrawAs=ESlateBrushDrawType::Image;Panel->SetBrush(Brush);}
        Panel->SetPadding(FMargin(100,95,100,70));Width->SetContent(Panel);
        auto* Content=Tree->ConstructWidget<UVerticalBox>();Panel->SetContent(Content);
        auto* Title=Label(Tree,TEXT("TXT_Death"),NSLOCTEXT("ICDeath","Title","사망하였습니다."),46);
        Title->SetJustification(ETextJustify::Center);Title->SetColorAndOpacity(FLinearColor::White);Row(Content,Title,54);
        const TCHAR* Keys[]={TEXT("Load"),TEXT("ToTitle"),TEXT("Quit")};
        const TCHAR* Names[]={TEXT("BTN_Load"),TEXT("BTN_MainMenu"),TEXT("BTN_Quit")};
        const FText Labels[]={NSLOCTEXT("ICDeath","Load","불러오기"),NSLOCTEXT("ICDeath","MainMenu","메인메뉴"),NSLOCTEXT("ICDeath","Quit","그만하기")};
        auto* Actions=Tree->ConstructWidget<UHorizontalBox>();Row(Content,Actions,0);
        for(int32 Index=0;Index<3;++Index)
        {
            auto* Action=Button(Tree,Names[Index],Keys[Index]);
            auto* Caption=CastChecked<UTextBlock>(Action->GetContent());Caption->SetText(Labels[Index]);Caption->SetJustification(ETextJustify::Center);Caption->SetFont(Font(24));
            auto Style=Action->GetStyle();
            if(auto* Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorButton.T_IC_WatercolorButton")))
            {for(auto* Brush:{&Style.Normal,&Style.Hovered,&Style.Pressed}){Brush->SetResourceObject(Texture);Brush->DrawAs=ESlateBrushDrawType::Image;Brush->TintColor=FLinearColor::White;}Action->SetStyle(Style);}
            Caption->SetColorAndOpacity(FLinearColor(.14f,.18f,.30f));
            auto* Height=Tree->ConstructWidget<USizeBox>();Height->SetHeightOverride(68);Height->SetContent(Action);auto* Slot=Actions->AddChildToHorizontalBox(Height);Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Slot->SetPadding(FMargin(8,0));
        }
        return;
    }
    if (Kind == TEXT("Root"))
    {
        auto* Root = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
        Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        auto* Scale = Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("IC_DesignScale"));
        Scale->SetStretch(EStretch::ScaleToFit);
        Scale->SetStretchDirection(EStretchDirection::Both);
        auto* Design = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("IC_DesignSize"));
        Design->SetWidthOverride(ICDisplayPolicy::DesignWidth);Design->SetHeightOverride(ICDisplayPolicy::DesignHeight);
        Design->SetContent(Root);
        auto* DesignSlot=Cast<UScaleBoxSlot>(Scale->SetContent(Design));
        DesignSlot->SetHorizontalAlignment(HAlign_Center);DesignSlot->SetVerticalAlignment(VAlign_Center);
        Tree->RootWidget=Scale;
        Fill(Root, Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Layer_HUD")));
        Fill(Root, Tree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(),
                                                                        TEXT("Layer_Screen")));
        Fill(Root, Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Layer_Legacy")));
        Fill(Root, Tree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(),
                                                                        TEXT("Layer_Modal")));
        Fill(Root, Tree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(),
                                                                        TEXT("Layer_Loading")));
        auto* InputLayer = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("IC_InputHintLayer"));
        Fill(Root, InputLayer);
        InputLayer->SetVisibility(ESlateVisibility::Collapsed);
        auto* Frame = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InputNavigationFrame"));
        Frame->SetBrushColor(FLinearColor(.025f, .065f, .045f, .94f));
        Frame->SetPadding(FMargin(16, 8));
        auto* HintSlot = InputLayer->AddChildToCanvas(Frame);
        HintSlot->SetAnchors(FAnchors(.5f, 1));
        HintSlot->SetAlignment({.5f, 1});
        HintSlot->SetPosition({0, -12});
        HintSlot->SetSize({1450, 42});
        auto* Hint = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TXT_InputNavigation"));
        Hint->SetFont(Font(16));
        Hint->SetColorAndOpacity(FLinearColor(.88f, .89f, .79f));
        Hint->SetJustification(ETextJustify::Center);
        Frame->SetContent(Hint);
        return;
    }
    if (Kind == TEXT("Mainmenu"))
    {
        // The landscape and interactive controls are separate assets so the scene can be replaced later.
        auto* Scale=Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(),TEXT("TitleScale"));
        Scale->SetStretch(EStretch::ScaleToFit);Scale->SetStretchDirection(EStretchDirection::Both);
        auto* Design=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("TitleDesign"));
        Design->SetWidthOverride(1920.f);Design->SetHeightOverride(1080.f);Scale->SetContent(Design);Tree->RootWidget=Scale;
        auto* Canvas=Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("TitleCanvas"));
        Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);Canvas->SetClipping(EWidgetClipping::ClipToBounds);Design->SetContent(Canvas);
        const auto Place=[Canvas](UWidget* Widget,FAnchors Anchors,FVector2D Alignment,FVector2D Position,FVector2D Extent)
        {
            auto* Placement=Canvas->AddChildToCanvas(Widget);Placement->SetAnchors(Anchors);Placement->SetAlignment(Alignment);
            Placement->SetPosition(Position);Placement->SetSize(Extent);return Placement;
        };
        auto* Background=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("TitleBackground"));
        Background->SetBrushColor(FLinearColor(.27f,.28f,.31f,1.f));Background->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* BackgroundSlot=Canvas->AddChildToCanvas(Background);BackgroundSlot->SetAnchors(FAnchors(0,0,1,1));BackgroundSlot->SetOffsets(FMargin(0));
        auto* Scene=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_TitleScenery"));
        auto* TitleScene=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_TitleScenery.T_IC_TitleScenery"));
        Scene->SetBrushFromTexture(TitleScene);Scene->SetColorAndOpacity(FLinearColor(.78f,.82f,.94f));Scene->SetVisibility(TitleScene?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
        auto* SceneSlot=Canvas->AddChildToCanvas(Scene);SceneSlot->SetAnchors(FAnchors(0,0,1,1));SceneSlot->SetOffsets(FMargin(0));
        auto* Wash=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("TitleWash"));
        Wash->SetBrushColor(FLinearColor::Transparent);Wash->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* WashSlot=Canvas->AddChildToCanvas(Wash);WashSlot->SetAnchors(FAnchors(0,0,1,1));WashSlot->SetOffsets(FMargin(0));
        auto* Paper=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_TitlePaper"));
        Paper->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorPanel.T_IC_WatercolorPanel")));
        Paper->SetColorAndOpacity(FLinearColor::Transparent);Paper->SetVisibility(ESlateVisibility::Collapsed);
        Place(Paper,FAnchors(0,0),FVector2D::ZeroVector,{15,8},{690,1064});

        auto* LogoColumn=Tree->ConstructWidget<UVerticalBox>();
        auto* LogoSize=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("LogoSize"));
        LogoSize->SetWidthOverride(480.f);LogoSize->SetHeightOverride(145.f);
        auto* Logo=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_TitleLogo"));
        FSlateBrush LogoBrush;
        if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/M_IC_LogoTransparent.M_IC_LogoTransparent")))
            LogoBrush.SetResourceObject(Material);
        else LogoBrush.SetResourceObject(LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/T_IC_LogoReference.T_IC_LogoReference")));
        LogoBrush.DrawAs=ESlateBrushDrawType::Image;LogoBrush.SetUVRegion(FBox2D(FVector2D(.35f,.34f),FVector2D(.65f,.50f)));
        Logo->SetBrush(LogoBrush);Logo->SetVisibility(ESlateVisibility::HitTestInvisible);LogoSize->SetContent(Logo);Row(LogoColumn,LogoSize,0);
        auto* HiddenTitle=Label(Tree,TEXT("TXT_Title"),Text(TEXT("Title")),36);HiddenTitle->SetVisibility(ESlateVisibility::Collapsed);Row(LogoColumn,HiddenTitle,0);
        Place(LogoColumn,FAnchors(0,0),FVector2D::ZeroVector,{111,109},{480,155});
        auto* Notice=Label(Tree,TEXT("TXT_Subtitle"),FText::GetEmpty(),20);
        Notice->SetColorAndOpacity(FLinearColor(.96f,.96f,1.f));Notice->SetFont(StoryFont(20,true));Notice->SetShadowColorAndOpacity(FLinearColor(.02f,.03f,.10f,.9f));Notice->SetShadowOffset({1,1});Notice->SetAutoWrapText(true);
        Place(Notice,FAnchors(0,0),FVector2D::ZeroVector,{112,760},{520,80});

        auto* Ribbon=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_TitleRibbon.T_IC_TitleRibbon"));
        auto* BadgeTexture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_TitleBadge.T_IC_TitleBadge"));
        const auto AddAction=[Tree,&Place,Ribbon,BadgeTexture](FName Name,const TCHAR* Key,const TCHAR* IconName,FAnchors Anchors,FVector2D Alignment,FVector2D Position,FVector2D Extent,bool bCorner=false)
        {
            auto* Action=Button(Tree,Name,Key);auto Style=Action->GetStyle();
            if(!bCorner)
            {
                FSlateBrush Brush;Brush.SetResourceObject(Ribbon);Brush.DrawAs=ESlateBrushDrawType::Image;
                // The exported art has transparent top/bottom padding. Crop only that padding
                // so the selected ribbon fills the existing hit area without moving any button.
                Brush.SetUVRegion(FBox2D(FVector2D(0.f,.15f),FVector2D(1.f,.85f)));
                Style.Normal=Style.Hovered=Style.Pressed=Style.Disabled=Brush;if(Name!=TEXT("BTN_Continue"))Style.Normal.DrawAs=ESlateBrushDrawType::NoDrawType;Style.Disabled.DrawAs=ESlateBrushDrawType::NoDrawType;
                Style.Hovered.TintColor=FLinearColor::White;Style.Pressed.TintColor=FLinearColor(.88f,.83f,.92f,1.f);
            }
            else {for(auto* Brush:{&Style.Normal,&Style.Hovered,&Style.Pressed}){Brush->DrawAs=ESlateBrushDrawType::RoundedBox;Brush->OutlineSettings.CornerRadii=FVector4(28,28,28,28);Brush->OutlineSettings.RoundingType=ESlateBrushRoundingType::FixedRadius;Brush->OutlineSettings.Color=FLinearColor(.90f,.80f,.63f);Brush->OutlineSettings.Width=1.f;}Style.Normal.TintColor=FLinearColor(.14f,.18f,.34f,.90f);Style.Hovered.TintColor=FLinearColor(.25f,.30f,.49f,.96f);Style.Pressed.TintColor=FLinearColor(.13f,.17f,.32f,1.f);}
            Style.NormalPadding=Style.PressedPadding=FMargin(0);Action->SetStyle(Style);
            if(auto* Caption=Cast<UTextBlock>(Action->GetContent()))
            {
                Caption->SetColorAndOpacity(Name==TEXT("BTN_Continue")?FLinearColor(.025f,.04f,.11f):FLinearColor(.98f,.96f,.91f));Caption->SetFont(StoryFont(bCorner?20:24,true));Caption->SetJustification(bCorner?ETextJustify::Center:ETextJustify::Left);Caption->SetAutoWrapText(false);
                Caption->SetShadowColorAndOpacity(FLinearColor(.025f,.035f,.11f,.82f));Caption->SetShadowOffset({1,1});
                if(auto* ContentSlot=Cast<UButtonSlot>(Caption->Slot))
                {ContentSlot->SetHorizontalAlignment(HAlign_Fill);ContentSlot->SetVerticalAlignment(VAlign_Center);ContentSlot->SetPadding(FMargin(bCorner?44:88,6,12,6));}
            }
            Place(Action,Anchors,Alignment,Position,Extent);
            // Independent, non-interactive icon preserves the direct TextBlock button contract.
            const FVector2D Origin=Position-FVector2D(Alignment.X*Extent.X,Alignment.Y*Extent.Y);
            if(!bCorner&&BadgeTexture)
            {auto* Badge=Tree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*(Name.ToString()+TEXT("_Badge"))));Badge->SetBrushFromTexture(BadgeTexture);Badge->SetVisibility(ESlateVisibility::HitTestInvisible);Place(Badge,Anchors,FVector2D::ZeroVector,Origin+FVector2D(0,(Extent.Y-64.f)*.5f),{64,64});}
            auto* Icon=Tree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*(Name.ToString()+TEXT("_Icon"))));
            const FString IconPath=FString::Printf(TEXT("/Game/IsekaiClass/UI/SampleUI/MorpheusGUI/textures/Icons/512/%s.%s"),IconName,IconName);
            Icon->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,*IconPath));Icon->SetColorAndOpacity(FLinearColor(.98f,.96f,.90f));
            Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
            Place(Icon,Anchors,FVector2D::ZeroVector,Origin+FVector2D(bCorner?20.f:18.f,(Extent.Y-28.f)*.5f),{28,28});
        };
        for(float Y:{548.f,636.f,724.f}){auto* Rule=Tree->ConstructWidget<UBorder>();Rule->SetBrushColor(FLinearColor(.96f,.91f,.80f,.55f));Rule->SetVisibility(ESlateVisibility::HitTestInvisible);Place(Rule,FAnchors(0,0),FVector2D::ZeroVector,{134,Y},{400,1});}
        AddAction(TEXT("BTN_Continue"),TEXT("Continue"),TEXT("t_Play_512"),FAnchors(0,0),FVector2D::ZeroVector,{110,475},{440,76});
        AddAction(TEXT("BTN_Start"),TEXT("Start"),TEXT("t_Scroll_512"),FAnchors(0,0),FVector2D::ZeroVector,{110,563},{440,76});
        AddAction(TEXT("BTN_SaveList"),TEXT("Load"),TEXT("t_Chest_512"),FAnchors(0,0),FVector2D::ZeroVector,{110,651},{440,76});
        AddAction(TEXT("BTN_Settings"),TEXT("Settings"),TEXT("t_Settings_512"),FAnchors(1,0),{1,0},{-43,50},{170,56},true);
        AddAction(TEXT("BTN_Quit"),TEXT("Quit"),TEXT("t_ArrowCurvedLeft_512"),FAnchors(1,1),{1,1},{-43,-55},{170,56},true);
        return;
    }
    if(Kind==TEXT("Questions")) { UICCharacterCreateWidget::BuildLayout(Tree); return; }
    auto* Box = Card(Tree, 680.f);
    if (Kind == TEXT("Loading"))
    {
        if(auto* Background=Cast<UBorder>(Tree->FindWidget(TEXT("Background"))))Background->SetBrushColor(FLinearColor::Black);
        if(auto* Panel=Cast<UBorder>(Tree->FindWidget(TEXT("Card"))))Panel->SetBrushColor(FLinearColor::Black);
        Row(Box, Label(Tree, TEXT("TXT_Title"), Text(TEXT("Title")), 36), 28);
        auto* Spinner=Tree->ConstructWidget<UCircularThrobber>(UCircularThrobber::StaticClass(), TEXT("LoadingSpinner"));
        Box->AddChildToVerticalBox(Spinner)->SetHorizontalAlignment(HAlign_Center);
        auto* Status=Label(Tree, TEXT("TXT_Status"), Text(TEXT("Loading")), 22);
        Status->SetJustification(ETextJustify::Center);Row(Box, Status, 20);
        auto* Retry = Button(Tree, TEXT("BTN_Retry"), TEXT("Retry"));
        Retry->SetVisibility(ESlateVisibility::Collapsed);
        Row(Box, Retry);
        auto* Back = Button(Tree, TEXT("BTN_Title"), TEXT("ToTitle"));
        Back->SetVisibility(ESlateVisibility::Collapsed);
        Row(Box, Back, 0);
    }
}
}
