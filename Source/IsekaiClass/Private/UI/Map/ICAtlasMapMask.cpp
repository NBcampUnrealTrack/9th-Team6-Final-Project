// 월드 지도에서 보이거나 가려지는 부분을 표현하는 마스크입니다.
// 맵 이미지에 탐색 상태나 지도 표시 범위를 합성하는 데 쓰입니다.

#include "UI/Map/ICAtlasMapMask.h"

namespace ICAtlasMapMask
{
FBox2D Bounds(const TArray<FVector2D>& Points)
{
    FBox2D Box(ForceInit);
    for (const FVector2D& Point : Points) Box += Point;
    return Box;
}

double SignedDistance(FVector2D Point, const TArray<FVector2D>& Polygon)
{
    if (Polygon.Num() < 3) return -TNumericLimits<double>::Max();
    bool bInside = false;
    double Distance = TNumericLimits<double>::Max();
    for (int32 I = 0, J = Polygon.Num() - 1; I < Polygon.Num(); J = I++)
    {
        const FVector2D A = Polygon[J], B = Polygon[I];
        const FVector2D Segment = B - A;
        const double Ratio = FMath::Clamp(FVector2D::DotProduct(Point - A, Segment) / FMath::Max(1.e-10, Segment.SizeSquared()), 0., 1.);
        Distance = FMath::Min(Distance, FVector2D::DistSquared(Point, A + Segment * Ratio));
        if ((A.Y > Point.Y) != (B.Y > Point.Y) && Point.X < (B.X - A.X) * (Point.Y - A.Y) / (B.Y - A.Y) + A.X)
            bInside = !bInside;
    }
    return FMath::Sqrt(Distance) * (bInside ? 1. : -1.);
}

namespace
{
TArray<FVector2D> ArtPoints(const FICAtlasRegionRow& Region)
{
    TArray<FVector2D> Points;
    for (const FVector2D& UV : Region.AreaUV) Points.Add(UV * ArtSize);
    return Points;
}

TArray<FVector2D> Clip(const TArray<FVector2D>& Polygon, FVector2D Axis, double Edge)
{
    TArray<FVector2D> Result;
    for (int32 I = 0, J = Polygon.Num() - 1; I < Polygon.Num(); J = I++)
    {
        const FVector2D Start = Polygon[J], End = Polygon[I];
        const double From = FVector2D::DotProduct(Start, Axis) - Edge;
        const double To = FVector2D::DotProduct(End, Axis) - Edge;
        if ((From <= 0) != (To <= 0)) Result.Add(FMath::Lerp(Start, End, From / (From - To)));
        if (To <= 0) Result.Add(End);
    }
    return Result;
}

void Rasterize(TArray<float>& Mask, const TArray<FVector2D>& Points, double Expansion)
{
    if (Points.Num() < 3) return;
    const FBox2D Box = Bounds(Points).ExpandBy(FMath::Max(0., Expansion) + Step);
    const int32 Left = FMath::Clamp(FMath::FloorToInt32(Box.Min.X / Step), 0, Width - 1);
    const int32 Right = FMath::Clamp(FMath::CeilToInt32(Box.Max.X / Step), 0, Width - 1);
    const int32 Top = FMath::Clamp(FMath::FloorToInt32(Box.Min.Y / Step), 0, Height - 1);
    const int32 Bottom = FMath::Clamp(FMath::CeilToInt32(Box.Max.Y / Step), 0, Height - 1);
    for (int32 Y = Top; Y <= Bottom; ++Y)
        for (int32 X = Left; X <= Right; ++X)
        {
            const double Distance = SignedDistance(FVector2D(X * Step, Y * Step), Points) + Expansion;
            const float Coverage = float(FMath::Clamp(.5 + Distance / Step, 0., 1.));
            float& Pixel = Mask[Y * Width + X];
            Pixel = FMath::Max(Pixel, Coverage);
        }
}

void Blur(TArray<float>& Mask, double Sigma)
{
    const double GridSigma = Sigma / Step;
    const int32 Radius = FMath::CeilToInt32(3. * GridSigma);
    TArray<float> Kernel;
    float Total = 0.f;
    for (int32 Offset = -Radius; Offset <= Radius; ++Offset)
    {
        const float Weight = float(FMath::Exp(-.5 * FMath::Square(Offset / GridSigma)));
        Total += Weight;
        Kernel.Add(Weight);
    }
    for (float& Weight : Kernel) Weight /= Total;

    TArray<float> Horizontal;
    Horizontal.SetNumUninitialized(Width * Height);
    for (int32 Y = 0; Y < Height; ++Y)
        for (int32 X = 0; X < Width; ++X)
        {
            float Value = 0.f;
            for (int32 Offset = -Radius; Offset <= Radius; ++Offset)
                Value += Kernel[Radius + Offset] * Mask[Y * Width + FMath::Clamp(X + Offset, 0, Width - 1)];
            Horizontal[Y * Width + X] = Value;
        }
    for (int32 Y = 0; Y < Height; ++Y)
        for (int32 X = 0; X < Width; ++X)
        {
            float Value = 0.f;
            for (int32 Offset = -Radius; Offset <= Radius; ++Offset)
                Value += Kernel[Radius + Offset] * Horizontal[FMath::Clamp(Y + Offset, 0, Height - 1) * Width + X];
            Mask[Y * Width + X] = Value;
        }
}
}

TArray<uint8> Fog(const TArray<FICAtlasRegionRow>& Regions, const TSet<FName>& Known)
{
    if (Known.Num() == Regions.Num()) return {};
    TArray<float> Terrain, Guard, District;
    Terrain.Init(0.f, Width * Height);
    Guard.Init(0.f, Width * Height);
    District.Init(0.f, Width * Height);
    TMap<FName, TArray<FVector2D>> Shapes;
    for (const auto& Region : Regions) Shapes.Add(Region.RegionID, ArtPoints(Region));

    // Match the browser mask's terrain, guard and district layers at the original artwork scale.
    for (const auto& Region : Regions)
    {
        const auto& Points = Shapes.FindChecked(Region.RegionID);
        if (!Known.Contains(Region.RegionID))
        {
            if (!Region.FogSeparations.IsEmpty()) Rasterize(Guard, Points, 16.);
            continue;
        }
        Rasterize(District, Points, 5.);
        if (Points.Num() < 3) continue;
        const FBox2D Box = Bounds(Points);
        const FVector2D Radius = Box.GetExtent() + FVector2D(65., 155.);
        TArray<FVector2D> Reveal;
        for (int32 Index = 0; Index < 48; ++Index)
        {
            const double Angle = Index * UE_DOUBLE_PI / 24.;
            Reveal.Add(Box.GetCenter() + Radius * FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)));
        }
        for (FName Neighbor : Region.FogSeparations)
        {
            const auto* Other = Shapes.Find(Neighbor);
            if (Known.Contains(Neighbor) || !Other || Other->IsEmpty()) continue;
            const FVector2D Axis = (Bounds(*Other).GetCenter() - Box.GetCenter()).GetSafeNormal();
            double Inner = -TNumericLimits<double>::Max(), Outer = TNumericLimits<double>::Max();
            for (const FVector2D& Point : Points) Inner = FMath::Max(Inner, FVector2D::DotProduct(Point, Axis));
            for (const FVector2D& Point : *Other) Outer = FMath::Min(Outer, FVector2D::DotProduct(Point, Axis));
            Reveal = Clip(Reveal, Axis, (Inner + Outer) * .5);
        }
        Rasterize(Terrain, Reveal, 0.);
    }
    Blur(Terrain, 28.);
    Blur(Guard, 8.);
    Blur(District, 8.);
    TArray<uint8> Alpha;
    Alpha.SetNumUninitialized(Width * Height);
    for (int32 I = 0; I < Alpha.Num(); ++I)
    {
        const float Opacity = (1.f - Terrain[I] * (1.f - Guard[I])) * (1.f - District[I]);
        Alpha[I] = uint8(FMath::Clamp(FMath::RoundToInt32(Opacity * 255.f), 0, 255));
    }
    return Alpha;
}

TArray<uint8> Hover(const FICAtlasRegionRow& Region)
{
    TArray<float> Mask;
    Mask.Init(0.f, Width * Height);
    Rasterize(Mask, ArtPoints(Region), -6.);
    Blur(Mask, 10.);
    TArray<uint8> Alpha;
    for (float Coverage : Mask) Alpha.Add(uint8(FMath::RoundToInt32(255.f * .58f * Coverage)));
    return Alpha;
}
}
