#include "ICWorldSurfaceCommandlet.h"
#include "World/ICNavigationSurface.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "Chaos/TriangleMeshImplicitObject.h"
#include "Components/StaticMeshComponent.h"
#include "Components/ChildActorComponent.h"
#include "Engine/Blueprint.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/SCS_Node.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionHandle.h"
#include "WorldPartition/WorldPartitionActorDescInstance.h"
#include "WorldPartition/WorldPartitionHelpers.h"
#include "UObject/SavePackage.h"

UICWorldSurfaceCommandlet::UICWorldSurfaceCommandlet()
{
    IsClient=false; IsServer=false; IsEditor=true; LogToConsole=true;
}

namespace
{
bool SaveChecked(UPackage* Package, UObject* Asset, const FString& BackupRoot)
{
    const FString File=FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
    const FString Backup=BackupRoot / (Package->GetName().RightChop(6)+TEXT(".uasset"));
    if(!IFileManager::Get().MakeDirectory(*FPaths::GetPath(Backup),true)||IFileManager::Get().Copy(*Backup,*File,false)!=COPY_OK)return false;
    FSavePackageArgs Args; Args.TopLevelFlags=RF_Standalone;
    return UPackage::SavePackage(Package,Asset,*File,Args);
}

// 월드 단위로 작은 칸 안의 점을 하나로 묶습니다. 칸마다 실제 원본 정점 하나를 남겨 둡니다.
void BakeSurface(UBodySetup& Body,UICNavigationSurface& Surface,const FVector& Scale,double Grid)
{
    TMap<FIntVector,int32> Cells;
    TSet<FIntVector> Used;
    for(const auto& Mesh : Body.TriMeshGeometries)
    {
        auto Add=[&](const auto& Triangles)
        {
            for(const auto& Triangle : Triangles)
            {
                FIntVector Face;
                for(int32 I=0;I<3;++I)
                {
                    // Chaos와 ExportCustomMesh의 앞면 인덱스 순서가 반대입니다.
                    const FVector P(Mesh->Particles().GetX(Triangle[2-I]));
                    const FVector Cell=P*Scale/Grid;
                    const FIntVector Key(FMath::RoundToInt(Cell.X),FMath::RoundToInt(Cell.Y),FMath::RoundToInt(Cell.Z));
                    if(const int32* Existing=Cells.Find(Key)) Face[I]=*Existing;
                    else { Face[I]=Surface.Points.Add(P); Cells.Add(Key,Face[I]); Surface.LocalBox+=P; }
                }
                if(Face.X==Face.Y||Face.Y==Face.Z||Face.X==Face.Z||Used.Contains(Face))continue;
                Used.Add(Face);
                for(int32 I=0;I<3;++I) Surface.Faces.Add(Face[I]);
            }
        };
        const auto& Elements=Mesh->Elements();
        if(Elements.RequiresLargeIndices())Add(Elements.GetLargeIndexBuffer());
        else Add(Elements.GetSmallIndexBuffer());
    }
}
}

int32 UICWorldSurfaceCommandlet::Main(const FString& Params)
{
    FString Backup;
    const bool Apply=FParse::Value(*Params,TEXT("ApplyBackup="),Backup)&&!Backup.IsEmpty();
    if(Apply&&!FPaths::IsUnderDirectory(Backup,TEXT("K:/CLASS/ProjectWorkBackups")))return 1;
    auto* BP=LoadObject<UBlueprint>(nullptr,TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Buildings/HouseModules/FloorsFoundations/BP_Farm_StairsCombined.BP_Farm_StairsCombined"));
    if(!BP||!BP->SimpleConstructionScript)return 2;
    int32 Children=0, Other=0;
    for(auto* Node:BP->SimpleConstructionScript->GetAllNodes())
    {
        auto* Scene=Cast<USceneComponent>(Node->ComponentTemplate);
        if(!Scene)continue;
        if(Cast<UChildActorComponent>(Scene))++Children;
        else ++Other;
        if(Apply)Scene->SetMobility(EComponentMobility::Static);
    }
    UE_LOG(LogTemp,Display,TEXT("SurfaceCheck stairs children=%d other=%d"),Children,Other);
    if(Apply&&Children>0&&Other<=1)
    {
        FKismetEditorUtilities::CompileBlueprint(BP);
        if(BP->Status==BS_Error||!SaveChecked(BP->GetOutermost(),BP,Backup))return 3;
    }
    if(!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld_WP"),false,true))return 4;
    auto* World=GEditor->GetEditorWorldContext().World();
    auto* WP=World->GetWorldPartition();
    TArray<FWorldPartitionReference> Refs;
    FWorldPartitionHelpers::ForEachActorDescInstance<AStaticMeshActor>(WP,[&](const FWorldPartitionActorDescInstance* D){
        if(D->GetActorName()==TEXT("StaticMeshActor_7961"))Refs.Emplace(WP,D->GetGuid());
        return true;
    });
    FWorldPartitionHelpers::FakeEngineTick(World);
    if(Refs.Num()!=1)return 5;
    auto* Actor=Cast<AStaticMeshActor>(Refs[0].GetActor());
    if(!Actor)return 6;
    auto* Source=Actor->GetStaticMeshComponent();
    auto* Package=Actor->GetExternalPackage();
    if(!Package||!Package->GetName().StartsWith(TEXT("/Game/__ExternalActors__/IsekaiClass/World/Maps/L_NewOpenWorld_WP/"))||
        GetNameSafe(Source->GetStaticMesh())!=TEXT("Bali_Resort_NoBed"))return 7;
    auto* Body=Source->GetBodySetup();
    if(!Body||Body->GetCollisionTraceFlag()!=CTF_UseComplexAsSimple)return 8;
    auto* Surface=Actor->FindComponentByClass<UICNavigationSurface>();
    if(!Surface)
    {
        Surface=NewObject<UICNavigationSurface>(Actor,TEXT("ResortNavigation"),RF_Transactional);
        Actor->AddInstanceComponent(Surface);
        Surface->SetupAttachment(Source);
    }
    Surface->Points.Reset();Surface->Faces.Reset();Surface->LocalBox.Init();
    float Grid=3.f;
    FParse::Value(*Params,TEXT("Grid="),Grid);
    if(Grid<1||Grid>10)return 9;
    BakeSurface(*Body,*Surface,Source->GetComponentScale(),Grid);
    UE_LOG(LogTemp,Display,TEXT("SurfaceCheck %s scale=%s grid=%.1f points=%d triangles=%d bounds=%s"),*Package->GetName(),*Source->GetComponentScale().ToString(),Grid,Surface->Points.Num(),Surface->Faces.Num()/3,*Surface->LocalBox.ToString());
    if(Surface->Faces.Num()<3000||Surface->Faces.Num()>3000000)return 10;
    if(Apply)
    {
        Source->SetCanEverAffectNavigation(false);
        if(!Surface->IsRegistered())Surface->RegisterComponent();
        if(!Surface->IsNavigationRelevant()||!SaveChecked(Package,nullptr,Backup))return 11;
    }
    return 0;
}
