// 월드 파티션 포탈의 바닥 높이와 배치를 검사합니다.
// 기본 실행은 확인만 하며, 적용 모드에서는 선택한 위치를 조정하고 전후 결과를 기록합니다.

#include "ICPortalGroundAuditCommandlet.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "LandscapeProxy.h"
#include "Components/StaticMeshComponent.h"
#include "World/Warp/ICWarpStone.h"
#include "WorldPartition/LoaderAdapter/LoaderAdapterShape.h"
#include "WorldPartition/WorldPartitionHelpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "HAL/FileManager.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace
{
struct FPortalGroundRecord
{
    AICWarpStone* Stone=nullptr;
    FVector Before;
    FTransform Arrival;
    FName RegionID, WarpID;
    double DeltaZ=0;
    FString Filename;
};
}

UICPortalGroundAuditCommandlet::UICPortalGroundAuditCommandlet()
{
    IsClient=false;IsServer=false;IsEditor=true;LogToConsole=true;
}

int32 UICPortalGroundAuditCommandlet::Main(const FString& Params)
{
    FString Report, BackupDir;
    const bool Apply=FParse::Param(*Params,TEXT("Apply"));
    if(!FParse::Value(*Params,TEXT("Report="),Report))return 1;
    if(Apply && (!FParse::Value(*Params,TEXT("BackupDir="),BackupDir) || !BackupDir.StartsWith(TEXT("K:"))))return 1;
    if(!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld_WP"),false,true))return 2;
    UWorld* World=GEditor->GetEditorWorldContext().World();
    if(!World||!World->IsPartitionedWorld())return 3;
    bool Forced=false;const bool OwnPhysics=GEditor->InitializePhysicsSceneForSaveIfNecessary(World,Forced);
    TArray<AICWarpStone*> Stones;
    for(TActorIterator<AICWarpStone> It(World);It;++It)Stones.Add(*It);
    Stones.Sort([](const AICWarpStone& A,const AICWarpStone& B){return A.AtlasRegionID.LexicalLess(B.AtlasRegionID);});
    FString Text=TEXT("Region\tLabel\tX\tY\tActorZ\tMeshBottomZ\tMeshTopZ\tGroundZ\tBuriedCm\tLocalMinZ\tLocalMaxZ\tGroundActor\tArrivalX\tArrivalY\tArrivalZ\n");
    Text.ReplaceInline(TEXT("ArrivalZ\n"),TEXT("ArrivalZ\tArrivalGroundZ\tArrivalNormalZ\tWarpID\n"));
    int32 Measured=0, ArrivalValid=0;
    TArray<FPortalGroundRecord> Records;
    TSet<FName> Regions;
    for(AICWarpStone* Stone:Stones)
    {
        const FVector At=Stone->GetActorLocation();
        {
            FLoaderAdapterShape Loader(World,FBox(At-FVector(2000,2000,10000),At+FVector(2000,2000,10000)),TEXT("Portal ground audit"));
            Loader.Load();FWorldPartitionHelpers::FakeEngineTick(World);
            FCollisionQueryParams Query(SCENE_QUERY_STAT(ICPortalGroundAudit),true);
            for(AICWarpStone* Other:Stones)Query.AddIgnoredActor(Other);
            TArray<FHitResult> Hits;
            World->LineTraceMultiByObjectType(Hits,At+FVector(0,0,5000),At-FVector(0,0,10000),FCollisionObjectQueryParams(ECC_WorldStatic),Query);
            const FHitResult* Ground=nullptr;
            for(const auto& Hit:Hits)
                if(Hit.GetActor() && Hit.ImpactNormal.Z>.4 && (!Ground ||
                    (Hit.GetActor()->IsA<ALandscapeProxy>()&&!Ground->GetActor()->IsA<ALandscapeProxy>()) ||
                    (Hit.GetActor()->IsA<ALandscapeProxy>()==Ground->GetActor()->IsA<ALandscapeProxy>() &&
                     FMath::Abs(Hit.ImpactPoint.Z-At.Z)<FMath::Abs(Ground->ImpactPoint.Z-At.Z))))Ground=&Hit;
            auto* Shape=Stone->Shape.Get();UStaticMesh* Mesh=Shape?Shape->GetStaticMesh().Get():nullptr;
            if(Ground&&Mesh)
            {
                const FBox Local=Mesh->GetBoundingBox();
                FTransform Visual=Shape->GetComponentTransform();
                // Runtime appearance uses this scale without adjusting the root/pivot height.
                Visual.SetScale3D(FVector(220./FMath::Max(1.,Local.GetSize().Z)));
                const FBox Bounds=Local.TransformBy(Visual);
                const FVector Arrival=Stone->ArrivalPoint->GetComponentLocation();
                // Match the runtime warp's simple collision query and walkable slope limit.
                FCollisionQueryParams ArrivalQuery(SCENE_QUERY_STAT(ICPortalArrivalAudit),false,Stone);
                FHitResult ArrivalHit;
                const bool HasArrival=World->LineTraceSingleByObjectType(ArrivalHit,Arrival+FVector(0,0,100),Arrival-FVector(0,0,350),FCollisionObjectQueryParams(ECC_WorldStatic),ArrivalQuery);
                if(HasArrival && ArrivalHit.ImpactNormal.Z>=.65)++ArrivalValid;
                Text+=FString::Printf(TEXT("%s\t%s\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%s\t%.3f\t%.3f\t%.3f\t%.3f\t%.5f\t%s\n"),
                    *Stone->AtlasRegionID.ToString(),*Stone->GetActorLabel(),At.X,At.Y,At.Z,Bounds.Min.Z,Bounds.Max.Z,
                    Ground->ImpactPoint.Z,Ground->ImpactPoint.Z-Bounds.Min.Z,Local.Min.Z,Local.Max.Z,
                    *GetNameSafe(Ground->GetActor()),Arrival.X,Arrival.Y,Arrival.Z,
                    HasArrival?ArrivalHit.ImpactPoint.Z:0.,HasArrival?ArrivalHit.ImpactNormal.Z:0.,*Stone->GetEffectiveWarpID().ToString());
                FPortalGroundRecord Record;
                Record.Stone=Stone;Record.Before=At;Record.Arrival=Stone->ArrivalPoint->GetComponentTransform();
                Record.RegionID=Stone->AtlasRegionID;Record.WarpID=Stone->GetEffectiveWarpID();
                // Seat the base 2 cm into the ground to avoid a visible seam.
                Record.DeltaZ=Ground->ImpactPoint.Z-2.-Bounds.Min.Z;
                if(UPackage* Package=Stone->GetExternalPackage())
                    Record.Filename=FPackageName::LongPackageNameToFilename(Package->GetName(),FPackageName::GetAssetPackageExtension());
                Records.Add(MoveTemp(Record));Regions.Add(Stone->AtlasRegionID);
                ++Measured;
            }
            else Text+=FString::Printf(TEXT("%s\t%s\tNO_GROUND_OR_MESH\n"),*Stone->AtlasRegionID.ToString(),*Stone->GetActorLabel());
        }
        if(!FFileHelper::SaveStringToFile(Text,*Report,FFileHelper::EEncodingOptions::ForceUTF8))return 5;
        UE_LOG(LogTemp,Display,TEXT("Portal audit %s complete (%d measurements). No assets saved."),*Stone->AtlasRegionID.ToString(),Measured);
        CollectGarbage(RF_NoFlags);
    }
    if(OwnPhysics)GEditor->CleanupPhysicsSceneThatWasInitializedForSave(World,Forced);
    if(Measured!=17 || Regions.Num()!=17 || ArrivalValid!=17)return 4;
    for(int32 Region=1;Region<=17;++Region)
        if(!Regions.Contains(FName(*FString::Printf(TEXT("R%02d"),Region))))return 4;
    if(!Apply)return 0;

    // Back up all 17 external actors before changing or saving any actor.
    FString Manifest=TEXT("Region\tBeforeZ\tAfterZ\tDeltaZ\tArrivalX\tArrivalY\tArrivalZ\tFile\tBackup\n");
    for(const FPortalGroundRecord& Record:Records)
    {
        if(Record.Filename.IsEmpty() || !FPaths::FileExists(Record.Filename) ||
           !Record.Stone->GetExternalPackage()->GetName().StartsWith(TEXT("/Game/__ExternalActors__/IsekaiClass/World/Maps/L_NewOpenWorld_WP/")) ||
           FMath::Abs(Record.DeltaZ)>200. || Record.WarpID.IsNone())return 6;
        const FString Source=FPaths::ConvertRelativePathToFull(Record.Filename);
        FString Relative=Source;
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
        if(!FPaths::MakePathRelativeTo(Relative,*Root) || Relative.StartsWith(TEXT("..")))return 6;
        const FString Backup=FPaths::Combine(BackupDir,Relative);
        if(FPaths::FileExists(Backup))return 6;
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Backup),true);
        if(IFileManager::Get().Copy(*Backup,*Source,false)!=COPY_OK)return 6;
        Manifest+=FString::Printf(TEXT("%s\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%s\t%s\n"),
            *Record.RegionID.ToString(),Record.Before.Z,Record.Before.Z+Record.DeltaZ,Record.DeltaZ,
            Record.Arrival.GetLocation().X,Record.Arrival.GetLocation().Y,Record.Arrival.GetLocation().Z,*Source,*Backup);
    }
    if(!FFileHelper::SaveStringToFile(Manifest,*(Report+TEXT(".changes.tsv")),FFileHelper::EEncodingOptions::ForceUTF8))return 5;
    for(const FPortalGroundRecord& Record:Records)
    {
        AICWarpStone* Stone=Record.Stone;
        Stone->Modify();Stone->ArrivalPoint->Modify();
        if(!Stone->SetActorLocation(Record.Before+FVector(0,0,Record.DeltaZ),false,nullptr,ETeleportType::TeleportPhysics))return 7;
        Stone->PostEditMove(true);
        Stone->RefreshPortalAppearance();
        Stone->ArrivalPoint->SetWorldTransform(Record.Arrival);
        if(!Stone->ArrivalPoint->GetComponentTransform().Equals(Record.Arrival,.001) ||
            Stone->AtlasRegionID!=Record.RegionID || Stone->GetEffectiveWarpID()!=Record.WarpID)return 7;
        UPackage* Package=Stone->GetExternalPackage();
        Package->MarkPackageDirty();
        FSavePackageArgs Args;Args.TopLevelFlags=RF_Standalone;Args.SaveFlags=SAVE_NoError;
        if(!UPackage::SavePackage(Package,nullptr,*Record.Filename,Args))return 8;
        UE_LOG(LogTemp,Display,TEXT("Saved portal %s: Z %.3f -> %.3f; arrival preserved."),*Record.RegionID.ToString(),Record.Before.Z,Stone->GetActorLocation().Z);
    }
    UE_LOG(LogTemp,Display,TEXT("Saved 17 portal external actors only; map and landscape packages were not saved."));
    return 0;
}
