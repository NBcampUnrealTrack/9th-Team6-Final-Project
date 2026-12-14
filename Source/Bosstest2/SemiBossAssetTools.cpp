// 중간 보스 외형, 모션과 테스트 에셋을 준비하는 에디터 도구입니다.
// 같은 과정으로 관련 보스 자산을 정비할 때 사용합니다.

#include "SemiBossAssetTools.h"
#if WITH_EDITOR
#include "SemiBossBTNodes.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Composites/BTComposite_Selector.h"
#include "BehaviorTree/Composites/BTComposite_Sequence.h"
#include "BehaviorTree/Tasks/BTTask_Wait.h"
#include "BehaviorTreeGraph.h"
#include "BehaviorTreeGraphNode.h"
#include "BehaviorTreeGraphNode_Decorator.h"
#include "EdGraphSchema_BehaviorTree.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/Package.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleEmitter.h"
#include "Particles/ParticleLODLevel.h"
#include "Particles/ParticleModuleRequired.h"
#include "Particles/TypeData/ParticleModuleTypeDataMesh.h"
#include "Particles/Material/ParticleModuleMeshMaterial.h"
#endif

bool USemiBossAssetTools::CreateSoftResurrectionSmoke(UParticleSystem* Source,UMaterialInterface* Material)
{
#if WITH_EDITOR
    if(!Source || !Material) return false;
    UParticleSystem* Copy=LoadObject<UParticleSystem>(nullptr,TEXT("/Game/BossTest/Combat/P_BossResurrectionSmoke.P_BossResurrectionSmoke"));
    if(!Copy)
    {
        Copy=DuplicateObject<UParticleSystem>(Source,CreatePackage(TEXT("/Game/BossTest/Combat/P_BossResurrectionSmoke")),TEXT("P_BossResurrectionSmoke"));
        Copy->SetFlags(RF_Public|RF_Standalone|RF_Transactional);FAssetRegistryModule::AssetCreated(Copy);
    }
    Copy->Modify();Copy->NamedMaterialSlots.Empty();
    for(UParticleEmitter* Emitter:Copy->Emitters)
    {
        if(!Emitter) continue;
        for(UParticleLODLevel* LOD:Emitter->LODLevels)
        {
            if(!LOD || !LOD->RequiredModule) continue;
            LOD->RequiredModule->Material=Material;LOD->RequiredModule->NamedMaterialOverrides.Empty();
            if(UParticleModuleTypeDataMesh* Mesh=Cast<UParticleModuleTypeDataMesh>(LOD->TypeDataModule)) Mesh->bOverrideMaterial=true;
            for(UParticleModule* Module:LOD->Modules)
                if(UParticleModuleMeshMaterial* Override=Cast<UParticleModuleMeshMaterial>(Module))
                    for(TObjectPtr<UMaterialInterface>& Slot:Override->MeshMaterials) Slot=Material;
        }
    }
    Copy->PostEditChange();Copy->MarkPackageDirty();return true;
#else
    return false;
#endif
}

bool USemiBossAssetTools::ConfigureFinalBossAttackObserver()
{
#if WITH_EDITOR
    UBehaviorTree* Tree=LoadObject<UBehaviorTree>(nullptr,TEXT("/Game/BossTest/AI/BT_FinalBoss.BT_FinalBoss"));
    UBehaviorTreeGraph* Graph=Tree ? Cast<UBehaviorTreeGraph>(Tree->BTGraph) : nullptr;
    if(!Graph) return false;
    for(UEdGraphNode* Node:Graph->Nodes)
    {
        UBehaviorTreeGraphNode* AttackNode=Cast<UBehaviorTreeGraphNode>(Node);
        if(!AttackNode || !Cast<UBTTask_SemiBossAttack>(AttackNode->NodeInstance)) continue;
        for(UBehaviorTreeGraphNode* Existing:AttackNode->Decorators)
            if(Cast<UBTDecorator_FinalBossAttackReady>(Existing->NodeInstance)) return true;
        Tree->Modify();Graph->LockUpdates();
        UBehaviorTreeGraphNode_Decorator* DecoratorNode=NewObject<UBehaviorTreeGraphNode_Decorator>(Graph);
        DecoratorNode->NodeInstance=NewObject<UBTDecorator_FinalBossAttackReady>(Tree);
        DecoratorNode->UpdateNodeClassData();
        AttackNode->AddSubNode(DecoratorNode,Graph);
        Graph->UnlockUpdates();Graph->UpdateAsset(UBehaviorTreeGraph::ClearDebuggerFlags);Graph->OnSave();
        Tree->MarkPackageDirty();return true;
    }
#endif
    return false;
}

bool USemiBossAssetTools::CreateSemiBossBehaviorTree()
{
#if WITH_EDITOR
    // Deliberately do not overwrite a tree that a designer may have edited.
    if (LoadObject<UBehaviorTree>(nullptr,TEXT("/Game/BossTest/AI/BT_SemiBoss.BT_SemiBoss"))) return true;
    UPackage* BBPackage=CreatePackage(TEXT("/Game/BossTest/AI/BB_SemiBoss"));
    UBlackboardData* BB=NewObject<UBlackboardData>(BBPackage,TEXT("BB_SemiBoss"),RF_Public|RF_Standalone|RF_Transactional);
    FBlackboardEntry Target;Target.EntryName=TEXT("TargetActor");
    UBlackboardKeyType_Object* TargetType=NewObject<UBlackboardKeyType_Object>(BB);TargetType->BaseClass=AActor::StaticClass();Target.KeyType=TargetType;BB->Keys.Add(Target);
    FBlackboardEntry Home;Home.EntryName=TEXT("HomeLocation");Home.KeyType=NewObject<UBlackboardKeyType_Vector>(BB);BB->Keys.Add(Home);
    FBlackboardEntry Return;Return.EntryName=TEXT("ReturningHome");Return.KeyType=NewObject<UBlackboardKeyType_Bool>(BB);BB->Keys.Add(Return);
    FAssetRegistryModule::AssetCreated(BB);BB->MarkPackageDirty();
    UPackage* TreePackage=CreatePackage(TEXT("/Game/BossTest/AI/BT_SemiBoss"));
    UBehaviorTree* Tree=NewObject<UBehaviorTree>(TreePackage,TEXT("BT_SemiBoss"),RF_Public|RF_Standalone|RF_Transactional);
    Tree->BlackboardAsset=BB;
    UBTComposite_Selector* Root=NewObject<UBTComposite_Selector>(Tree);Root->NodeName=TEXT("Semi boss priorities");Tree->RootNode=Root;
    Root->Services.Add(NewObject<UBTService_SemiBossTarget>(Tree));
    UBTComposite_Sequence* ReturnSequence=NewObject<UBTComposite_Sequence>(Tree);ReturnSequence->NodeName=TEXT("Return home");
    FBTCompositeChild ReturnBranch;ReturnBranch.ChildComposite=ReturnSequence;
    UBTDecorator_SemiBossBlackboard* ReturnCheck=NewObject<UBTDecorator_SemiBossBlackboard>(Tree);ReturnCheck->Configure(TEXT("ReturningHome"));ReturnBranch.Decorators.Add(ReturnCheck);Root->Children.Add(ReturnBranch);
    UBTTask_SemiBossMoveTo* MoveHome=NewObject<UBTTask_SemiBossMoveTo>(Tree);MoveHome->Configure(TEXT("HomeLocation"),100);
    FBTCompositeChild MoveHomeChild;MoveHomeChild.ChildTask=MoveHome;ReturnSequence->Children.Add(MoveHomeChild);
    FBTCompositeChild ClearHome;ClearHome.ChildTask=NewObject<UBTTask_SemiBossReturnComplete>(Tree);ReturnSequence->Children.Add(ClearHome);

    UBTComposite_Selector* Combat=NewObject<UBTComposite_Selector>(Tree);Combat->NodeName=TEXT("Attack or approach");
    FBTCompositeChild CombatBranch;CombatBranch.ChildComposite=Combat;
    UBTDecorator_SemiBossBlackboard* TargetCheck=NewObject<UBTDecorator_SemiBossBlackboard>(Tree);TargetCheck->Configure(TEXT("TargetActor"));CombatBranch.Decorators.Add(TargetCheck);Root->Children.Add(CombatBranch);
    FBTCompositeChild Attack;Attack.ChildTask=NewObject<UBTTask_SemiBossAttack>(Tree);Combat->Children.Add(Attack);
    UBTComposite_Sequence* Approach=NewObject<UBTComposite_Sequence>(Tree);Approach->NodeName=TEXT("Approach and reconsider patterns");
    FBTCompositeChild ApproachBranch;ApproachBranch.ChildComposite=Approach;Combat->Children.Add(ApproachBranch);
    UBTTask_SemiBossMoveTo* MoveTarget=NewObject<UBTTask_SemiBossMoveTo>(Tree);MoveTarget->Configure(TEXT("TargetActor"),220);
    FBTCompositeChild MoveTargetChild;MoveTargetChild.ChildTask=MoveTarget;Approach->Children.Add(MoveTargetChild);
    UBTTask_Wait* Reconsider=NewObject<UBTTask_Wait>(Tree);Reconsider->WaitTime=0.2f;
    FBTCompositeChild ReconsiderChild;ReconsiderChild.ChildTask=Reconsider;Approach->Children.Add(ReconsiderChild);
    UBTTask_Wait* Idle=NewObject<UBTTask_Wait>(Tree);Idle->WaitTime=0.2f;Idle->NodeName=TEXT("Idle until a target is sensed");
    FBTCompositeChild IdleChild;IdleChild.ChildTask=Idle;Root->Children.Add(IdleChild);

    UBehaviorTreeGraph* Graph=NewObject<UBehaviorTreeGraph>(Tree,TEXT("BehaviorTreeGraph"),RF_Transactional);
    Graph->Schema=UEdGraphSchema_BehaviorTree::StaticClass();Tree->BTGraph=Graph;
    Graph->LockUpdates();
    Graph->GetSchema()->CreateDefaultNodesForGraph(*Graph);Graph->OnCreated();
    Graph->Initialize();
    for (UEdGraphNode* Node:Graph->Nodes)
    {
        UBehaviorTreeGraphNode* BTNode=Cast<UBehaviorTreeGraphNode>(Node);
        if (!BTNode) continue;
        BTNode->UpdateNodeClassData();
        BTNode->Decorators.Reset();BTNode->Services.Reset();
        for (UAIGraphNode* SubNode:BTNode->SubNodes)
        {
            SubNode->UpdateNodeClassData();
            if (UBehaviorTreeGraphNode* Sub=Cast<UBehaviorTreeGraphNode>(SubNode))
            {
                if (Cast<UBTDecorator>(Sub->NodeInstance)) BTNode->Decorators.Add(Sub);
                if (Cast<UBTService>(Sub->NodeInstance)) BTNode->Services.Add(Sub);
            }
        }
        int32 X=800,Y=0;
        if (BTNode->NodeInstance==Root) { X=800;Y=200; }
        else if (BTNode->NodeInstance==ReturnSequence) { X=0;Y=500; }
        else if (BTNode->NodeInstance==Combat) { X=900;Y=500; }
        else if (BTNode->NodeInstance==Idle) { X=1900;Y=500; }
        else if (BTNode->NodeInstance==MoveHome) { X=-200;Y=850; }
        else if (BTNode->NodeInstance==ClearHome.ChildTask) { X=200;Y=850; }
        else if (BTNode->NodeInstance==Attack.ChildTask) { X=700;Y=850; }
        else if (BTNode->NodeInstance==Approach) { X=1250;Y=850; }
        else if (BTNode->NodeInstance==MoveTarget) { X=1050;Y=1150; }
        else if (BTNode->NodeInstance==Reconsider) { X=1500;Y=1150; }
        BTNode->NodePosX=X;BTNode->NodePosY=Y;
    }
    Graph->UnlockUpdates();Graph->UpdateAsset(UBehaviorTreeGraph::ClearDebuggerFlags);Graph->OnSave();
    FAssetRegistryModule::AssetCreated(Tree);Tree->MarkPackageDirty();
    return Tree->RootNode && Tree->RootNode->Children.Num()==3;
#else
    return false;
#endif
}


