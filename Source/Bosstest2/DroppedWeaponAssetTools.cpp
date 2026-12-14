// 월드에 떨어지는 무기 모델을 에디터에서 준비합니다.
// 무기가 캐릭터 손에 붙었을 때와 바닥에 떨어졌을 때 사용할 표현을 다룹니다.

#include "AnimationPolishTools.h"
#if WITH_EDITOR
#include "FinalBossPhaseSet.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Animation/Skeleton.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "PhysicsEngine/BodySetup.h"
#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Materials/MaterialInterface.h"
#include "UObject/Package.h"
#endif

bool UAnimationPolishTools::PrepareDroppedWeaponAsset(UFinalBossPhaseSet* PhaseSet)
{
#if WITH_EDITOR
    USkeletalMesh* Source=PhaseSet ? PhaseSet->AwakenedMesh.Get() : nullptr;
    if(!Source) return false;
    FAssetCompilingManager::Get().FinishAllCompilation();
    int32 MaterialIndex=INDEX_NONE;
    for(int32 Index=0;Index<Source->GetMaterials().Num();++Index)
        if(Source->GetMaterials()[Index].MaterialSlotName.ToString().Contains(TEXT("Hammer")))
        { MaterialIndex=Index;break; }
    if(MaterialIndex==INDEX_NONE) { UE_LOG(LogTemp,Error,TEXT("No separate weapon material section found"));return false; }
    const FSkeletalMeshRenderData* Render=Source->GetResourceForRendering();
    if(!Render || Render->LODRenderData.IsEmpty()) return false;
    const FSkeletalMeshLODRenderData& LOD=Render->LODRenderData[0];
    const FSkinWeightVertexBuffer* Weights=LOD.GetSkinWeightVertexBuffer();
    TMap<int32,uint64> BoneWeights;
    for(const FSkelMeshRenderSection& Section:LOD.RenderSections)
    {
        if(Section.MaterialIndex!=MaterialIndex) continue;
        for(uint32 Vertex=Section.BaseVertexIndex;Vertex<Section.BaseVertexIndex+Section.NumVertices;++Vertex)
            for(uint32 Influence=0;Influence<Weights->GetMaxBoneInfluences();++Influence)
            {
                const int32 LocalBone=Weights->GetBoneIndex(Vertex,Influence);
                if(Section.BoneMap.IsValidIndex(LocalBone)) BoneWeights.FindOrAdd(Section.BoneMap[LocalBone])+=Weights->GetBoneWeight(Vertex,Influence);
            }
    }
    int32 BoneIndex=INDEX_NONE;uint64 Largest=0;
    for(const auto& Entry:BoneWeights) if(Entry.Value>Largest) { Largest=Entry.Value;BoneIndex=Entry.Key; }
    if(BoneIndex==INDEX_NONE) return false;
    const FReferenceSkeleton& Reference=Source->GetRefSkeleton();
    FTransform BoneToMesh=Reference.GetRefBonePose()[BoneIndex];
    for(int32 Parent=Reference.GetParentIndex(BoneIndex);Parent!=INDEX_NONE;Parent=Reference.GetParentIndex(Parent))
        BoneToMesh=BoneToMesh*Reference.GetRefBonePose()[Parent];
    const FName BoneName=Reference.GetBoneName(BoneIndex);
    const TCHAR* Path=TEXT("/Game/BossTest/Animation/SM_SevarogDroppedHammer");
    UStaticMesh* Asset=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/BossTest/Animation/SM_SevarogDroppedHammer.SM_SevarogDroppedHammer"));
    if(!Asset)
    {
        Asset=NewObject<UStaticMesh>(CreatePackage(Path),TEXT("SM_SevarogDroppedHammer"),RF_Public|RF_Standalone|RF_Transactional);
        Asset->AddSourceModel();
        Asset->GetStaticMaterials().Add(FStaticMaterial(Source->GetMaterials()[MaterialIndex].MaterialInterface,TEXT("Weapon")));
        FMeshDescription Description;FStaticMeshAttributes Attributes(Description);Attributes.Register();
        auto Positions=Attributes.GetVertexPositions();auto Normals=Attributes.GetVertexInstanceNormals();
        auto Tangents=Attributes.GetVertexInstanceTangents();auto Signs=Attributes.GetVertexInstanceBinormalSigns();
        auto UVs=Attributes.GetVertexInstanceUVs();UVs.SetNumChannels(1);
        const FPolygonGroupID Group=Description.CreatePolygonGroup();Attributes.GetPolygonGroupMaterialSlotNames()[Group]=TEXT("Weapon");
        TMap<uint32,FVertexID> Vertices;FBox Bounds(ForceInit);
        const FRawStaticIndexBuffer16or32Interface* Indices=LOD.MultiSizeIndexContainer.GetIndexBuffer();
        for(const FSkelMeshRenderSection& Section:LOD.RenderSections)
        {
            if(Section.MaterialIndex!=MaterialIndex) continue;
            for(uint32 Triangle=0;Triangle<Section.NumTriangles;++Triangle)
            {
                TArray<FVertexInstanceID,TInlineAllocator<3>> Corners;
                for(uint32 Corner=0;Corner<3;++Corner)
                {
                    const uint32 Index=Indices->Get(Section.BaseIndex+Triangle*3+Corner);
                    FVertexID* Existing=Vertices.Find(Index);
                    if(!Existing)
                    {
                        const FVector Position=BoneToMesh.InverseTransformPosition(FVector(LOD.StaticVertexBuffers.PositionVertexBuffer.VertexPosition(Index)));
                        const FVertexID Vertex=Description.CreateVertex();Positions[Vertex]=FVector3f(Position);Bounds+=Position;
                        Existing=&Vertices.Add(Index,Vertex);
                    }
                    const FVertexInstanceID Instance=Description.CreateVertexInstance(*Existing);Corners.Add(Instance);
                    const auto& Buffer=LOD.StaticVertexBuffers.StaticMeshVertexBuffer;
                    Normals[Instance]=FVector3f(BoneToMesh.InverseTransformVectorNoScale(FVector(Buffer.VertexTangentZ(Index))));
                    Tangents[Instance]=FVector3f(BoneToMesh.InverseTransformVectorNoScale(FVector(Buffer.VertexTangentX(Index))));
                    Signs[Instance]=1;UVs.Set(Instance,0,Buffer.GetVertexUV(Index,0));
                }
                Description.CreatePolygon(Group,Corners);
            }
        }
        if(Vertices.IsEmpty()) return false;
        Asset->CreateMeshDescription(0,MoveTemp(Description));Asset->CommitMeshDescription(0);
        FMeshBuildSettings& Settings=Asset->GetSourceModel(0).BuildSettings;
        Settings.bRecomputeNormals=false;Settings.bRecomputeTangents=false;Settings.bGenerateLightmapUVs=false;
        Asset->Build(false);
        Asset->CreateBodySetup();UBodySetup* Body=Asset->GetBodySetup();
        Body->CollisionTraceFlag=CTF_UseSimpleAsComplex;
        FKBoxElem Box;Box.Center=Bounds.GetCenter();const FVector Size=Bounds.GetSize();
        Box.X=FMath::Max(1.0f,Size.X);Box.Y=FMath::Max(1.0f,Size.Y);Box.Z=FMath::Max(1.0f,Size.Z);
        Body->AggGeom.BoxElems.Add(Box);Body->InvalidatePhysicsData();Body->CreatePhysicsMeshes();
        Asset->PostEditChange();Asset->MarkPackageDirty();FAssetRegistryModule::AssetCreated(Asset);
    }
    PhaseSet->Modify();PhaseSet->DroppedWeaponMesh=Asset;PhaseSet->DroppedWeaponBone=BoneName;
    PhaseSet->WeaponMaterialIndex=MaterialIndex;PhaseSet->MarkPackageDirty();
    UE_LOG(LogTemp,Display,TEXT("Dropped hammer ready: bone=%s material=%d"),*BoneName.ToString(),MaterialIndex);
    return true;
#else
    return false;
#endif
}
