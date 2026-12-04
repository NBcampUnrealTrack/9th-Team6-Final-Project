#include "UI/Map/ICAtlasMapView.h"
#include "UI/Map/ICAtlasMapMask.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Data/Text/ICLocalization.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/RenderingCommon.h"
#include "Rendering/SlateRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Settings/ICGameUserSettings.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "World/State/ICWorldStateSubsystem.h"

namespace
{
constexpr int32 MaskWidth = ICAtlasMapMask::Width;
constexpr int32 MaskHeight = ICAtlasMapMask::Height;
const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(77, 53, 31));
const FLinearColor PaperOutline = FLinearColor::FromSRGBColor(FColor(248, 232, 194));
const FLinearColor BrightOutline = FLinearColor::FromSRGBColor(FColor(255, 250, 242));
const FLinearColor PinOutline = FLinearColor::FromSRGBColor(FColor(50, 39, 25));
const FLinearColor PortalGold = FLinearColor::FromSRGBColor(FColor(245, 220, 158));
const FLinearColor PortalGreen = FLinearColor::FromSRGBColor(FColor(211, 239, 177));
const FBox2D BackButton({14, 14}, {144, 48});

void DrawMasked(FSlateWindowElementList& Elements, const FGeometry& Geometry, int32 Layer, const FBox2D& Rect,
    const FSlateBrush& Brush, const TArray<uint8>& Alpha, FColor Color)
{
    if (Alpha.IsEmpty()) return;
    static const TArray<SlateIndex> Indices = []
    {
        TArray<SlateIndex> Result;
        Result.Reserve((MaskWidth - 1) * (MaskHeight - 1) * 6);
        for (int32 Y = 0; Y < MaskHeight - 1; ++Y)
            for (int32 X = 0; X < MaskWidth - 1; ++X)
            {
                const int32 A = Y * MaskWidth + X;
                Result.Append({SlateIndex(A), SlateIndex(A + 1), SlateIndex(A + MaskWidth),
                    SlateIndex(A + 1), SlateIndex(A + MaskWidth + 1), SlateIndex(A + MaskWidth)});
            }
        return Result;
    }();
    const auto Transform = Geometry.GetAccumulatedRenderTransform();
    const FVector2D Size = Rect.GetSize();
    TArray<FSlateVertex> Vertices;
    Vertices.Reserve(Alpha.Num());
    for (int32 Y = 0; Y < MaskHeight; ++Y)
        for (int32 X = 0; X < MaskWidth; ++X)
        {
            const FVector2D UV(double(X) / (MaskWidth - 1), double(Y) / (MaskHeight - 1));
            Color.A = Alpha[Y * MaskWidth + X];
            Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform,
                FVector2f(Rect.Min + UV * Size), FVector2f(UV), Color));
        }
    FSlateDrawElement::MakeCustomVerts(Elements, Layer, FSlateApplication::Get().GetRenderer()->GetResourceHandle(Brush),
        Vertices, Indices, nullptr, 0, 0);
}

}

void UICAtlasMapView::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree->RootWidget) WidgetTree->RootWidget = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Artwork = LoadObject<UTexture2D>(nullptr, TEXT("/Game/IsekaiClass/UI/Map/T_IC_AtlasV3.T_IC_AtlasV3"));
    FogArtwork = LoadObject<UTexture2D>(nullptr, TEXT("/Game/IsekaiClass/UI/Map/T_IC_AtlasV3_Fog.T_IC_AtlasV3_Fog"));
    ArtBrush.SetResourceObject(Artwork);
    FogBrush.SetResourceObject(FogArtwork);
    ArtBrush.DrawAs = FogBrush.DrawAs = ESlateBrushDrawType::Image;
    ArtBrush.ImageType = FogBrush.ImageType = ESlateBrushImageType::FullColor;
    for (FName ID : ICAtlas::RegionIDs())
        if (const auto* Region = ICAtlas::Region(ID)) Regions.Add(*Region);
}

void UICAtlasMapView::Configure(FName CurrentWarp, const TArray<FName>& LoadedWarps, bool bRevealDiscovery)
{
    SourceWarp = CurrentWarp;
    Destinations.Reset();
    for (FName ID : LoadedWarps) Destinations.Add(ID);
    Selected = KeyboardRegion = INDEX_NONE;
    UpdateHover(INDEX_NONE);
    RefreshDiscovery();
    if (bRevealDiscovery)
        if (const auto* Region=ICAtlas::RegionForWarp(CurrentWarp))
        {
            auto Previous=Known;
            Previous.Remove(Region->RegionID);
            DiscoveryFogFrom=ICAtlasMapMask::Fog(Regions,Previous);
            DiscoveryFogBlend=DiscoveryFogFrom;
            DiscoveryElapsed=0.f;
        }
}

void UICAtlasMapView::NativeTick(const FGeometry& Geometry, float Delta)
{
    Super::NativeTick(Geometry,Delta);
    if (DiscoveryFogFrom.IsEmpty()) return;
    DiscoveryElapsed+=Delta;
    const float Blend=FMath::SmoothStep(.06f,.85f,DiscoveryElapsed);
    if (Blend>=1.f)
    {
        DiscoveryFogFrom.Reset();
        DiscoveryFogBlend.Reset();
    }
    else
        for (int32 I=0;I<DiscoveryFogBlend.Num();++I)
            DiscoveryFogBlend[I]=FMath::RoundToInt(FMath::Lerp(float(DiscoveryFogFrom[I]),
                FogAlpha.IsValidIndex(I)?float(FogAlpha[I]):0.f,Blend));
    InvalidateLayoutAndVolatility();
}

void UICAtlasMapView::RefreshDiscovery()
{
    auto* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    if (!State) return;
    const auto Snapshot = State->ExportState();
    TSet<FName> NewKnown;
    OpenWarps = Snapshot.UnlockedWarps;
    for (const auto& Region : Regions)
        if (SourceWarp.IsNone() ? ICAtlas::IsRegionKnown(Region.RegionID, Snapshot) : OpenWarps.Contains(Region.WarpID))
            NewKnown.Add(Region.RegionID);
    if (!bDiscoveryLoaded || NewKnown.Num() != Known.Num() || !NewKnown.Difference(Known).IsEmpty())
    {
        Known = MoveTemp(NewKnown);
        bDiscoveryLoaded = true;
        BuildFog();
    }
    InvalidateLayoutAndVolatility();
}

void UICAtlasMapView::BuildFog()
{
    FogAlpha = ICAtlasMapMask::Fog(Regions, Known);
}

FBox2D UICAtlasMapView::FrameRect(const FGeometry& Geometry) const
{
    const FVector2D View = Geometry.GetLocalSize();
    const double Scale = FMath::Max(.001, FMath::Min(View.X / ICAtlasMapMask::ArtSize.X, View.Y / ICAtlasMapMask::ArtSize.Y));
    const FVector2D Size = ICAtlasMapMask::ArtSize * Scale;
    const FVector2D Min = (View - Size) * .5;
    return {Min, Min + Size};
}

FBox2D UICAtlasMapView::ArtRect(const FGeometry& Geometry) const
{
    const FBox2D Frame = FrameRect(Geometry);
    if (!Regions.IsValidIndex(Selected)) return Frame;
    const FBox2D Area = ICAtlasMapMask::Bounds(Regions[Selected].AreaUV);
    if (!Area.bIsValid) return Frame;
    const FVector2D Visible = Area.GetSize() + (FogAlpha.IsEmpty() ? FVector2D::ZeroVector : FVector2D(.045, .12));
    const double Zoom = FMath::Clamp(1.02 / FMath::Max3(Visible.X, Visible.Y, .01), 1., 5.6);
    const FVector2D Size = Frame.GetSize() * Zoom;
    const FVector2D Wanted = Frame.GetCenter() - Area.GetCenter() * Size;
    const FVector2D Min(FMath::Clamp(Wanted.X, Frame.Max.X - Size.X, Frame.Min.X),
                        FMath::Clamp(Wanted.Y, Frame.Max.Y - Size.Y, Frame.Min.Y));
    return {Min, Min + Size};
}

FBox2D UICAtlasMapView::CaptionRect(int32 Index, const FBox2D& Frame, const FBox2D& Art, FSlateFontInfo& Font) const
{
    const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const FText Label = Regions[Index].GetDisplayName();
    const double Scale = Art.GetSize().X / ICAtlasMapMask::ArtSize.X;
    Font = ICFrontendLayout::Font(FMath::Max(6, FMath::RoundToInt32(23. * .75 * Scale)), true);
    Font.OutlineSettings.OutlineSize = FMath::Max(1, FMath::RoundToInt32(2.5 * Scale));
    Font.OutlineSettings.OutlineColor = Index == Hovered ? BrightOutline : PaperOutline;
    FVector2D Size(Measure->Measure(Label, Font));
    if (Size.X > Frame.GetSize().X * .45)
    {
        Font.Size = FMath::Max(6., Font.Size * Frame.GetSize().X * .45 / Size.X);
        Size = FVector2D(Measure->Measure(Label, Font));
    }
    const FVector2D Anchor = Art.Min + Regions[Index].LabelUV * Art.GetSize();
    const FVector2D At(FMath::Clamp(Anchor.X - Size.X * .5, Frame.Min.X, FMath::Max(Frame.Min.X, Frame.Max.X - Size.X)),
                        Anchor.Y - Size.Y - Measure->GetBaseline(Font));
    return {At, At + Size};
}

int32 UICAtlasMapView::NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
    FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
    Layer = Super::NativePaint(Args, Geometry, CullingRect, Elements, Layer, Style, bParentEnabled);
    if (!Artwork) return Layer;
    const auto Frame = FrameRect(Geometry);
    const auto Art = ArtRect(Geometry);
    const auto Paint = Geometry.ToPaintGeometry(Art.GetSize(), FSlateLayoutTransform(Art.Min));
    Elements.PushClip(FSlateClippingZone(Geometry.MakeChild(Frame.GetSize(), FSlateLayoutTransform(Frame.Min))));
    const auto* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
    FSlateDrawElement::MakeBox(Elements, ++Layer, Paint, &ArtBrush);
    if (Selected == INDEX_NONE) DrawMasked(Elements, Geometry, ++Layer, Art, *White, HoverAlpha, FColor::White);
    DrawMasked(Elements, Geometry, ++Layer, Art, FogArtwork ? FogBrush : *White, DiscoveryFogBlend.IsEmpty()?FogAlpha:DiscoveryFogBlend,
        FogArtwork ? FColor::White : FColor(102, 86, 68));

    const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const double Scale = Art.GetSize().X / ICAtlasMapMask::ArtSize.X;
    for (int32 Index = 0; Index < Regions.Num(); ++Index)
    {
        const auto& Region = Regions[Index];
        if (!Known.Contains(Region.RegionID) || (Selected != INDEX_NONE && Selected != Index)) continue;
        FSlateFontInfo Font;
        const FBox2D Caption = CaptionRect(Index, Frame, Art, Font);
        const bool bOrigin = SourceWarp == Region.WarpID;
        if (bOrigin || MayTravel(Index))
        {
            const FVector2D Pin = Art.Min + Region.FeatureUV * Art.GetSize();
            const double Radius = FMath::Max(3., 10. * Scale);
            const FSlateRoundedBoxBrush PinBrush(FLinearColor::White, PinOutline,
                Selected == INDEX_NONE ? float(FMath::Max(1., 1.5 * Scale)) : 0.f);
            const FVector2D PinSize(Radius * 2., Radius * 2.);
            FSlateDrawElement::MakeBox(Elements, Layer + 1,
                Geometry.ToPaintGeometry(PinSize, FSlateLayoutTransform(Pin - PinSize * .5)), &PinBrush,
                ESlateDrawEffect::None, bOrigin ? PortalGreen : PortalGold);
            if (bOrigin)
            {
                const FText Origin = ICLocalization::Localize(ICFrontendLayout::Text(TEXT("Atlas_YouAreHere")));
                auto OriginFont = Font;
                OriginFont.OutlineSettings.OutlineColor = PinOutline;
                const FVector2D Size(Measure->Measure(Origin, OriginFont));
                const FVector2D At = Pin + FVector2D(-Size.X * .5, 32. * Scale - Size.Y);
                FSlateDrawElement::MakeText(Elements, Layer + 2, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(At)),
                    Origin, OriginFont, ESlateDrawEffect::None, PortalGreen);
            }
        }
        FSlateDrawElement::MakeText(Elements, Layer + 2,
            Geometry.ToPaintGeometry(Caption.GetSize(), FSlateLayoutTransform(Caption.Min)),
            Region.GetDisplayName(), Font, ESlateDrawEffect::None, Ink);
    }
    Layer += 2;
    if (Selected != INDEX_NONE)
    {
        const FText Back = ICLocalization::Localize(NSLOCTEXT("ICAtlas", "BackToAtlas", "‹ 전체 보기"));
        const auto Font = ICFrontendLayout::Font(12, true);
        FSlateDrawElement::MakeBox(Elements, ++Layer,
            Geometry.ToPaintGeometry(BackButton.GetSize(), FSlateLayoutTransform(Frame.Min + BackButton.Min)),
            White, ESlateDrawEffect::None, PaperOutline);
        FSlateDrawElement::MakeText(Elements, ++Layer,
            Geometry.ToPaintGeometry(BackButton.GetSize(), FSlateLayoutTransform(Frame.Min + BackButton.Min + FVector2D(11, 7))),
            Back, Font, ESlateDrawEffect::None, Ink);
    }
    Elements.PopClip();
    return Layer;
}

int32 UICAtlasMapView::RegionAt(const FGeometry& Geometry, FVector2D Position) const
{
    const auto Frame = FrameRect(Geometry);
    if (!Frame.IsInsideOrOn(Position)) return INDEX_NONE;
    const auto Art = ArtRect(Geometry);
    const FVector2D UV = (Position - Art.Min) / Art.GetSize();
    const double PinHitRadius = FMath::Max(8., 12. * Art.GetSize().X / ICAtlasMapMask::ArtSize.X);
    for (int32 Index = 0; Index < Regions.Num(); ++Index)
    {
        const auto& Region = Regions[Index];
        if (!Known.Contains(Region.RegionID) || (Selected != INDEX_NONE && Selected != Index)) continue;
        FSlateFontInfo Font;
        if (CaptionRect(Index, Frame, Art, Font).ExpandBy(3.).IsInsideOrOn(Position)) return Index;
        if ((SourceWarp == Region.WarpID || MayTravel(Index)) &&
            ((UV - Region.FeatureUV) * Art.GetSize()).SizeSquared() <= FMath::Square(PinHitRadius)) return Index;
    }
    for (int32 Index = 0; Index < Regions.Num(); ++Index)
        if ((Selected == INDEX_NONE || Selected == Index) && Known.Contains(Regions[Index].RegionID) &&
            ICAtlasMapMask::SignedDistance(UV, Regions[Index].AreaUV) >= 0) return Index;
    return INDEX_NONE;
}

bool UICAtlasMapView::MayTravel(int32 Index) const
{
    if (SourceWarp.IsNone() || !Regions.IsValidIndex(Index)) return false;
    const FName WarpID = Regions[Index].WarpID;
    return WarpID != SourceWarp && OpenWarps.Contains(WarpID) && Destinations.Contains(WarpID);
}

void UICAtlasMapView::Select(int32 Index)
{
    const bool bChanged = Selected != Index;
    Selected = Index;
    UpdateHover(INDEX_NONE);
    InvalidateLayoutAndVolatility();
    if (bChanged) OnRegionChanged.ExecuteIfBound();
    if (MayTravel(Index)) OnTravel.ExecuteIfBound(Regions[Index].WarpID);
}

FName UICAtlasMapView::SelectedRegion() const
{
    return Regions.IsValidIndex(Selected) && Known.Contains(Regions[Selected].RegionID)
        ? Regions[Selected].RegionID : NAME_None;
}

void UICAtlasMapView::ShowWorldMap()
{
    Select(INDEX_NONE);
}

void UICAtlasMapView::UpdateHover(int32 Index)
{
    if (Index == Hovered) return;
    Hovered = Index;
    HoverAlpha.Reset();
    if (Regions.IsValidIndex(Index) && Selected == INDEX_NONE) HoverAlpha = ICAtlasMapMask::Hover(Regions[Index]);
    InvalidateLayoutAndVolatility();
}

FReply UICAtlasMapView::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
    UpdateHover(RegionAt(Geometry, Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())));
    return FReply::Unhandled();
}

FReply UICAtlasMapView::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
    if (Event.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
    const FVector2D At = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
    if (Selected != INDEX_NONE && BackButton.IsInsideOrOn(At - FrameRect(Geometry).Min))
    {
        Select(INDEX_NONE);
        return FReply::Handled();
    }
    const int32 Index = RegionAt(Geometry, At);
    if (Index == INDEX_NONE) return FReply::Unhandled();
    Select(Index);
    return FReply::Handled();
}

void UICAtlasMapView::NativeOnMouseLeave(const FPointerEvent& Event)
{
    Super::NativeOnMouseLeave(Event);
    UpdateHover(INDEX_NONE);
}

bool UICAtlasMapView::HandleNavigation(FKey Key, bool bRepeat)
{
    if (Selected != INDEX_NONE && (Key == EKeys::Escape || UICGameUserSettings::IsGamepadBackKey(Key)))
    {
        Select(INDEX_NONE);
        return true;
    }
    if (Key == EKeys::Enter || Key == EKeys::F || Key == EKeys::G || UICGameUserSettings::IsGamepadAcceptKey(Key))
    {
        if (bRepeat) return true;
        if (Selected != INDEX_NONE) Select(Selected);
        else if (KeyboardRegion != INDEX_NONE) Select(KeyboardRegion);
        return true;
    }
    int32 Step = 0;
    if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left) Step = -1;
    if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right) Step = 1;
    if (Step == 0 || Selected != INDEX_NONE) return false;
    if (Regions.IsEmpty()) return true;
    if (KeyboardRegion == INDEX_NONE && Step < 0) KeyboardRegion = 0;
    for (int32 I = 0; I < Regions.Num(); ++I)
    {
        KeyboardRegion = (KeyboardRegion + Step + Regions.Num()) % Regions.Num();
        if (!Known.Contains(Regions[KeyboardRegion].RegionID)) continue;
        UpdateHover(KeyboardRegion);
        return true;
    }
    KeyboardRegion = INDEX_NONE;
    return true;
}
