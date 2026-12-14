// 화면들이 함께 쓰는 색상과 스타일을 관리합니다.
// 가방, 대화, 설정 등에 같은 시각 규칙을 적용하는 데 쓰입니다.

#include "UI/Framework/ICUITheme.h"
#include "UI/CharacterCreate/ICCharacterCreateWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/PanelWidget.h"
#include "Engine/Texture2D.h"

namespace
{
// w_menu_item_template uses this flat panel for both normal and selected rows.
FSlateBrush MorpheusBrush(FLinearColor Color)
{
    FSlateBrush Brush;
    Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/SampleUI/MorpheusGUI/textures/Panels/t_BasicPanel.t_BasicPanel")));
    Brush.DrawAs=ESlateBrushDrawType::Image;Brush.ImageSize=FVector2D(32,32);Brush.TintColor=Color;
    return Brush;
}
void Visit(UWidget* Widget,TFunctionRef<void(UWidget*)> Action)
{
    if(!Widget)return;
    if(auto* User=Cast<UUserWidget>(Widget))
    {
        // Menu styling must never enter the Firefight HUD or its sample widgets.
        if(User->GetClass()->GetPathName().Contains(TEXT("/SampleUI/FirefightUI/")))return;
        Action(Widget);if(User->WidgetTree)Visit(User->WidgetTree->RootWidget,Action);
    }
    else {Action(Widget);if(auto* Panel=Cast<UPanelWidget>(Widget))for(auto* Child:Panel->GetAllChildren())Visit(Child,Action);}
}
TMap<TWeakObjectPtr<UButton>,bool> FocusedButtons;
TMap<TWeakObjectPtr<UButton>,FButtonStyle> AuthoredStyles;
}
namespace ICUITheme
{
FSlateBrush PanelBrush(){return MorpheusBrush(FLinearColor::White);}
FSlateBrush MenuPaperBrush()
{
    FSlateBrush Brush;
    Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorAchievements.T_IC_WatercolorAchievements")));
    Brush.DrawAs = ESlateBrushDrawType::Image;
    return Brush;
}
FSlateBrush WatercolorWash(bool bDeep)
{
    FSlateBrush Brush;
    Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr, bDeep
        ? TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Growth/T_IC_GrowthBookWashSelected.T_IC_GrowthBookWashSelected")
        : TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Growth/T_IC_GrowthBookWash.T_IC_GrowthBookWash")));
    Brush.DrawAs = ESlateBrushDrawType::Image;
    Brush.ImageSize = FVector2D(1.,1.);
    Brush.SetUVRegion(FBox2f(FVector2f(0.f,.19f), FVector2f(1.f,.79f)));
    return Brush;
}

FButtonStyle WashButtonStyle(bool bPrimary)
{
    FButtonStyle Style;
    Style.Normal = WatercolorWash(bPrimary);
    Style.Hovered = WatercolorWash(true);
    Style.Hovered.TintColor = FLinearColor(.94f,.87f,1.f);
    Style.Pressed = Style.Hovered;
    Style.Pressed.TintColor = FLinearColor(.82f,.69f,.93f);
    Style.Disabled = WatercolorWash();
    Style.Disabled.TintColor = FLinearColor(1.f,1.f,1.f,.48f);
    Style.SetNormalPadding(FMargin(8,5)).SetPressedPadding(FMargin(8,6,8,4));
    return Style;
}

void PaintWashButton(UButton& Button, bool bPrimary)
{
    Button.SetStyle(WashButtonStyle(bPrimary));
    Button.SetBackgroundColor(FLinearColor::White);
    AuthoredStyles.Remove(&Button);
}

void PaintWatercolorButton(UButton& Button, bool bPrimary)
{
    auto* Paint = LoadObject<UTexture2D>(nullptr, TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorButton.T_IC_WatercolorButton"));
    if (!Paint) return;
    auto Style = Button.GetStyle();
    for (auto* Brush : {&Style.Normal, &Style.Hovered, &Style.Pressed, &Style.Disabled})
    {
        Brush->SetResourceObject(Paint);
        Brush->DrawAs = ESlateBrushDrawType::Image;
    }
    Style.Normal.TintColor = bPrimary ? FLinearColor(.77f, .67f, .90f) : FLinearColor(.97f, .92f, .99f);
    Style.Hovered.TintColor = FLinearColor(.76f, .63f, .92f);
    Style.Pressed.TintColor = FLinearColor(.62f, .52f, .79f);
    Style.Disabled.TintColor = FLinearColor(.78f, .75f, .82f, .48f);
    Style.SetNormalPadding(FMargin(8, 5)).SetPressedPadding(FMargin(8, 6, 8, 4));
    Button.SetStyle(Style);
    Button.SetBackgroundColor(FLinearColor::White);
    AuthoredStyles.Remove(&Button);
}
void SetSelected(UButton* Button,bool Selected)
{
    if(!Button)return;
    if(!AuthoredStyles.Contains(Button))AuthoredStyles.Add(Button,Button->GetStyle());
    auto Style=AuthoredStyles.FindChecked(Button);
    if(Selected)Style.Normal=Style.Hovered;
    Button->SetStyle(Style);
}
void Apply(UWidgetTree* Tree)
{
    if(!Tree)return;
    Visit(Tree->RootWidget,[](UWidget* Widget)
    {
        if(auto* Button=Cast<UButton>(Widget))
        {
            // The warp list supplies opaque button styles for readable destination and modal text.
            if(Button->GetName().StartsWith(TEXT("BTN_Warp"))||Button->GetFName()==TEXT("BTN_MapClose"))return;
            auto Style=Button->GetStyle();
            // Forest-letter palette: dark greens retain contrast with the existing
            // ivory captions, including selected and keyboard-focused states.
            Style.Normal=MorpheusBrush(FLinearColor(.075f,.12f,.075f,.72f));
            Style.Hovered=MorpheusBrush(FLinearColor(.24f,.31f,.16f,.94f));
            Style.Pressed=MorpheusBrush(FLinearColor(.35f,.32f,.16f,1.f));
            Style.Disabled=MorpheusBrush(FLinearColor(.07f,.08f,.06f,.38f));
            Button->SetStyle(Style);Button->SetBackgroundColor(FLinearColor::White);FocusedButtons.Remove(Button);
        }
        else if(auto* Border=Cast<UBorder>(Widget))
        {
            const FString Name=Border->GetName();
            const auto* Texture=Cast<UTexture2D>(Border->Background.GetResourceObject());
            const bool Firefight=Texture&&Texture->GetPathName().Contains(TEXT("/SampleUI/FirefightUI/"));
            if(Firefight||Name==TEXT("Card")||Name.Contains(TEXT("Frame"))||Name.Contains(TEXT("Panel"))||Name==TEXT("MenuCard"))
            {Border->SetBrush(PanelBrush());Border->SetBrushColor(FLinearColor(.025f,.055f,.025f,.96f));}
        }
    });
}
void UpdateFocus(UWidget* Root)
{
    const bool bCharacterCreation = IsValid(Root) && Root->IsA<UICCharacterCreateWidget>();
    Visit(Root,[bCharacterCreation](UWidget* Widget)
    {
        auto* Button=Cast<UButton>(Widget);if(!Button)return;
        // The quiz keeps native focus navigation and reserves its gold fill for hover.
        if (bCharacterCreation && Button->GetName().StartsWith(TEXT("BTN_Choice"))) return;
        const bool Focus=Button->HasKeyboardFocus()||Button->HasFocusedDescendants();
        const auto* Previous=FocusedButtons.Find(Button);
        if(!Previous&&!Focus)return;
        if(Previous&&*Previous==Focus)return;
        FocusedButtons.Add(Button,Focus);SetSelected(Button,Focus);
    });
    if(FocusedButtons.Num()>1024)for(auto It=FocusedButtons.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
    if(AuthoredStyles.Num()>1024)for(auto It=AuthoredStyles.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
}
}
