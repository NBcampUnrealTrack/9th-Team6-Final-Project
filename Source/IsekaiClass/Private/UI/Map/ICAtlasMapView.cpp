#include "UI/Map/ICAtlasMapView.h"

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
#include "UI/Framework/ICFrontendLayout.h"
#include "World/State/ICWorldStateSubsystem.h"

namespace
{
constexpr int32 MaskWidth = 128;
constexpr int32 MaskHeight = 86;
const FLinearColor Ink(.17f, .095f, .044f);

double SignedDistance(FVector2D Point, const TArray<FVector2D>& Polygon)
{
    if (Polygon.Num() < 3) return -1;
    bool bInside = false;
    double Distance = 10;
    for (int32 I = 0, J = Polygon.Num() - 1; I < Polygon.Num(); J = I++)
    {
        const FVector2D A = Polygon[J], B = Polygon[I];
        const FVector2D Segment = B - A;
        const double Ratio = FMath::Clamp(FVector2D::DotProduct(Point - A, Segment) / FMath::Max(1.e-10, Segment.SizeSquared()), 0., 1.);
        Distance = FMath::Min(Distance, FVector2D::DistSquared(Point, A + Segment * Ratio));
        if ((A.Y > Point.Y) != (B.Y > Point.Y) && Point.X < A.X + (B.X - A.X) * (Point.Y - A.Y) / (B.Y - A.Y))
            bInside = !bInside;
    }
    return FMath::Sqrt(Distance) * (bInside ? 1. : -1.);
}

FBox2D Bounds(const FICAtlasRegionRow& Region)
{
    FBox2D Box(ForceInit);
    for (const FVector2D& Point : Region.AreaUV) Box += Point;
    return Box;
}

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

template <typename Function>
void RasterRegion(const FICAtlasRegionRow& Region, double Margin, Function Pixel)
{
    const auto Box = Bounds(Region);
    if (!Box.bIsValid) return;
    const int32 StartX = FMath::Max(0, FMath::FloorToInt32((Box.Min.X - Margin) * MaskWidth));
    const int32 StartY = FMath::Max(0, FMath::FloorToInt32((Box.Min.Y - Margin) * MaskHeight));
    const int32 EndX = FMath::Min(MaskWidth, FMath::CeilToInt32((Box.Max.X + Margin) * MaskWidth));
    const int32 EndY = FMath::Min(MaskHeight, FMath::CeilToInt32((Box.Max.Y + Margin) * MaskHeight));
    for (int32 Y = StartY; Y < EndY; ++Y)
        for (int32 X = StartX; X < EndX; ++X)
            Pixel(Y * MaskWidth + X, SignedDistance({double(X) / (MaskWidth - 1), double(Y) / (MaskHeight - 1)}, Region.AreaUV));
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

void UICAtlasMapView::Configure(FName CurrentWarp, const TArray<FName>& LoadedWarps)
{
    SourceWarp = CurrentWarp;
    Destinations.Reset();
    for (FName ID : LoadedWarps) Destinations.Add(ID);
    Selected = KeyboardRegion = INDEX_NONE;
    UpdateHover(INDEX_NONE);
    RefreshDiscovery();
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
    FogAlpha.Reset();
    if (Known.Num() == Regions.Num()) return;
    FogAlpha.Init(FogArtwork ? 255 : 158, MaskWidth * MaskHeight);
    for (const auto& Region : Regions)
        if (Known.Contains(Region.RegionID)) RasterRegion(Region, .022, [this](int32 Index, double Distance)
        {
            const uint8 Fog = uint8((FogArtwork ? 255 : 158) * (1. - FMath::SmoothStep(-.018, .004, Distance)));
            FogAlpha[Index] = FMath::Min(Fog, FogAlpha[Index]);
        });
}

FBox2D UICAtlasMapView::ArtRect(const FGeometry& Geometry) const
{
    const FVector2D View = Geometry.GetLocalSize();
    const double Height = FMath::Max(1., FMath::Min(View.Y, View.X / 1.5));
    FVector2D Size(Height * 1.5, Height);
    FVector2D Center(.5, .5);
    if (Regions.IsValidIndex(Selected))
    {
        auto Box = Bounds(Regions[Selected]);
        Box += Regions[Selected].LabelUV;
        const FVector2D Diameter = Box.GetSize() + FVector2D(.075, .105);
        Size *= FMath::Clamp(FMath::Min(View.X / (Size.X * Diameter.X), View.Y / (Size.Y * Diameter.Y)), 1.0, 5.6);
        Center = Box.GetCenter();
    }
    FVector2D Min = View * .5 - Center * Size;
    if (Size.X > View.X) Min.X = FMath::Clamp(Min.X, View.X - Size.X, 0.);
    if (Size.Y > View.Y) Min.Y = FMath::Clamp(Min.Y, View.Y - Size.Y, 0.);
    return {Min, Min + Size};
}

int32 UICAtlasMapView::NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
    FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
    Layer = Super::NativePaint(Args, Geometry, CullingRect, Elements, Layer, Style, bParentEnabled);
    const auto Rect = ArtRect(Geometry);
    if (!Artwork) return Layer;
    const auto Paint = Geometry.ToPaintGeometry(Rect.GetSize(), FSlateLayoutTransform(Rect.Min));
    Elements.PushClip(FSlateClippingZone(Geometry));
    FSlateDrawElement::MakeBox(Elements, ++Layer, Paint, &ArtBrush);
    const auto* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
    DrawMasked(Elements, Geometry, ++Layer, Rect, FogArtwork ? FogBrush : *White, FogAlpha,
        FogArtwork ? FColor(121, 110, 94) : FColor(39, 28, 21));
    if (Selected == INDEX_NONE) DrawMasked(Elements, Geometry, ++Layer, Rect, *White, HoverAlpha, FColor::White);

    const int32 LabelSize = FMath::Clamp(FMath::RoundToInt32(Rect.GetSize().X / 57.), 11, 18);
    auto Font = ICFrontendLayout::Font(LabelSize, true);
    Font.OutlineSettings.OutlineSize = 1;
    Font.OutlineSettings.OutlineColor = FLinearColor(.99f, .87f, .62f);
    const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    ++Layer;
    for (int32 Index = 0; Index < Regions.Num(); ++Index)
    {
        const auto& Region = Regions[Index];
        if (!Known.Contains(Region.RegionID) || (Selected != INDEX_NONE && Selected != Index)) continue;
        FText Label = Region.GetDisplayName();
        if (SourceWarp == Region.WarpID)
            Label = FText::Format(ICLocalization::Localize(NSLOCTEXT("ICAtlas", "Current", "{0} · 현재 위치")), Label);
        else if (MayTravel(Index))
            Label = FText::Format(NSLOCTEXT("ICAtlas", "Destination", "{0} ◆"), Label);
        auto CaptionFont = Font;
        FVector2D CaptionSize(Measure->Measure(Label, CaptionFont));
        const double MaxWidth = FMath::Max(48., Geometry.GetLocalSize().X * (Selected == INDEX_NONE ? .145 : .65));
        if (CaptionSize.X > MaxWidth)
        {
            CaptionFont.Size = FMath::Max(8., CaptionFont.Size * MaxWidth / CaptionSize.X);
            CaptionSize = FVector2D(Measure->Measure(Label, CaptionFont));
        }
        const FVector2D Center = Rect.Min + Region.LabelUV * Rect.GetSize();
        const FVector2D At(FMath::Clamp(Center.X - CaptionSize.X * .5, 2., FMath::Max(2., Geometry.GetLocalSize().X - CaptionSize.X - 2.)),
            Center.Y - CaptionSize.Y * .5);
        const FLinearColor Color = Index == Hovered || Index == KeyboardRegion ? FLinearColor(.33f, .16f, .044f) : Ink;
        FSlateDrawElement::MakeText(Elements, Layer, Geometry.ToPaintGeometry(CaptionSize, FSlateLayoutTransform(At)), Label,
            CaptionFont, ESlateDrawEffect::None, Color);
    }
    if (Selected != INDEX_NONE)
    {
        const FText Back = ICLocalization::Localize(NSLOCTEXT("ICAtlas", "BackToAtlas", "‹ 전체 보기"));
        const double ButtonWidth = FMath::Max(126., Measure->Measure(Back, Font).X + 22.);
        FSlateDrawElement::MakeBox(Elements, ++Layer, Geometry.ToPaintGeometry(FVector2D(ButtonWidth, 34), FSlateLayoutTransform(FVector2D(14, 14))),
            FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")), ESlateDrawEffect::None, FLinearColor(.91f, .77f, .52f));
        FSlateDrawElement::MakeText(Elements, ++Layer, Geometry.ToPaintGeometry(FVector2D(ButtonWidth - 14, 24), FSlateLayoutTransform(FVector2D(25, 21))),
            Back, Font, ESlateDrawEffect::None, Ink);
    }
    Elements.PopClip();
    return Layer;
}

int32 UICAtlasMapView::RegionAt(const FGeometry& Geometry, FVector2D Position) const
{
    const auto Rect = ArtRect(Geometry);
    if (!Rect.IsInsideOrOn(Position)) return INDEX_NONE;
    const FVector2D UV = (Position - Rect.Min) / Rect.GetSize();
    for (int32 Index = 0; Index < Regions.Num(); ++Index)
    {
        const auto& Region = Regions[Index];
        if (!Known.Contains(Region.RegionID) || (Selected != INDEX_NONE && Selected != Index)) continue;
        const FVector2D LabelDelta = (Region.LabelUV - UV) * Rect.GetSize();
        if (FMath::Abs(LabelDelta.X) <= 62 && FMath::Abs(LabelDelta.Y) <= 13) return Index;
    }
    for (int32 Index = 0; Index < Regions.Num(); ++Index)
        if ((Selected == INDEX_NONE || Selected == Index) && Known.Contains(Regions[Index].RegionID) &&
            SignedDistance(UV, Regions[Index].AreaUV) >= 0) return Index;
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
    if (Selected == Index && MayTravel(Index)) OnTravel.ExecuteIfBound(Regions[Index].WarpID);
    else Selected = Index;
    UpdateHover(INDEX_NONE);
    InvalidateLayoutAndVolatility();
}

void UICAtlasMapView::UpdateHover(int32 Index)
{
    if (Index == Hovered) return;
    Hovered = Index;
    HoverAlpha.Reset();
    if (Regions.IsValidIndex(Index) && Selected == INDEX_NONE)
    {
        HoverAlpha.Init(0, MaskWidth * MaskHeight);
        RasterRegion(Regions[Index], .004, [this](int32 Pixel, double Distance)
        {
            HoverAlpha[Pixel] = uint8(146 * FMath::SmoothStep(0., .018, Distance));
        });
    }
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
    if (Selected != INDEX_NONE && FBox2D({14, 14}, {140, 48}).IsInsideOrOn(At))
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
