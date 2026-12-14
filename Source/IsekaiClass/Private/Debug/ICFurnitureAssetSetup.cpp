// 집에 배치할 가구의 에셋을 에디터에서 준비하는 도구입니다.
// 모델, 충돌이나 상호작용 표시처럼 가구가 맵에서 동작하는 데 필요한 설정을 구성합니다.

#include "Debug/ICBlueprintMaintenanceLibrary.h"
#if WITH_EDITOR
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/SCS_Node.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Components/SceneComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Life/Crafting/ICCraftingStation.h"
#endif

int32 UICBlueprintMaintenanceLibrary::CopyFurnitureAppearance(UBlueprint* Destination,UBlueprint* Source,float MaxFootprint)
{
#if WITH_EDITOR
    if(!Destination||!Source||!Destination->SimpleConstructionScript||!Source->GeneratedClass||!GEditor)return 0;
    auto* Station=Cast<AICCraftingStation>(Destination->GeneratedClass->GetDefaultObject());
    auto* World=GEditor->GetEditorWorldContext().World();if(!Station||!World)return 0;
    UStaticMesh* PlacementMesh=MaxFootprint>0.f?Station->Shape->GetStaticMesh().Get():nullptr;
    FActorSpawnParameters Params;Params.ObjectFlags|=RF_Transient;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Preview=World->SpawnActor<AActor>(Source->GeneratedClass,FTransform::Identity,Params);if(!Preview)return 0;
    FTransform Fit = FTransform::Identity;
    if (MaxFootprint > 0.f)
    {
        const FBox Bounds=Preview->GetComponentsBoundingBox(true,true);
        const FVector Size=Bounds.GetSize();
        const double Width=FMath::Max(Size.X,Size.Y);
        if (Bounds.IsValid && Width>UE_SMALL_NUMBER)
        {
            FVector Origin=Bounds.GetCenter();Origin.Z=Bounds.Min.Z;
            const double Scale=FMath::Min(1.,MaxFootprint/Width);
            Fit=FTransform(FQuat::Identity,-Origin*Scale,FVector(Scale));
        }
    }
    auto* SCS=Destination->SimpleConstructionScript.Get();Destination->Modify();SCS->Modify();
    const auto Previous=SCS->GetAllNodes();for(auto* Node:Previous)
        if(Node&&(Node->ComponentTemplate->IsA<UStaticMeshComponent>()||Node->GetVariableName().ToString().StartsWith(TEXT("IC_Presentation_"))))SCS->RemoveNodeAndPromoteChildren(Node);
    TArray<AActor*> SourceActors{Preview};Preview->GetAllChildActors(SourceActors,true);SourceActors.AddUnique(Preview);
    int32 Count=0;
    for(auto* Actor:SourceActors)
    {
        TInlineComponentArray<USceneComponent*> Parts;Actor->GetComponents(Parts);
        for(auto* Part:Parts)
        {
            if(!Part->IsA<UStaticMeshComponent>())continue;
            const FName Name(*FString::Printf(TEXT("IC_Presentation_%02d_%s"),Count,*Part->GetName()));
            auto* Node=SCS->CreateNode(Part->GetClass(),Name);if(!Node)continue;
            // Spawned components often equal their source BP archetype. Copy the full
            // property set, rather than a delta against that unrelated archetype.
            UEngine::FCopyPropertiesForUnrelatedObjectsParams Copy;Copy.bDoDelta=false;
            UEngine::CopyPropertiesForUnrelatedObjects(Part,Node->ComponentTemplate,Copy);
            auto* Template=CastChecked<USceneComponent>(Node->ComponentTemplate);
            Template->SetupAttachment(nullptr);
            Template->SetAbsolute(false,false,false);
            Template->SetMobility(Station->Shape->Mobility);
            Template->SetRelativeTransform(Part->GetComponentTransform().GetRelativeTransform(Preview->GetActorTransform())*Fit);
            SCS->AddNode(Node);Node->SetParent(Station->Shape);++Count;
        }
    }
    World->DestroyActor(Preview);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Destination);
    FKismetEditorUtilities::CompileBlueprint(Destination);
    Station=CastChecked<AICCraftingStation>(Destination->GeneratedClass->GetDefaultObject());
    Station->Shape->SetStaticMesh(PlacementMesh);Station->Shape->SetVisibility(false,false);
    Station->Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);Station->Shape->SetRelativeScale3D(FVector::OneVector);
    Station->Label->SetVisibility(false);
    if (MaxFootprint>0.f) Station->VisualBlueprint.Reset();
    Destination->MarkPackageDirty();return Count;
#else
    return 0;
#endif
}
