// 저널이나 퀘스트 기록에서 사용할 UI 표현을 정리합니다.
// 현재 목표와 상태를 읽기 쉬운 목록·문구로 바꾸는 공통 기능을 제공합니다.

#pragma once

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICUITheme.h"

namespace ICJournalPresentation
{
inline const FLinearColor Ink(.076f,.055f,.145f);
inline const FLinearColor Secondary(.19f,.155f,.28f);
inline const FLinearColor Lilac(.80f,.74f,.91f);
inline const FLinearColor Cream(.995f,.95f,.86f);
inline const FLinearColor Gold(.72f,.48f,.20f);
inline const FLinearColor LavenderEdge(.62f,.53f,.75f,.73f);

inline void Fill(UOverlay& Overlay,UWidget* Child)
{
    auto* Slot=Overlay.AddChildToOverlay(Child);
    Slot->SetHorizontalAlignment(HAlign_Fill);
    Slot->SetVerticalAlignment(VAlign_Fill);
}

inline UBorder* Panel(UWidgetTree& Tree,FName Name,FMargin Padding,FLinearColor FillColor=FLinearColor(.99f,.955f,.91f,.83f))
{
    auto* Border=Tree.ConstructWidget<UBorder>(UBorder::StaticClass(),Name);
    Border->SetBrush(FSlateRoundedBoxBrush(FillColor,14.f,LavenderEdge,1.f));
    Border->SetPadding(Padding);
    return Border;
}

inline void Style(UButton& Button,bool bSelected=false,bool bPrimary=false)
{
    FButtonStyle Style;
    const FLinearColor Base=bPrimary?FLinearColor(.23f,.18f,.42f):bSelected?Cream:FLinearColor(.91f,.86f,.96f,.88f);
    const FLinearColor Hover=bPrimary?FLinearColor(.32f,.26f,.54f):bSelected?FLinearColor(1.f,.88f,.68f):FLinearColor(.83f,.76f,.94f);
    const FLinearColor Edge=bSelected||bPrimary?Gold:LavenderEdge;
    Style.Normal=FSlateRoundedBoxBrush(Base,14.f,Edge,bSelected?2.f:1.f);
    Style.Hovered=FSlateRoundedBoxBrush(Hover,14.f,Gold,2.f);
    Style.Pressed=FSlateRoundedBoxBrush(Hover*.91f,14.f,Gold,2.f);
    Style.Disabled=FSlateRoundedBoxBrush(FLinearColor(.92f,.87f,.90f,.77f),14.f,LavenderEdge,1.f);
    Style.NormalPadding=Style.PressedPadding=FMargin(0);
    Button.SetStyle(Style);
    Button.SetBackgroundColor(FLinearColor::White);
}

inline UBorder* Wash(UWidgetTree& Tree,UWidget* Content,FMargin Padding,bool bDeep)
{
    auto* Border=Tree.ConstructWidget<UBorder>();
    Border->SetBrush(ICUITheme::WatercolorWash());
    Border->SetBrushColor(bDeep?FLinearColor(.39f,.38f,.60f):FLinearColor(.75f,.68f,.98f,.67f));
    Border->SetPadding(Padding);
    Border->SetContent(Content);
    Border->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Border;
}

inline UScaleBox* Fit(UWidgetTree& Tree,UWidget* Content)
{
    auto* Scale=Tree.ConstructWidget<UScaleBox>();
    Scale->SetStretch(EStretch::ScaleToFit);
    Scale->SetContent(Content);
    Scale->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Scale;
}
}
