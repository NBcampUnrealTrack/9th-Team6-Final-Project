// 플레이어 집에 놓인 텃밭과 관련 배치 상태를 관리합니다.
// 집의 설치 위치와 농사에 쓰는 작물 구역이 맞게 이어지도록 합니다.

#include "Life/World/ICPlayerHouse.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "FoliageInstancedStaticMeshComponent.h"
#include "InstancedFoliageActor.h"

namespace
{
const FName ClearWithPlot(TEXT("HouseClearOnExpansion"));
const FVector BuriedFoliage(0, 0, -7000);

bool IsLandscapePlant(const UStaticMeshComponent& Component)
{
    const UStaticMesh* Mesh = Component.GetStaticMesh();
    if (!Mesh) return false;

    const FString Name = Mesh->GetName();
    for (const TCHAR* Plant : {TEXT("Tree"), TEXT("Oak"), TEXT("Pine"), TEXT("Palm"), TEXT("Bush"),
        TEXT("Shrub"), TEXT("Fern"), TEXT("Sapling"), TEXT("Bamboo"), TEXT("TallGrass")})
        if (Name.Contains(Plant, ESearchCase::IgnoreCase)) return true;
    return false;
}
}

void AICPlayerHouse::FindPlotPlants(ULevel* Level, UWorld* World)
{
    if (!Level || World != GetWorld() || !DisplayedBuildBounds.bIsValid) return;

    const FTransform Plot = GetPlotTransform();
    const FBox2D Full = GetPlotSizeCm(FICHouseBuildState::MaxPlotTier);
    FBox Search(ForceInit);
    for (double X : {Full.Min.X, Full.Max.X})
        for (double Y : {Full.Min.Y, Full.Max.Y})
            for (double Z : {-350., 2200.})
                Search += Plot.TransformPosition({X, Y, Z});

    PlotPlants.RemoveAll([](const FPlotPlant& Plant) { return !Plant.Actor.IsValid(); });
    PlotFoliage.RemoveAll([](const FPlotFoliageInstance& Plant) { return !Plant.Component.IsValid(); });

    for (AActor* Actor : Level->Actors)
    {
        if (!IsValid(Actor) || Actor == this || Actor == HousePoint || Actor->IsOwnedBy(this)) continue;

        const bool bTagged = Actor->ActorHasTag(ClearWithPlot);
        const FVector Root = Actor->GetActorLocation();
        const USceneComponent* PlantRoot = Actor->GetRootComponent();
        if (!bTagged && !Search.IsInsideOrOn(Root) && !Actor->IsA<AInstancedFoliageActor>() &&
            (!PlantRoot || !PlantRoot->Bounds.GetBox().Intersect(Search))) continue;

        bool bHasInstancedMesh = false;
        bool bHasPlantMesh = false;
        for (auto* Mesh : TInlineComponentArray<UStaticMeshComponent*>(Actor))
        {
            auto* Instances = Cast<UInstancedStaticMeshComponent>(Mesh);
            if (!Instances)
            {
                bHasPlantMesh |= IsLandscapePlant(*Mesh);
                continue;
            }
            bHasInstancedMesh = true;
            if ((!Instances->IsA<UFoliageInstancedStaticMeshComponent>() && !IsLandscapePlant(*Mesh) && !bTagged) ||
                !Instances->Bounds.GetBox().Intersect(Search)) continue;

            for (int32 Index : Instances->GetInstancesOverlappingBox(Search))
            {
                FTransform Transform;
                if (!Instances->GetInstanceTransform(Index, Transform, true)) continue;
                const FVector2D Position(Plot.InverseTransformPosition(Transform.GetLocation()));
                if (!Full.IsInsideOrOn(Position) || PlotFoliage.ContainsByPredicate([Instances, Index](const FPlotFoliageInstance& Plant)
                    { return Plant.Component.Get() == Instances && Plant.Index == Index; })) continue;

                PlotFoliage.Add({Instances, Index, Transform, Position});
            }
        }

        if (!bHasInstancedMesh && (bTagged || bHasPlantMesh) && Search.IsInsideOrOn(Root))
        {
            const FVector2D Position(Plot.InverseTransformPosition(Root));
            if (Full.IsInsideOrOn(Position) && !PlotPlants.ContainsByPredicate([Actor](const FPlotPlant& Plant)
                { return Plant.Actor.Get() == Actor; }))
                PlotPlants.Add({Actor, Position, Actor->IsHidden(), Actor->GetActorEnableCollision()});
        }
    }
    UpdatePlotPlants(DisplayedBuildBounds);
}

void AICPlayerHouse::UpdatePlotPlants(const FBox2D& OpenBounds, bool bRestoreAll)
{
    for (auto& Plant : PlotPlants)
    {
        auto* Actor = Plant.Actor.Get();
        const bool bClear = !bRestoreAll && OpenBounds.IsInsideOrOn(Plant.PlotPosition);
        if (!Actor || bClear == Plant.bCleared) continue;
        Actor->SetActorHiddenInGame(bClear || Plant.bWasHidden);
        Actor->SetActorEnableCollision(!bClear && Plant.bHadCollision);
        Plant.bCleared = bClear;
    }

    for (auto& Plant : PlotFoliage)
    {
        auto* Instances = Plant.Component.Get();
        const bool bClear = !bRestoreAll && OpenBounds.IsInsideOrOn(Plant.PlotPosition);
        if (!Instances || bClear == Plant.bCleared) continue;

        FTransform Buried = Plant.Original;
        Buried.AddToTranslation(BuriedFoliage);
        FTransform Current;
        // HISM indices are valid while the painted instance remains in its original slot.
        if (Instances->GetInstanceTransform(Plant.Index, Current, true) &&
            Current.Equals(Plant.bCleared ? Buried : Plant.Original, .1) &&
            Instances->UpdateInstanceTransform(Plant.Index, bClear ? Buried : Plant.Original, true, true, true))
            Plant.bCleared = bClear;
    }
}
