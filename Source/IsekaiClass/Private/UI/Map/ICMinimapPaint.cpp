// 미니맵에서 이미지, 표식, 안내 경로를 그리는 보조 코드입니다.
// 월드 위치를 미니맵 안의 화면 좌표로 투영할 때 쓰입니다.

#include "ICMinimapPaint.h"
#include "UI/Map/ICMapTextureImage.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

FVector2D FICMinimapView::ProjectOffset(FVector2D WorldOffset) const
{
    const FVector2D Right(-Forward.Y, Forward.X);
    return FVector2D(WorldOffset | Right, WorldOffset | -Forward) / WidthCm;
}

FVector2D FICMinimapView::SampleUV(FVector2D Offset) const
{
    return CenterUV + Offset.X * RightUV + Offset.Y * DownUV;
}

namespace
{
constexpr int32 RimSegments = 64;

const TArray<FVector2D>& CirclePoints()
{
    static const TArray<FVector2D> Points = []
    {
        TArray<FVector2D> Result;
        Result.Reserve(RimSegments);
        for (int32 Index = 0; Index < RimSegments; ++Index)
        {
            double Sin, Cos;
            FMath::SinCos(&Sin, &Cos, 2. * UE_DOUBLE_PI * Index / RimSegments);
            Result.Emplace(Sin, -Cos);
        }
        return Result;
    }();
    return Points;
}

struct FMinimapMesh
{
    const FSlateRenderTransform Transform;
    const FLinearColor Tint;
    TArray<FSlateVertex> Vertices;
    TArray<SlateIndex> Indices;

    void AddVertex(FVector2D Position, FColor Color, FVector2D UV = FVector2D::ZeroVector)
    {
        Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, FVector2f(Position), FVector2f(UV),
            (FLinearColor::FromSRGBColor(Color) * Tint).ToFColor(true)));
    }

    void AddFan(SlateIndex First, int32 Count)
    {
        for (int32 Index = 1; Index + 1 < Count; ++Index)
        {
            Indices.Add(First);
            Indices.Add(SlateIndex(First + Index));
            Indices.Add(SlateIndex(First + Index + 1));
        }
    }

    void Disk(FVector2D Center, double Radius, FColor Color, int32 Step = 1)
    {
        const SlateIndex First = SlateIndex(Vertices.Num());
        for (int32 Index = 0; Index < RimSegments; Index += Step)
            AddVertex(Center + CirclePoints()[Index] * Radius, Color);
        AddFan(First, RimSegments / Step);
    }

    void Polygon(FVector2D Center, double Scale, FColor Color, std::initializer_list<FVector2D> Points,
        double Degrees = 0.)
    {
        const SlateIndex First = SlateIndex(Vertices.Num());
        for (const FVector2D Point : Points) AddVertex(Center + Point.GetRotated(Degrees) * Scale, Color);
        AddFan(First, int32(Points.size()));
    }

    void Submit(FSlateWindowElementList& Elements, int32 Layer, const FSlateBrush& Brush) const
    {
        if (Indices.IsEmpty()) return;
        auto& Renderer = *FSlateApplication::Get().GetRenderer();
        FSlateDrawElement::MakeCustomVerts(Elements, Layer, Renderer.GetResourceHandle(Brush), Vertices, Indices, nullptr, 0, 0);
    }
};

void DrawTerrain(FMinimapMesh& Mesh, const FICMinimapView& View, FVector2D Center, double Diameter)
{
    // Clip the disk in texture space so moving past a capture boundary reveals
    // the background instead of smearing the last row of terrain pixels.
    TArray<FVector2D, TInlineAllocator<RimSegments + 4>> Polygon, Clipped;
    for (const FVector2D Point : CirclePoints()) Polygon.Add(Point * .5);
    for (int32 Edge = 0; Edge < 4 && !Polygon.IsEmpty(); ++Edge)
    {
        const auto Distance = [&View, Edge](FVector2D Point)
        {
            const FVector2D UV = View.SampleUV(Point);
            const double Value = Edge < 2 ? UV.X : UV.Y;
            return Edge % 2 == 0 ? Value : 1. - Value;
        };
        Clipped.Reset();
        FVector2D Previous = Polygon.Last();
        double PreviousDistance = Distance(Previous);
        for (const FVector2D Point : Polygon)
        {
            const double CurrentDistance = Distance(Point);
            if ((CurrentDistance >= 0.) != (PreviousDistance >= 0.))
                Clipped.Add(FMath::Lerp(Previous, Point, PreviousDistance / (PreviousDistance - CurrentDistance)));
            if (CurrentDistance >= 0.) Clipped.Add(Point);
            Previous = Point;
            PreviousDistance = CurrentDistance;
        }
        Swap(Polygon, Clipped);
    }
    for (const FVector2D Point : Polygon)
        Mesh.AddVertex(Center + Point * Diameter, FColor::White, View.SampleUV(Point).ClampAxes(0., 1.));
    Mesh.AddFan(0, Polygon.Num());
}

void DrawPlayer(FMinimapMesh& Mesh, FVector2D Center, double Unit, double Angle)
{
    Mesh.Disk(Center, 11. * Unit, FColor(10, 23, 30, 185), 2);
    Mesh.Polygon(Center, Unit, FColor(9, 26, 32), {{0, -13}, {-10, 10}, {0, 5}}, Angle);
    Mesh.Polygon(Center, Unit, FColor(9, 26, 32), {{0, -13}, {0, 5}, {10, 10}}, Angle);
    Mesh.Polygon(Center, Unit, FColor(212, 255, 247), {{0, -11}, {-7.5, 7}, {0, 3}}, Angle);
    Mesh.Polygon(Center, Unit, FColor(64, 217, 205), {{0, -11}, {0, 3}, {7.5, 7}}, Angle);
}

void DrawBoss(FMinimapMesh& Mesh, FVector2D Center, double Unit)
{
    Mesh.Disk(Center, 12. * Unit, FColor(29, 15, 26), 2);
    Mesh.Disk(Center, 10.8 * Unit, FColor(232, 125, 124), 2);
    Mesh.Disk(Center, 9.7 * Unit, FColor(91, 34, 62), 2);
    const FColor Scales(255, 216, 177);
    const double Scale = 9. * Unit;
    // A horned head in profile with a long snout and open jaw.
    Mesh.Polygon(Center, Scale, Scales, {{-.72, -.27}, {-.92, -.8}, {-.32, -.46}, {-.09, -.31}});
    Mesh.Polygon(Center, Scale, Scales, {{-.67, -.24}, {.12, -.75}, {.03, -.36}, {.45, -.39},
        {.6, -.04}, {.86, .02}, {.87, .24}, {.31, .2}, {-.34, .04}});
    Mesh.Polygon(Center, Scale, Scales, {{-.66, -.27}, {-.22, -.13}, {.1, .32}, {.62, .39},
        {.34, .63}, {-.22, .56}, {-.11, .88}, {-.66, .53}, {-.78, .14}});
    Mesh.Polygon(Center, Scale, FColor(91, 34, 62), {{.1, -.23}, {.36, -.19}, {.25, -.06}});
}

void DrawTreasure(FMinimapMesh& Mesh, FVector2D Center, double Unit, EICMinimapMarker Type)
{
    const FColor MarkerInk(22, 28, 39), MarkerPaper(255, 248, 218);
    Mesh.Disk(Center, 12. * Unit, MarkerInk, 2);
    if (Type == EICMinimapMarker::RecipeChest)
    {
        // A rolled parchment, not a chest with a badge.
        Mesh.Polygon(Center, Unit, FColor(88,187,190), {{-8,-10},{6,-10},{8,-7},{6,10},{-8,10}});
        Mesh.Polygon(Center, Unit, MarkerPaper, {{-6,-8},{5,-8},{5,8},{-6,8}});
        Mesh.Polygon(Center, Unit, FColor(215,174,103), {{-8,-9},{8,-9},{8,-5},{-8,-5}});
        Mesh.Polygon(Center, Unit, FColor(215,174,103), {{-8,6},{6,6},{6,10},{-8,10}});
        Mesh.Polygon(Center, Unit, MarkerInk, {{-3,-2},{3,-2},{3,-1},{-3,-1}});
        Mesh.Polygon(Center, Unit, MarkerInk, {{-3,1},{2,1},{2,2},{-3,2}});
    }
    else if (Type == EICMinimapMarker::ItemChest)
    {
        Mesh.Polygon(Center, Unit, FColor(255,211,112), {{-6,-8},{6,-8},{10,-2},{0,10},{-10,-2}});
        Mesh.Polygon(Center, Unit, FColor(118,236,236), {{-5,-6},{5,-6},{8,-2},{-8,-2}});
        Mesh.Polygon(Center, Unit, FColor(27,133,188), {{-8,-1},{0,8},{-3,-1}});
        Mesh.Polygon(Center, Unit, FColor(59,201,220), {{-3,-1},{0,8},{3,-1}});
        Mesh.Polygon(Center, Unit, FColor(15,91,151), {{3,-1},{0,8},{8,-1}});
        Mesh.Polygon(Center, Unit, MarkerPaper, {{-5,-6},{-1,-6},{-3,-3}});
    }
    else
    {
        Mesh.Polygon(Center, Unit, FColor(176,119,242), {{-11,-7},{0,-4},{0,10},{-11,7}});
        Mesh.Polygon(Center, Unit, FColor(128,89,208), {{0,-4},{11,-7},{11,7},{0,10}});
        Mesh.Polygon(Center, Unit, MarkerPaper, {{-9,-7},{-1,-4},{-1,7},{-9,5}});
        Mesh.Polygon(Center, Unit, FColor(230,218,201), {{1,-4},{9,-7},{9,5},{1,7}});
        Mesh.Polygon(Center, Unit, FColor(130,105,168), {{-7,-2},{-3,-1},{-3,0},{-7,-1}});
        Mesh.Polygon(Center, Unit, FColor(130,105,168), {{3,-1},{7,-2},{7,-1},{3,0}});
    }
}

void DrawCenteredText(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
    FVector2D Center, const FText& Text, const FSlateFontInfo& Font, FLinearColor Color)
{
    const FVector2D Size = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font);
    FSlateDrawElement::MakeText(Elements, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Center - Size * .5)),
        Text, Font, ESlateDrawEffect::None, Color);
}
}

int32 ICMinimapPaint::Draw(const FGeometry& Geometry, FSlateWindowElementList& Elements, int32 Layer,
    const FWidgetStyle& Style, const FSlateBrush& MapBrush, const FICMinimapView& View)
{
    const FVector2D Size = Geometry.GetLocalSize();
    const double Width = FMath::Min(Size.X, Size.Y);
    if (Width <= 0.) return Layer;
    const FVector2D Center = Size * .5;
    const double Unit = Width / 240.;
    const double Diameter = Width * .82;
    const auto Transform = Geometry.GetAccumulatedRenderTransform();
    const FLinearColor Tint = Style.GetColorAndOpacityTint();
    const FSlateBrush& White = *FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));

    FMinimapMesh Frame{Transform, Tint};
    Frame.Disk(Center + FVector2D(0, Unit), Width * .435, FColor(38, 44, 69, 160));
    Frame.Disk(Center, Width * .428, FColor(245, 230, 199));
    Frame.Disk(Center, Width * .415, FColor(152, 136, 111));
    Frame.Disk(Center, Diameter * .5, FColor(14, 26, 33));
    Frame.Submit(Elements, Layer, White);

    if (MapBrush.GetResourceObject())
    {
        FMinimapMesh Terrain{Transform, Tint};
        DrawTerrain(Terrain, View, Center, Diameter);
        Terrain.Submit(Elements, Layer + 1, MapBrush);
    }

    FMinimapMesh Symbols{Transform, Tint};
    TOptional<FVector2D> QuestLabel;
    for (const FICMinimapMarker& Marker : View.Markers)
    {
        const FVector2D Position = Center + Marker.Offset * Diameter;
        switch (Marker.Type)
        {
        case EICMinimapMarker::Monster:
            Symbols.Disk(Position, 4.1 * Unit, FColor(33, 15, 22), 4);
            Symbols.Disk(Position, 2.8 * Unit, FColor(255, 100, 103), 4);
            break;
        case EICMinimapMarker::Boss:
            DrawBoss(Symbols, Position, Unit);
            break;
        case EICMinimapMarker::Quest:
            QuestLabel = Position - FVector2D(0, 9.5 * Unit);
            Symbols.Polygon(Position, Unit, FColor(36, 25, 17), {{0, 1}, {-7, -9}, {0, -16}, {7, -9}});
            Symbols.Disk(*QuestLabel, 9.2 * Unit, FColor(36, 25, 17), 2);
            Symbols.Disk(*QuestLabel, 7.7 * Unit, FColor(255, 209, 111), 2);
            break;
        case EICMinimapMarker::RecipeChest:
        case EICMinimapMarker::ItemChest:
        case EICMinimapMarker::GrowthChest:
            DrawTreasure(Symbols, Position, Unit, Marker.Type);
            break;
        }
    }
    if (View.PlayerAngle) DrawPlayer(Symbols, Center, Unit, *View.PlayerAngle);
    Symbols.Submit(Elements, Layer + 2, White);

    const double RimRadius = Width * .422;
    const FVector2D NorthDirection = View.ProjectOffset(FVector2D(View.WidthCm, 0.));
    const FVector2D North = Center + NorthDirection * RimRadius;
    const FVector2D TabSize = FVector2D(30., 19.) * Unit;
    static const FSlateRoundedBoxBrush NorthTab(FLinearColor::White);
    FSlateDrawElement::MakeBox(Elements, Layer + 4,
        Geometry.ToPaintGeometry(TabSize, FSlateLayoutTransform(North - TabSize * .5)),
        &NorthTab, ESlateDrawEffect::None, FLinearColor::FromSRGBColor(FColor(26, 24, 22)) * Tint);

    const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), FMath::Max(8, FMath::RoundToInt(12. * Unit)));
    static const FText NorthLabel = FText::AsCultureInvariant(TEXT("N"));
    DrawCenteredText(Elements, Layer + 5, Geometry, North, NorthLabel, Font, Tint);
    if (QuestLabel)
        DrawCenteredText(Elements, Layer + 3, Geometry, *QuestLabel, FText::AsCultureInvariant(TEXT("?")), Font,
            FLinearColor::FromSRGBColor(FColor(50, 32, 16)) * Tint);
    if (!View.PortalDirection) return Layer + 5;

    const FVector2D Portal = Center + *View.PortalDirection * RimRadius;
    FMinimapMesh Star{Transform, Tint};
    Star.Polygon(Portal, Unit * 18., FColor(255, 253, 3), {
        {0., 0.}, {.025, -1.}, {.16, -.16}, {.97, .025}, {.19, .18},
        {-.025, 1.}, {-.17, .17}, {-1., -.015}, {-.16, -.19}, {.025, -1.}
    });
    Star.Submit(Elements, Layer + 6, White);
    return Layer + 6;
}
