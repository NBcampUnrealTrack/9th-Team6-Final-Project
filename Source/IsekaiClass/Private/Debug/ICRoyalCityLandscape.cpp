// 왕도 지형과 주변 배치를 에디터에서 정비합니다.
// 정해진 레벨과 영역을 대상으로 길·지형·충돌에 관련된 작업을 수행합니다.

#include "Debug/ICRoyalCityLandscape.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetCompilingManager.h"
#include "Components/BoxComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "FoliageType_InstancedStaticMesh.h"
#include "InstancedFoliageActor.h"
#include "Landscape.h"
#include "LandscapeComponent.h"
#include "LandscapeDataAccess.h"
#include "LandscapeEdit.h"
#include "LandscapeEditLayer.h"
#include "LandscapeHeightfieldCollisionComponent.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Materials/MaterialExpressionNamedReroute.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationData.h"
#include "NavigationSystem.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"

namespace
{
double InsideDistance(const TArray<FVector2D>& Points, const FVector2D& Position)
{
    bool bInside = false;
    double Nearest = TNumericLimits<double>::Max();
    for (int32 I = 0, J = Points.Num() - 1; I < Points.Num(); J = I++)
    {
        const auto& A = Points[J];
        const auto& B = Points[I];
        if ((A.Y > Position.Y) != (B.Y > Position.Y) &&
            Position.X < A.X + (Position.Y - A.Y) * (B.X - A.X) / (B.Y - A.Y))
            bInside = !bInside;

        const FVector2D Edge = B - A;
        const double EdgeSize = Edge.SizeSquared();
        if (EdgeSize <= UE_SMALL_NUMBER) continue;
        const double Along = FMath::Clamp(FVector2D::DotProduct(Position - A, Edge) / EdgeSize, 0., 1.);
        Nearest = FMath::Min(Nearest, FVector2D::DistSquared(Position, A + Edge * Along));
    }
    return bInside ? FMath::Sqrt(Nearest) : 0.;
}

void ClearPlantedFoliage(ALandscape& Landscape, const TArray<FICRoyalCityParcel>& Parcels)
{
    auto* FoliageActor = AInstancedFoliageActor::GetInstancedFoliageActorForLevel(Landscape.GetLevel());
    if (!FoliageActor) return;
    int32 Removed = 0;
    FoliageActor->Modify();
    FoliageActor->ForEachFoliageInfo([&Parcels, &Removed](UFoliageType*, FFoliageInfo& Info)
    {
        const auto* Component = Info.GetComponent();
        if (!Component) return true;
        TArray<int32> Instances;
        for (int32 Index = 0; Index < Component->GetInstanceCount(); ++Index)
        {
            FTransform Transform;
            if (!Component->GetInstanceTransform(Index, Transform, true)) continue;
            if (Parcels.ContainsByPredicate([&](const FICRoyalCityParcel& Parcel)
                { return InsideDistance(Parcel.Boundary, FVector2D(Transform.GetLocation())) > 180.; }))
                Instances.Add(Index);
        }
        if (Instances.Num()) Info.RemoveInstances(Instances, true);
        Removed += Instances.Num();
        return true;
    });
    if (Removed) FoliageActor->MarkPackageDirty();
    UE_LOG(LogTemp, Display, TEXT("IC_R5_CITY_FOLIAGE Removed=%d"), Removed);
}
}
#endif

ULandscapeLayerInfoObject* UICRoyalCityLandscape::CreateCityLayerInfo(const FString& PackagePath, FName LayerName)
{
#if WITH_EDITOR
    if (!FPackageName::IsValidLongPackageName(PackagePath) || LayerName.IsNone()) return nullptr;
    const FString AssetName = FPackageName::GetLongPackageAssetName(PackagePath);
    if (auto* Existing = LoadObject<ULandscapeLayerInfoObject>(nullptr, *(PackagePath + TEXT(".") + AssetName), nullptr, LOAD_NoWarn))
        return Existing->GetLayerName() == LayerName ? Existing : nullptr;
    auto* Package = CreatePackage(*PackagePath);
    auto* Asset = NewObject<ULandscapeLayerInfoObject>(Package, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
    Asset->SetLayerName(LayerName, false);
    Asset->SetBlendMethod(ELandscapeTargetLayerBlendMethod::None, false);
    FAssetRegistryModule::AssetCreated(Asset);
    Package->MarkPackageDirty();
    return Asset;
#else
    return nullptr;
#endif
}

int32 UICRoyalCityLandscape::RemovePlacementFoliage(UInstancedStaticMeshComponent* Component,
    const TArray<int32>& Indices, const TArray<FVector>& ExpectedWorldLocations)
{
#if WITH_EDITOR
    auto* Owner = Component ? Cast<AInstancedFoliageActor>(Component->GetOwner()) : nullptr;
    if (!Owner || Indices.Num() != ExpectedWorldLocations.Num()) return -1;
    TSet<int32> Unique;
    for (int32 I = 0; I < Indices.Num(); ++I)
    {
        FTransform Transform;
        if (Unique.Contains(Indices[I]) || !Component->GetInstanceTransform(Indices[I], Transform, true) ||
            !Transform.GetLocation().Equals(ExpectedWorldLocations[I], 0.1)) return -1;
        Unique.Add(Indices[I]);
    }
    int32 Removed = -1;
    Owner->ForEachFoliageInfo([&](UFoliageType*, FFoliageInfo& Info)
    {
        if (Info.GetComponent() != Component) return true;
        Owner->Modify();
        Component->Modify();
        if (Indices.Num()) Info.RemoveInstances(Indices, true);
        Removed = Indices.Num();
        if (Removed) Owner->MarkPackageDirty();
        return false;
    });
    return Removed;
#else
    return -1;
#endif
}

bool UICRoyalCityLandscape::RegisterPaintLayer(ALandscape* Landscape, ULandscapeLayerInfoObject* LayerInfo)
{
#if WITH_EDITOR
    if (!Landscape || !LayerInfo || LayerInfo->GetLayerName().IsNone()) return false;
    auto* Info = Landscape->GetLandscapeInfo();
    if (!Info) return false;
    const FName Name = LayerInfo->GetLayerName();
    if (!Landscape->RetrieveTargetLayerNamesFromMaterials().Contains(Name)) return false;
    if (Landscape->HasTargetLayer(Name))
    {
        const auto* Existing = Landscape->GetTargetLayers().Find(Name);
        if (!Existing) return false;
        if (Existing->LayerInfoObj) return Existing->LayerInfoObj == LayerInfo;
        Landscape->Modify();
        if (!Landscape->UpdateTargetLayer(Name, FLandscapeTargetLayerSettings(LayerInfo))) return false;
        Info->UpdateLayerInfoMap(Landscape, true);
        Landscape->MarkPackageDirty();
        return Landscape->HasTargetLayer(LayerInfo);
    }
    Landscape->Modify();
    Landscape->AddTargetLayer(Name, FLandscapeTargetLayerSettings(LayerInfo));
    Info->UpdateLayerInfoMap(Landscape, true);
    Landscape->MarkPackageDirty();
    return Landscape->HasTargetLayer(LayerInfo);
#else
    return false;
#endif
}

UMaterialExpression* UICRoyalCityLandscape::GetPaintRerouteInput(UMaterialExpression* Expression, int32& OutputIndex)
{
    OutputIndex = INDEX_NONE;
#if WITH_EDITOR
    const auto* Usage = Cast<UMaterialExpressionNamedRerouteUsage>(Expression);
    if (!Usage || !Usage->Declaration) return nullptr;
    OutputIndex = Usage->Declaration->Input.OutputIndex;
    return Usage->Declaration->Input.Expression;
#else
    return nullptr;
#endif
}

FString UICRoyalCityLandscape::ExportTerrainSamples(ALandscape* Landscape, const FString& OutputDirectory)
{
#if WITH_EDITOR
    FIntRect Extent;
    auto* Info = Landscape ? Landscape->GetLandscapeInfo() : nullptr;
    if (!Info || !Info->GetLandscapeExtent(Extent)) return {};
    const int32 Width = Extent.Width() + 1;
    const int32 Height = Extent.Height() + 1;
    if (Width < 2 || Width > 4097 || Height < 2 || Height > 4097) return {};
    FLandscapeEditDataInterface Read(Info, FGuid());
    TArray<uint16> SourceHeights;
    SourceHeights.SetNumZeroed(Width * Height);
    Read.GetHeightDataFast(Extent.Min.X, Extent.Min.Y, Extent.Max.X, Extent.Max.Y, SourceHeights.GetData(), Width);
    const auto Bytes = MakeArrayView(reinterpret_cast<const uint8*>(SourceHeights.GetData()), SourceHeights.Num() * sizeof(uint16));
    if (!FFileHelper::SaveArrayToFile(Bytes, *(OutputDirectory / TEXT("height.u16")))) return {};

    FString Layers;
    for (const auto& Entry : Info->Layers)
    {
        auto* Layer = Entry.LayerInfoObj.Get();
        if (!Layer) continue;
        TArray<uint8> Weights;
        Weights.SetNumZeroed(Width * Height);
        Read.GetWeightDataFast(Layer, Extent.Min.X, Extent.Min.Y, Extent.Max.X, Extent.Max.Y, Weights.GetData(), Width);
        const FString Filename = FString::Printf(TEXT("layer_%s.u8"), *FPaths::MakeValidFileName(Layer->GetLayerName().ToString()));
        if (!FFileHelper::SaveArrayToFile(Weights, *(OutputDirectory / Filename))) return {};
        if (!Layers.IsEmpty()) Layers += TEXT(",");
        Layers += FString::Printf(TEXT("\"%s\""), *Filename);
    }
    const FTransform Form = Landscape->LandscapeActorToWorld();
    const FVector Origin = Form.TransformPosition({double(Extent.Min.X), double(Extent.Min.Y), 0});
    const FVector X = Form.TransformVector({1, 0, 0});
    const FVector Y = Form.TransformVector({0, 1, 0});
    return FString::Printf(TEXT("{\"size\":[%d,%d],\"origin\":[%.8f,%.8f,%.8f],\"x\":[%.8f,%.8f],\"y\":[%.8f,%.8f],\"z_scale\":%.8f,\"layers\":[%s]}"),
        Width, Height, Origin.X, Origin.Y, Origin.Z, X.X, X.Y, Y.X, Y.Y, Form.GetScale3D().Z / 128., *Layers);
#else
    return {};
#endif
}

int32 UICRoyalCityLandscape::PrepareCityParcels(ALandscape* Landscape, ULandscapeLayerInfoObject* Paving,
    const TArray<FICRoyalCityParcel>& Parcels)
{
#if WITH_EDITOR
    FIntRect Extent;
    auto* Info = Landscape ? Landscape->GetLandscapeInfo() : nullptr;
    if (!Info || !Paving || !Parcels.Num() || !Info->GetLandscapeExtent(Extent)) return 0;
    const FTransform Transform = Landscape->LandscapeActorToWorld();
    FBox2D Bounds(ForceInit);
    for (const auto& Parcel : Parcels)
    {
        if (Parcel.Boundary.Num() < 3 || Parcel.GradeBlendCm <= 0 || Parcel.GradeOrigin.ContainsNaN() || Parcel.GradeSlope.ContainsNaN()) return 0;
        for (const FVector2D Vertex : Parcel.Boundary)
        {
            if (Vertex.ContainsNaN()) return 0;
            Bounds += FVector2D(Transform.InverseTransformPosition(FVector(Vertex, 0)));
        }
    }
    const FIntPoint Min(FMath::FloorToInt(Bounds.Min.X), FMath::FloorToInt(Bounds.Min.Y));
    const FIntPoint Max(FMath::CeilToInt(Bounds.Max.X), FMath::CeilToInt(Bounds.Max.Y));
    if (Min.X < Extent.Min.X || Min.Y < Extent.Min.Y || Max.X > Extent.Max.X || Max.Y > Extent.Max.Y) return 0;
    const int32 Stride = Max.X - Min.X + 1;
    const int32 Size = Stride * (Max.Y - Min.Y + 1);
    TArray<uint16> Original;
    Original.Init(32768, Size);
    TArray<uint8> Protected;
    Protected.Init(0, Size);
    {
        FLandscapeEditDataInterface Read(Info, FGuid());
        Read.GetHeightDataFast(Min.X, Min.Y, Max.X, Max.Y, Original.GetData(), Stride);
        for (const auto& Entry : Info->Layers)
        {
            const auto* Layer = Entry.LayerInfoObj.Get();
            if (!Layer || (Layer->GetLayerName() != TEXT("L02") && Layer->GetLayerName() != TEXT("L03"))) continue;
            TArray<uint8> Road;
            Road.Init(0, Size);
            Read.GetWeightDataFast(Entry.LayerInfoObj.Get(), Min.X, Min.Y, Max.X, Max.Y, Road.GetData(), Stride);
            for (int32 Index = 0; Index < Size; ++Index) Protected[Index] = FMath::Max(Protected[Index], Road[Index]);
        }
    }

    const bool bLayered = Landscape->HasLayersContent();
    const FName EditName(TEXT("R5 Royal City"));
    if (bLayered && Landscape->GetEditLayer(EditName)) return 0;
    Landscape->Modify();
    const FName LayerName = Paving->GetLayerName();
    const FLandscapeTargetLayerSettings LayerSettings(Paving);
    if (Landscape->HasTargetLayer(LayerName)) Landscape->UpdateTargetLayer(LayerName, LayerSettings);
    else Landscape->AddTargetLayer(LayerName, LayerSettings);
    Info->UpdateLayerInfoMap(Landscape, true);

    FGuid EditGuid;
    if (bLayered)
    {
        auto* EditLayer = Landscape->GetEditLayer(Landscape->CreateLayer(EditName));
        if (!EditLayer) return 0;
        EditGuid = EditLayer->GetGuid();
    }

    TArray<uint16> Heights;
    TArray<uint8> Weights;
    Heights.SetNumUninitialized(Size);
    Weights.Init(0, Size);
    int32 Painted = 0;
    for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
        for (int32 X = Min.X; X <= Max.X; ++X)
        {
            const int32 Index = (Y - Min.Y) * Stride + X - Min.X;
            const FVector World = Transform.TransformPosition({double(X), double(Y), 0});
            int32 Shift = 0;
            for (const auto& Parcel : Parcels)
            {
                if (Protected[Index] > 0) break;
                const double Inside = InsideDistance(Parcel.Boundary, FVector2D(World));
                if (Inside <= 0.) continue;
                const double Z = Parcel.GradeOrigin.Z + FVector2D::DotProduct(FVector2D(World - Parcel.GradeOrigin), Parcel.GradeSlope);
                const uint16 Target = LandscapeDataAccess::GetTexHeight(Transform.InverseTransformPosition(FVector(World.X, World.Y, Z)).Z);
                Shift = FMath::RoundToInt((int32(Target) - Original[Index]) * FMath::SmoothStep(0., Parcel.GradeBlendCm, Inside));
                Weights[Index] = uint8(FMath::RoundToInt(FMath::SmoothStep(90., 380., Inside) * 255.));
                Painted += Weights[Index] > 0;
                break;
            }
            Heights[Index] = uint16(FMath::Clamp((bLayered ? 32768 : Original[Index]) + Shift, 0, 65535));
        }
    if (!Painted) return 0;

    FLandscapeEditDataInterface Edit(Info, EditGuid);
    Edit.SetHeightData(Min.X, Min.Y, Max.X, Max.Y, Heights.GetData(), Stride, true);
    Edit.SetAlphaData(Paving, Min.X, Min.Y, Max.X, Max.Y, Weights.GetData(), Stride,
        ELandscapeLayerPaintingRestriction::None, false, false);
    Edit.Flush();
    if (bLayered)
    {
        Landscape->RequestLayersContentUpdateForceAll();
        Landscape->ForceUpdateLayersContent();
    }
    Landscape->MarkPackageDirty();
    ClearPlantedFoliage(*Landscape, Parcels);
    UE_LOG(LogTemp, Display, TEXT("IC_R5_CITY_PAINT Layer=%s Parcels=%d Vertices=%d"), *LayerName.ToString(), Parcels.Num(), Painted);
    return Painted;
#else
    return 0;
#endif
}

bool UICRoyalCityLandscape::UpdateCityGrading(ALandscape* Landscape, const FString& OriginalHeightFile, const FString& GradedHeightFile,
    FName EditLayerName)
{
#if WITH_EDITOR
    auto* Info = Landscape ? Landscape->GetLandscapeInfo() : nullptr;
    FIntRect Extent;
    if (!Info || !Info->GetLandscapeExtent(Extent)) return false;

    const int32 Width = Extent.Width() + 1;
    const int32 Height = Extent.Height() + 1;
    const int32 Count = Width * Height;
    TArray<uint8> OriginalBytes, GradedBytes;
    if (!FFileHelper::LoadFileToArray(OriginalBytes, *OriginalHeightFile) || OriginalBytes.Num() != Count * sizeof(uint16) ||
        !FFileHelper::LoadFileToArray(GradedBytes, *GradedHeightFile) || GradedBytes.Num() != Count * sizeof(uint16)) return false;
    const auto* Original = reinterpret_cast<const uint16*>(OriginalBytes.GetData());
    const auto* Graded = reinterpret_cast<const uint16*>(GradedBytes.GetData());

    TArray<uint16> Current;
    Current.SetNumUninitialized(Count);
    FLandscapeEditDataInterface Read(Info, FGuid());
    Read.GetHeightDataFast(Extent.Min.X, Extent.Min.Y, Extent.Max.X, Extent.Max.Y, Current.GetData(), Width);

    FIntPoint Min(Extent.Max), Max(Extent.Min);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        if (Graded[Index] == Current[Index]) continue;
        const FIntPoint Point = Extent.Min + FIntPoint(Index % Width, Index / Width);
        Min = Min.ComponentMin(Point);
        Max = Max.ComponentMax(Point);
    }
    if (Max.X < Min.X || Max.Y < Min.Y) return true;

    const bool bLayered = Landscape->HasLayersContent();
    FGuid Guid;
    if (bLayered)
    {
        const FName LayerName = EditLayerName.IsNone() ? FName(TEXT("R5 Royal City")) : EditLayerName;
        const auto* Layer = Landscape->GetEditLayer(LayerName);
        if (!Layer && !EditLayerName.IsNone())
        {
            Landscape->Modify();
            Layer = Landscape->GetEditLayer(Landscape->CreateLayer(LayerName));
        }
        if (!Layer) return false;
        Guid = Layer->GetGuid();
    }
    const int32 Stride = Max.X - Min.X + 1;
    TArray<uint16> NewHeights;
    NewHeights.Reserve(Stride * (Max.Y - Min.Y + 1));
    for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
        for (int32 X = Min.X; X <= Max.X; ++X)
        {
            const int32 Index = (Y - Extent.Min.Y) * Width + X - Extent.Min.X;
            const int32 HeightValue = bLayered ? 32768 + int32(Graded[Index]) - Original[Index] : Graded[Index];
            NewHeights.Add(uint16(FMath::Clamp(HeightValue, 0, 65535)));
        }

    Landscape->Modify();
    FLandscapeEditDataInterface Edit(Info, Guid);
    Edit.SetHeightData(Min.X, Min.Y, Max.X, Max.Y, NewHeights.GetData(), Stride, true);
    Edit.Flush();
    if (bLayered)
    {
        Landscape->RequestLayersContentUpdateForceAll();
        Landscape->ForceUpdateLayersContent();
    }
    Landscape->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}

void UICRoyalCityLandscape::FinishCityAssetCompilation()
{
#if WITH_EDITOR
    FAssetCompilingManager::Get().FinishAllCompilation();
#endif
}

bool UICRoyalCityLandscape::FitMeadowMeshCollision(UStaticMesh* Mesh, bool bTree)
{
#if WITH_EDITOR
    auto* Body = Mesh ? Mesh->GetBodySetup() : nullptr;
    if (!Body) return false;
    Mesh->Modify();
    Body->Modify();
    Body->AggGeom.EmptyElements();
    Body->CollisionTraceFlag = CTF_UseComplexAsSimple;
    if (bTree)
    {
        const auto* Render = Mesh->GetRenderData();
        if (!Render || !Render->LODResources.Num()) return false;
        const FStaticMeshLODResources& Lod = Render->LODResources[0];
        const FIndexArrayView Indices = Lod.IndexBuffer.GetArrayView();
        const auto& Positions = Lod.VertexBuffers.PositionVertexBuffer;
        const auto& Materials = Mesh->GetStaticMaterials();
        TArray<const FStaticMeshSection*> BarkSections;
        for (const auto& Section : Lod.Sections)
        {
            if (!Materials.IsValidIndex(Section.MaterialIndex)) continue;
            const FStaticMaterial& Slot = Materials[Section.MaterialIndex];
            const FString Name = Slot.MaterialSlotName.ToString() + GetNameSafe(Slot.MaterialInterface.Get());
            if (Name.Contains(TEXT("Bark")) || Name.Contains(TEXT("Trunk")) || Name.Contains(TEXT("Wood")))
                BarkSections.Add(&Section);
        }
        if (BarkSections.IsEmpty())
            for (const auto& Section : Lod.Sections) BarkSections.Add(&Section);

        const FBox Bounds = Mesh->GetBoundingBox();
        auto CrossSection = [&](double Height, const FVector2D& ExpectedCenter, bool bFilter)
        {
            TArray<FVector2D> Points;
            for (const auto* Section : BarkSections)
            {
                for (uint32 Index = Section->FirstIndex; Index + 2 < Section->FirstIndex + Section->NumTriangles * 3; Index += 3)
                {
                    const FVector P[3] = {
                        FVector(Positions.VertexPosition(Indices[Index])),
                        FVector(Positions.VertexPosition(Indices[Index + 1])),
                        FVector(Positions.VertexPosition(Indices[Index + 2]))
                    };
                    for (int32 Edge = 0; Edge < 3; ++Edge)
                    {
                        const auto& A = P[Edge];
                        const auto& B = P[(Edge + 1) % 3];
                        if ((A.Z > Height) == (B.Z > Height)) continue;
                        const FVector2D Point(FMath::Lerp(A, B, (Height-A.Z)/(B.Z-A.Z)));
                        if (!bFilter || FVector2D::DistSquared(Point, ExpectedCenter) < FMath::Square(160.))
                            Points.Add(Point);
                    }
                }
            }
            if (Points.IsEmpty()) return FVector(ExpectedCenter.X, ExpectedCenter.Y, 14.);
            TArray<double> Xs, Ys, Radii;
            for (const auto& Point : Points)
            {
                Xs.Add(Point.X);
                Ys.Add(Point.Y);
            }
            Xs.Sort();
            Ys.Sort();
            const FVector2D Center(Xs[Xs.Num()/2], Ys[Ys.Num()/2]);
            for (const auto& Point : Points) Radii.Add((Point-Center).Size());
            Radii.Sort();
            const double Radius = Radii[FMath::FloorToInt((Radii.Num()-1)*.82)] * 1.04;
            return FVector(Center.X, Center.Y, FMath::Clamp(Radius, 5., 120.));
        };
        const double Span = Bounds.GetSize().Z;
        const double Low = Bounds.Min.Z + FMath::Clamp(Span*.035, 15., 65.);
        const double High = FMath::Min(Bounds.Max.Z, Bounds.Min.Z + FMath::Clamp(Span*.28, 150., 510.));
        const FVector Lower = CrossSection(Low, FVector2D(Bounds.GetCenter()), false);
        const FVector Upper = CrossSection((Low+High)*.5, FVector2D(Lower), true);
        const FVector A(Lower.X, Lower.Y, Bounds.Min.Z + 8.);
        const FVector B(Upper.X, Upper.Y, High);
        const FVector Axis = B-A;
        FKSphylElem Capsule;
        Capsule.Radius = (Lower.Z+Upper.Z)*.5;
        Capsule.Length = FMath::Max(0., Axis.Size()-Capsule.Radius);
        Capsule.Center = (A+B)*.5;
        Capsule.Rotation = FRotationMatrix::MakeFromZ(Axis.GetSafeNormal()).Rotator();
        Body->AggGeom.SphylElems.Add(Capsule);
        Body->CollisionTraceFlag = CTF_UseSimpleAsComplex;
        UE_LOG(LogTemp, Display, TEXT("IC_R03_TRUNK %s radius=%.1f height=%.1f"), *Mesh->GetName(), Capsule.Radius, Axis.Size());
    }
    Body->InvalidatePhysicsData();
    Body->CreatePhysicsMeshes();
    Mesh->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}

FString UICRoyalCityLandscape::RefineMeadowCollision(ULevel* Level, const TMap<UStaticMesh*, UStaticMesh*>& Replacements)
{
#if WITH_EDITOR
    if (!Level || Replacements.IsEmpty()) return {};
    int32 SolidActors = 0, DisabledActors = 0, SolidInstances = 0, DecorativeInstances = 0;
    for (AActor* Actor : Level->Actors)
    {
        if (!Actor || Actor->IsA<ALandscapeProxy>() || Actor->IsA<AInstancedFoliageActor>()) continue;
        if (auto* MeshActor = Cast<AStaticMeshActor>(Actor))
        {
            auto* Component = MeshActor->GetStaticMeshComponent();
            if (auto* Replacement = Replacements.FindRef(Component->GetStaticMesh()))
            {
                MeshActor->Modify();
                Component->Modify();
                Component->SetStaticMesh(Replacement);
                Component->SetCollisionProfileName(TEXT("BlockAll"));
                ++SolidActors;
                continue;
            }
        }
        TInlineComponentArray<UPrimitiveComponent*> Primitives(Actor);
        if (!Primitives.ContainsByPredicate([](const UPrimitiveComponent* Component)
            { return Component->GetCollisionEnabled() != ECollisionEnabled::NoCollision; })) continue;
        Actor->Modify();
        Actor->SetActorEnableCollision(false);
        ++DisabledActors;
    }
    auto* Foliage = AInstancedFoliageActor::GetInstancedFoliageActorForLevel(Level);
    if (Foliage)
    {
        Foliage->Modify();
        const auto FoliageTypes = Foliage->GetAllInstancesFoliageType();
        for (const auto& Entry : FoliageTypes)
        {
            auto* Type = Entry.Key;
            auto* Info = Entry.Value;
            if (!Info || !Info->GetComponent()) continue;
            auto* Source = Cast<UStaticMesh>(Type->GetSource());
            auto* Replacement = Replacements.FindRef(Source);
            const FName Profile = Replacement ? FName(TEXT("BlockAll")) : FName(TEXT("NoCollision"));
            const int32 Count = Info->GetComponent()->GetInstanceCount();
            if (Type->GetOutermost() == Level->GetOutermost())
            {
                Type->Modify();
                Type->BodyInstance.SetCollisionProfileName(Profile);
                if (Replacement) Type->SetSource(Replacement);
                Foliage->NotifyFoliageTypeChanged(Type, Replacement != nullptr);
                if (auto* Component = Info->GetComponent())
                {
                    Component->Modify();
                    Component->SetCollisionProfileName(Profile);
                }
            }
            else
            {
                const FString PackagePath = TEXT("/Game/IsekaiClass/World/Maps/R3_Collision/FT_R03_") + Type->GetName();
                auto* Package = CreatePackage(*PackagePath);
                auto* Local = DuplicateObject<UFoliageType>(Type, Package, FName(FPackageName::GetLongPackageAssetName(PackagePath)));
                Local->SetFlags(RF_Public | RF_Standalone);
                Local->BodyInstance.SetCollisionProfileName(Profile);
                if (Replacement) Local->SetSource(Replacement);
                FAssetRegistryModule::AssetCreated(Local);
                Package->MarkPackageDirty();
                FFoliageInfo* LocalInfo = nullptr;
                const auto* NewType = Foliage->AddFoliageType(Local, &LocalInfo);
                if (!NewType || !LocalInfo || LocalInfo == Info) return {};
                TArray<const FFoliageInstance*> Copies;
                for (const auto& Instance : Info->Instances) Copies.Add(&Instance);
                LocalInfo->AddInstances(NewType, Copies);
                if (LocalInfo->GetComponent()->GetInstanceCount() != Count) return {};
                Foliage->RemoveFoliageType(&Type, 1);
                LocalInfo->Refresh(false, true);
            }
            (Replacement ? SolidInstances : DecorativeInstances) += Count;
        }
        Foliage->MarkPackageDirty();
    }
    Level->MarkPackageDirty();
    return FString::Printf(TEXT("{\"solidActors\":%d,\"disabledActors\":%d,\"solidInstances\":%d,\"decorativeInstances\":%d}"),
        SolidActors, DisabledActors, SolidInstances, DecorativeInstances);
#else
    return {};
#endif
}

bool UICRoyalCityLandscape::RefreshCityLandscape(ALandscape* Landscape)
{
#if WITH_EDITOR
    auto* Info = Landscape ? Landscape->GetLandscapeInfo() : nullptr;
    if (!Info) return false;
    Info->UpdateAllComponentMaterialInstances(true);
    for (const auto& Component : Landscape->LandscapeComponents)
    {
        if (!Component) continue;
        Component->UpdateBounds();
        Component->MarkRenderStateDirty();
    }
    Landscape->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}

int32 UICRoyalCityLandscape::UpdateCityPaving(ALandscape* Landscape, ULandscapeLayerInfoObject* Paving, const FString& PavingFile,
    const TArray<FICRoyalCityParcel>& AdditionalFoliageClearance, FName EditLayerName)
{
#if WITH_EDITOR
    FIntRect Extent;
    auto* Info = Landscape ? Landscape->GetLandscapeInfo() : nullptr;
    if (!Info || !Paving || !Info->GetLandscapeExtent(Extent)) return 0;
    const int32 Width = Extent.Width() + 1;
    const int32 Size = Width * (Extent.Height() + 1);
    TArray<uint8> Weights;
    if (!FFileHelper::LoadFileToArray(Weights, *PavingFile) || Weights.Num() != Size) return 0;

    const FName TargetLayerName = Paving->GetLayerName();
    if (!Landscape->HasTargetLayer(TargetLayerName))
    {
        Landscape->Modify();
        Landscape->AddTargetLayer(TargetLayerName, FLandscapeTargetLayerSettings(Paving));
        Info->UpdateLayerInfoMap(Landscape, true);
    }

    TArray<uint8> PreviousWeights;
    PreviousWeights.Init(0, Size);
    {
        FLandscapeEditDataInterface Read(Info, FGuid());
        Read.GetWeightDataFast(Paving, Extent.Min.X, Extent.Min.Y, Extent.Max.X, Extent.Max.Y, PreviousWeights.GetData(), Width);
    }

    FIntPoint Min(Extent.Max), Max(Extent.Min);
    int32 Painted = 0;
    for (int32 Index = 0; Index < Size; ++Index)
    {
        Painted += Weights[Index] > 0;
        if (Weights[Index] == PreviousWeights[Index]) continue;
        const auto Position = Extent.Min + FIntPoint(Index % Width, Index / Width);
        Min = Min.ComponentMin(Position);
        Max = Max.ComponentMax(Position);
    }
    if (Min.X > Max.X || Min.Y > Max.Y)
    {
        ClearPlantedFoliage(*Landscape, AdditionalFoliageClearance);
        return Painted;
    }

    const bool bLayered = Landscape->HasLayersContent();
    FGuid Guid;
    if (bLayered)
    {
        const FName LayerName = EditLayerName.IsNone() ? FName(TEXT("R5 Royal City")) : EditLayerName;
        const auto* Layer = Landscape->GetEditLayer(LayerName);
        if (!Layer && !EditLayerName.IsNone())
        {
            Landscape->Modify();
            Layer = Landscape->GetEditLayer(Landscape->CreateLayer(LayerName));
        }
        if (!Layer) return 0;
        Guid = Layer->GetGuid();
    }
    Landscape->Modify();
    FLandscapeEditDataInterface Edit(Info, Guid);
    Edit.SetAlphaData(Paving, Min.X, Min.Y, Max.X, Max.Y,
        Weights.GetData() + (Min.Y - Extent.Min.Y) * Width + Min.X - Extent.Min.X, Width,
        ELandscapeLayerPaintingRestriction::None, false, false);
    Edit.Flush();
    if (bLayered)
    {
        Landscape->RequestLayersContentUpdateForceAll();
        Landscape->ForceUpdateLayersContent();
    }
    ClearPlantedFoliage(*Landscape, AdditionalFoliageClearance);
    Landscape->MarkPackageDirty();
    return Painted;
#else
    return 0;
#endif
}

int32 UICRoyalCityLandscape::AddCityTrees(ALandscape* Landscape, FName TreeMeshName, const TArray<FTransform>& Placements)
{
#if WITH_EDITOR
    if (!Landscape || TreeMeshName.IsNone() || Placements.IsEmpty()) return 0;
    auto* Foliage = AInstancedFoliageActor::GetInstancedFoliageActorForLevel(Landscape->GetLevel());
    auto* World = Landscape->GetWorld();
    if (!Foliage || !World) return 0;

    int32 Added = 0;
    Foliage->ForEachFoliageInfo([&](UFoliageType* Type, FFoliageInfo& Info)
    {
        auto* Component = Info.GetComponent();
        if (!Component || !Component->GetStaticMesh() || Component->GetStaticMesh()->GetFName() != TreeMeshName) return true;

        FCollisionQueryParams Query(SCENE_QUERY_STAT(ICRoyalCityTreePlacement), true, Foliage);
        Foliage->Modify();
        Info.ReserveAdditionalInstances(Type, Placements.Num());
        for (const auto& Placement : Placements)
        {
            if (Placement.ContainsNaN()) continue;
            const FVector Location = Placement.GetLocation();
            FHitResult Hit;
            if (!World->LineTraceSingleByChannel(Hit, Location + FVector(0, 0, 120), Location - FVector(0, 0, 145), ECC_Visibility, Query) ||
                Hit.GetActor() != Landscape || Hit.ImpactNormal.Z < .72 || !Cast<ULandscapeHeightfieldCollisionComponent>(Hit.GetComponent())) continue;

            FFoliageInstance Tree;
            Tree.Location = Hit.ImpactPoint - FVector(0, 0, 9);
            Tree.Rotation = Placement.Rotator();
            Tree.DrawScale3D = FVector3f(Placement.GetScale3D());
            Info.AddInstance(Type, Tree, Hit.GetComponent());
            ++Added;
        }
        if (Added) Info.Refresh(false, true);
        return false;
    });
    if (Added) Foliage->MarkPackageDirty();
    return Added;
#else
    return 0;
#endif
}

bool UICRoyalCityLandscape::BuildCityNavigation(UWorld* World, ULevel* DistrictLevel, FVector Center, FVector Extent,
    FName VolumeName, FName FolderName, bool bRebuild)
{
#if WITH_EDITOR
    auto* Navigation = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
    if (!Navigation || !DistrictLevel || Extent.GetMin() <= 0.) return false;
    const FString VolumeLabel = VolumeName.IsNone() ? TEXT("R05_City_Navigation") : VolumeName.ToString();
    ANavMeshBoundsVolume* Volume = nullptr;
    for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
    {
        if (It->GetLevel() == DistrictLevel && It->GetActorLabel() == VolumeLabel)
        {
            Volume = *It;
            break;
        }
    }
    if (!Volume)
    {
        FActorSpawnParameters Parameters;
        Parameters.OverrideLevel = DistrictLevel;
        Volume = World->SpawnActor<ANavMeshBoundsVolume>(Center, FRotator::ZeroRotator, Parameters);
        if (!Volume) return false;
        Volume->SetActorLabel(VolumeLabel);
        Volume->SetFolderPath(FolderName.IsNone() ? FName(TEXT("R05 Royal City")) : FolderName);
    }
    Volume->Modify();
    Volume->SetActorLocation(Center);
    auto* Bounds = Volume->FindComponentByClass<UBoxComponent>();
    if (!Bounds)
    {
        Bounds = NewObject<UBoxComponent>(Volume, TEXT("NavigationBounds"), RF_Transactional);
        Volume->AddInstanceComponent(Bounds);
        Bounds->SetupAttachment(Volume->GetRootComponent());
        Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Bounds->SetCanEverAffectNavigation(false);
        Bounds->RegisterComponent();
    }
    Bounds->SetBoxExtent(Extent);
    Bounds->UpdateBounds();
    Volume->PostEditChange();
    Navigation->RemoveNavigationBuildLock(ENavigationBuildLock::AsyncLoadLock, UNavigationSystemV1::ELockRemovalRebuildAction::NoRebuild);
    Navigation->OnNavigationBoundsUpdated(Volume);
    if (bRebuild)
    {
        Navigation->Build();
        for (TActorIterator<ANavigationData> It(World); It; ++It) It->EnsureBuildCompletion();
    }
    Volume->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}
