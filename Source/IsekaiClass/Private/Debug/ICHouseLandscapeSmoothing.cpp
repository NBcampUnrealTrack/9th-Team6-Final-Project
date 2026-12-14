// 집 주변 지형을 에디터에서 살펴보고 다듬는 작업 도구입니다.
// 건물 주변에서 바닥 높이와 배치가 맞아야 할 영역을 처리합니다.

#include "Debug/ICBlueprintMaintenanceLibrary.h"

#if WITH_EDITOR
#include "EngineUtils.h"
#include "Landscape.h"
#include "LandscapeDataAccess.h"
#include "LandscapeEdit.h"
#include "LandscapeEditLayer.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "Life/World/ICPlayerHouse.h"
#endif

bool UICBlueprintMaintenanceLibrary::ClearDedicatedHousePlotLayer(AICPlayerHouse* House)
{
#if WITH_EDITOR
    if (!IsValid(House) || House->GetWorld()->WorldType != EWorldType::Editor) return false;
    const FVector Origin = House->GetPlotTransform().GetLocation();
    for (TActorIterator<ALandscape> It(House->GetWorld()); It; ++It)
    {
        auto* Info=It->GetLandscapeInfo(); FIntRect Extent;
        if (!Info || !Info->GetLandscapeExtent(Extent)) continue;
        const FVector At=It->LandscapeActorToWorld().InverseTransformPosition(Origin);
        if (!Extent.Contains(FIntPoint(FMath::RoundToInt(At.X),FMath::RoundToInt(At.Y)))) continue;
        auto* Layer=It->GetEditLayer(TEXT("Player House Plot"));
        if (!Layer) return false;
        // Only the dedicated house grading/paint layer is cleared. Original terrain layers stay intact.
        It->Modify();
        It->ClearLayer(Layer->GetGuid(),nullptr,ELandscapeClearMode::Clear_All,true);
        It->RequestLayersContentUpdateForceAll(); It->ForceUpdateLayersContent();
        return true;
    }
#endif
    return false;
}

bool UICBlueprintMaintenanceLibrary::SmoothHousePlotEdges(AICPlayerHouse* House)
{
#if WITH_EDITOR
    if (!IsValid(House) || House->GetWorld()->WorldType != EWorldType::Editor) return false;

    constexpr int32 Neutral = 32768;
    constexpr double Cell = FICHouseBuildState::CellSize;
    constexpr double OuterBlendCm = 1760.0;
    const FIntRect Cells = FICHouseBuildState::GetBuildBoundsForTier(FICHouseBuildState::MaxPlotTier);
    const FBox2D Build(FVector2D(Cells.Min) * Cell, FVector2D(Cells.Max) * Cell);
    const FTransform Plot = House->GetPlotTransform();
    const FVector2D Sign(Plot.InverseTransformPosition(House->GetActorLocation()));
    const FVector2D SignApproach(Plot.InverseTransformPosition(House->GetActorLocation() - House->GetActorForwardVector() * 260.0));

    for (TActorIterator<ALandscape> It(House->GetWorld()); It; ++It)
    {
        ALandscape& Landscape = **It;
        auto* Info = Landscape.GetLandscapeInfo();
        auto* PlotLayer = Landscape.GetEditLayer(TEXT("Player House Plot"));
        FIntRect Extent;
        if (!Info || !PlotLayer || !Info->GetLandscapeExtent(Extent)) continue;

        const FTransform Ground = Landscape.LandscapeActorToWorld();
        const FVector Scale = Ground.GetScale3D().GetAbs();
        const double VertexSize = FMath::Max(Scale.X, Scale.Y);
        // Keep every vertex needed to interpolate the border build cells at the same height.
        const double FlatMargin = FMath::Max(120.0, VertexSize * 1.5);
        const double ScanMargin = OuterBlendCm + VertexSize * 4;
        FBox Scan(ForceInit);
        for (const double X : {Build.Min.X - ScanMargin, Build.Max.X + ScanMargin})
            for (const double Y : {Build.Min.Y - ScanMargin, Build.Max.Y + ScanMargin})
                Scan += Ground.InverseTransformPosition(Plot.TransformPosition(FVector(X, Y, 0)));
        const FIntPoint Min(FMath::FloorToInt(Scan.Min.X), FMath::FloorToInt(Scan.Min.Y));
        const FIntPoint Max(FMath::CeilToInt(Scan.Max.X), FMath::CeilToInt(Scan.Max.Y));
        if (Min.X < Extent.Min.X || Min.Y < Extent.Min.Y || Max.X > Extent.Max.X || Max.Y > Extent.Max.Y) continue;

        const int32 Stride = Max.X - Min.X + 1;
        const int32 Count = Stride * (Max.Y - Min.Y + 1);
        const auto SampleIndex = [Min, Stride](int32 X, int32 Y) { return (Y - Min.Y) * Stride + X - Min.X; };
        FLandscapeEditDataInterface CurrentEdit(Info, FGuid());
        FLandscapeEditDataInterface PlotEdit(Info, PlotLayer->GetGuid());
        TMap<FIntPoint, uint16> Before;
        TMap<FIntPoint, uint16> OldContribution;
        CurrentEdit.GetHeightDataFast(Min.X, Min.Y, Max.X, Max.Y, Before);
        PlotEdit.GetHeightDataFast(Min.X, Min.Y, Max.X, Max.Y, OldContribution);
        if (Before.Num() != Count || OldContribution.Num() != Count) return false;

        TArray<int32> Base;
        Base.SetNumUninitialized(Count);
        for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
            for (int32 X = Min.X; X <= Max.X; ++X)
                Base[SampleIndex(X, Y)] = int32(Before.FindChecked({X, Y})) - OldContribution.FindChecked({X, Y}) + Neutral;

        const FVector Middle = Ground.InverseTransformPosition(Plot.TransformPosition(FVector(Build.GetCenter(), 0)));
        const uint16 FlatHeight = Before.FindChecked({FMath::RoundToInt32(Middle.X), FMath::RoundToInt32(Middle.Y)});
        const int32 Kernel[] = {1, 4, 6, 4, 1};
        TArray<uint16> Heights;
        Heights.Reserve(Count);
        int32 Adjusted = 0;
        int32 MaxSculptDelta = 0;
        for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
            for (int32 X = Min.X; X <= Max.X; ++X)
            {
                const uint16 Previous = OldContribution.FindChecked({X, Y});
                const FVector Local = Plot.InverseTransformPosition(Ground.TransformPosition({double(X), double(Y), 0}));
                const FVector2D Offset(FMath::Max(0.0, FMath::Max(Build.Min.X - Local.X, Local.X - Build.Max.X)),
                    FMath::Max(0.0, FMath::Max(Build.Min.Y - Local.Y, Local.Y - Build.Max.Y)));
                const double Distance = Offset.Size();
                // Blend sooner beside the existing home and its steps near the sign.
                const double HouseSide = FMath::SmoothStep(Build.Max.Y - 200.0, Build.Max.Y + 250.0, Local.Y) *
                    (1.0 - FMath::SmoothStep(1100.0, 3600.0, Local.X));
                const double BlendWidth = FMath::Lerp(OuterBlendCm, 750.0, HouseSide);
                const double SignDistance = FMath::Min(FVector2D::Distance(FVector2D(Local), Sign),
                    FVector2D::Distance(FVector2D(Local), SignApproach));
                const double SignFade = FMath::SmoothStep(500.0, 1150.0, SignDistance);
                if (Distance <= FlatMargin || Distance >= BlendWidth || SignFade == 0)
                {
                    Heights.Add(Previous);
                    continue;
                }

                int32 Filtered = 0;
                for (int32 J = -2; J <= 2; ++J)
                    for (int32 I = -2; I <= 2; ++I)
                        Filtered += Base[SampleIndex(X + I, Y + J)] * Kernel[I + 2] * Kernel[J + 2];
                const int32 Natural = Base[SampleIndex(X, Y)];
                const double Alpha = FMath::SmoothStep(FlatMargin, BlendWidth, Distance);
                const double SoftNatural = FMath::Lerp(double(Filtered) / 256.0, double(Natural), Alpha);
                const double SoftEdge = FMath::Lerp(double(FlatHeight), SoftNatural, Alpha);
                const int32 Target = FMath::RoundToInt32(FMath::Lerp(double(Before.FindChecked({X, Y})), SoftEdge, SignFade));
                const uint16 Height = uint16(FMath::Clamp(Neutral + Target - Natural, 0, 65535));
                Heights.Add(Height);
                if (Height != Previous) ++Adjusted;
                MaxSculptDelta = FMath::Max(MaxSculptDelta, FMath::Abs(int32(Height) - Previous));
            }

        if (!Adjusted) return true;
        PlotEdit.SetHeightData(Min.X, Min.Y, Max.X, Max.Y, Heights.GetData(), Stride, true);
        PlotEdit.Flush();
        Landscape.RequestLayersContentUpdateForceAll();
        Landscape.ForceUpdateLayersContent();
        Landscape.MarkPackageDirty();

        TMap<FIntPoint, uint16> After;
        FLandscapeEditDataInterface Verification(Info, FGuid());
        Verification.GetHeightDataFast(Min.X, Min.Y, Max.X, Max.Y, After);
        if (After.Num() != Count) return false;
        int32 FlatVertices = 0;
        for (const auto& Point : Before)
        {
            const FVector Local = Plot.InverseTransformPosition(Ground.TransformPosition({double(Point.Key.X), double(Point.Key.Y), 0}));
            if (!Build.IsInsideOrOn(FVector2D(Local))) continue;
            if (After.FindChecked(Point.Key) != Point.Value) return false;
            ++FlatVertices;
        }
        UE_LOG(LogTemp, Display, TEXT("IC_HOUSE_SMOOTH_HEIGHTS Changed=%d PreservedBuildVertices=%d MaxShiftCm=%.1f"),
            Adjusted, FlatVertices, LandscapeDataAccess::GetLocalHeight(uint16(Neutral + MaxSculptDelta)) * Ground.GetScale3D().Z);
        return FlatVertices > 0;
    }
#endif
    return false;
}

bool UICBlueprintMaintenanceLibrary::RestoreLandscapeLawn(AICPlayerHouse* House, FVector Center,
    FVector2D HalfExtent, double EdgeBlend, FName GrassLayer, bool bFlattenGround)
{
#if WITH_EDITOR
    if (!IsValid(House) || House->GetWorld()->WorldType != EWorldType::Editor ||
        HalfExtent.X <= 0 || HalfExtent.Y <= 0 || EdgeBlend <= 0 || GrassLayer.IsNone()) return false;

    const FTransform Plot = House->GetPlotTransform();
    const auto PlotCells = FICHouseBuildState::GetBuildBoundsForTier(FICHouseBuildState::MaxPlotTier);
    const FBox2D PlotBounds(FVector2D(PlotCells.Min)*FICHouseBuildState::CellSize,
        FVector2D(PlotCells.Max)*FICHouseBuildState::CellSize);
    constexpr int32 Neutral = 32768;
    const FName EditName(TEXT("Former House Lawn"));
    for (TActorIterator<ALandscape> It(House->GetWorld()); It; ++It)
    {
        ALandscape& Landscape = **It;
        auto* Info = Landscape.GetLandscapeInfo();
        FIntRect Extent;
        if (!Info || !Landscape.HasLayersContent() || !Info->GetLandscapeExtent(Extent)) continue;
        const FTransform Ground = Landscape.LandscapeActorToWorld();
        const FVector2D Patch = HalfExtent+FVector2D(EdgeBlend);
        FBox Scan(ForceInit);
        for (const double X : {-Patch.X, Patch.X})
            for (const double Y : {-Patch.Y, Patch.Y})
                Scan += Ground.InverseTransformPosition(Center + FVector(X,Y,0));
        const FIntPoint Min(FMath::FloorToInt(Scan.Min.X), FMath::FloorToInt(Scan.Min.Y));
        const FIntPoint Max(FMath::CeilToInt(Scan.Max.X), FMath::CeilToInt(Scan.Max.Y));
        if (Min.X < Extent.Min.X || Min.Y < Extent.Min.Y || Max.X > Extent.Max.X || Max.Y > Extent.Max.Y) continue;

        TArray<ULandscapeLayerInfoObject*> OtherLayers;
        ULandscapeLayerInfoObject* Grass = nullptr;
        for (const auto& Entry : Info->Layers)
        {
            auto* Layer = Entry.LayerInfoObj.Get();
            if (!Layer || Layer == ALandscape::VisibilityLayer) continue;
            if (Layer->GetLayerName() == GrassLayer) Grass = Layer;
            else if (Layer->GetBlendMethod() == ELandscapeTargetLayerBlendMethod::FinalWeightBlending) OtherLayers.Add(Layer);
        }
        if (!Grass) continue;
        auto* Layer = Landscape.GetEditLayer(EditName);
        if (!Layer) Layer = Landscape.GetEditLayer(Landscape.CreateLayer(EditName));
        if (!Layer) return false;
        // The lawn restoration must win over legacy paving outside the current plot.
        // Inside the plot the mask below is zero, so construction paint remains visible.
        const int32 LayerIndex=Landscape.GetLayerIndex(Layer->GetGuid());
        const int32 TopIndex=Landscape.GetEditLayers().Num()-1;
        if (LayerIndex!=TopIndex && !Landscape.ReorderLayer(LayerIndex,TopIndex)) return false;
        Layer->AddOrUpdateWeightmapAllocationLayerBlend(Grass,false,true);
        const int32 Stride = Max.X-Min.X+1;
        const int32 Count = Stride*(Max.Y-Min.Y+1);
        FLandscapeEditDataInterface Read(Info, FGuid());
        FLandscapeEditDataInterface Edit(Info, Layer->GetGuid());
        TMap<FIntPoint, uint16> Before, OldDelta;
        Read.GetHeightDataFast(Min.X, Min.Y, Max.X, Max.Y, Before);
        Edit.GetHeightDataFast(Min.X, Min.Y, Max.X, Max.Y, OldDelta);
        if (Before.Num() != Count || OldDelta.Num() != Count) return false;

        const int32 Target = LandscapeDataAccess::GetTexHeight(Ground.InverseTransformPosition(Center).Z);
        TArray<uint16> Heights;
        TArray<uint8> Paint;
        Heights.Reserve(Count);
        Paint.Reserve(Count);
        for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
            for (int32 X = Min.X; X <= Max.X; ++X)
            {
                const FVector At = Ground.TransformPosition({double(X),double(Y),0});
                const FIntPoint Vertex(X,Y);
                const FVector2D Offset((At-Center).GetAbs());
                const double Edge = FMath::Max(Offset.X-HalfExtent.X, Offset.Y-HalfExtent.Y);
                const FVector2D PlotPoint(Plot.InverseTransformPosition(At));
                const double PlotGap = FVector2D::Distance(PlotBounds.GetClosestPointTo(PlotPoint),PlotPoint);
                const double Strength = (1.-FMath::SmoothStep(0.,EdgeBlend,Edge))*FMath::SmoothStep(20.,220.,PlotGap);
                Heights.Add(bFlattenGround ? uint16(FMath::Clamp(int32(OldDelta.FindChecked(Vertex))+
                    FMath::RoundToInt((Target-int32(Before.FindChecked(Vertex)))*Strength), 0, 65535)) : uint16(Neutral));
                Paint.Add(uint8(FMath::RoundToInt(255.*Strength)));
            }
        Edit.SetHeightData(Min.X, Min.Y, Max.X, Max.Y, Heights.GetData(), Stride, true);
        for (auto* Other : OtherLayers)
        {
            Layer->AddOrUpdateWeightmapAllocationLayerBlend(Other, true, true);
            Edit.SetAlphaData(Other, Min.X, Min.Y, Max.X, Max.Y, Paint.GetData(), Stride);
        }
        Edit.SetAlphaData(Grass, Min.X, Min.Y, Max.X, Max.Y, Paint.GetData(), Stride);
        Edit.Flush();
        Landscape.RequestLayersContentUpdateForceAll();
        Landscape.ForceUpdateLayersContent();
        Landscape.MarkPackageDirty();
        return true;
    }
#endif
    return false;
}
