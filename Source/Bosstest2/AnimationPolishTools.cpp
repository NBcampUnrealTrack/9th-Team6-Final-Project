// 전투 모션을 에디터에서 점검하고 손보는 도구입니다.
// 보스나 몬스터의 동작과 장착 연출에 필요한 애니메이션 에셋을 다룹니다.

#include "AnimationPolishTools.h"
#if WITH_EDITOR
#include "CombatMotionAnimInstance.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimBlueprintGeneratedClass.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/Skeleton.h"
#include "AnimationGraph.h"
#include "AnimationGraphSchema.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_Slot.h"
#include "AnimGraphNode_BlendSpacePlayer.h"
#include "AnimGraphNode_LinkedAnimGraph.h"
#include "AnimGraphNode_SaveCachedPose.h"
#include "AnimGraphNode_UseCachedPose.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_Inertialization.h"
#include "K2Node_VariableGet.h"
#include "Factories/AnimBlueprintFactory.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "UObject/Package.h"

namespace AnimationPolish
{
constexpr EObjectFlags AssetFlags=RF_Public|RF_Standalone|RF_Transactional;
template<class T> T* Make(UEdGraph* Graph,int32 X,int32 Y)
{
    T* Node=NewObject<T>(Graph,NAME_None,RF_Transactional);
    Node->CreateNewGuid();Node->NodePosX=X;Node->NodePosY=Y;Graph->AddNode(Node,false,false);return Node;
}
void Pins(UEdGraphNode* Node) { Node->PostPlacedNewNode();Node->AllocateDefaultPins(); }
UEdGraphPin* Output(UEdGraphNode* Node)
{
    for(UEdGraphPin* Pin:Node->Pins) if(Pin->Direction==EGPD_Output) return Pin;
    return nullptr;
}
bool Link(UEdGraphNode* From,UEdGraphNode* To,FName Input)
{
    UEdGraphPin* A=Output(From);UEdGraphPin* B=To->FindPin(Input,EGPD_Input);
    if(!A || !B || !To->GetGraph()->GetSchema()->TryCreateConnection(A,B))
    {
        UE_LOG(LogTemp,Error,TEXT("Motion graph link failed: %s -> %s.%s"),*From->GetClass()->GetName(),*To->GetClass()->GetName(),*Input.ToString());
        for(UEdGraphPin* Pin:To->Pins) UE_LOG(LogTemp,Display,TEXT("  pin %s direction=%d"),*Pin->PinName.ToString(),Pin->Direction);
        return false;
    }
    return true;
}
UAnimBlueprint* NewBlueprint(const TCHAR* Name,USkeleton* Skeleton,UClass* Parent)
{
    const FString Path=FString(TEXT("/Game/BossTest/Animation/"))+Name;
    if(UAnimBlueprint* Existing=LoadObject<UAnimBlueprint>(nullptr,*(Path+TEXT(".")+Name))) return Existing;
    UAnimBlueprintFactory* Factory=NewObject<UAnimBlueprintFactory>();Factory->ParentClass=Parent;Factory->TargetSkeleton=Skeleton;
    UAnimBlueprint* BP=Cast<UAnimBlueprint>(Factory->FactoryCreateNew(UAnimBlueprint::StaticClass(),CreatePackage(*Path),Name,AssetFlags,nullptr,GWarn));
    if(BP) FAssetRegistryModule::AssetCreated(BP);
    return BP;
}
UEdGraph* MotionGraph(UAnimBlueprint* BP)
{
    for(UEdGraph* Graph:BP->FunctionGraphs) if(Graph->GetFName()==TEXT("AnimGraph")) return Graph;
    UEdGraph* Graph=FBlueprintEditorUtils::CreateNewGraph(BP,TEXT("AnimGraph"),UAnimationGraph::StaticClass(),UAnimationGraphSchema::StaticClass());
    FBlueprintEditorUtils::AddFunctionGraph(BP,Graph,false,static_cast<UClass*>(nullptr));
    Graph->GetSchema()->CreateDefaultNodesForGraph(*Graph);return Graph;
}
UAnimGraphNode_Root* Root(UEdGraph* Graph)
{
    for(UEdGraphNode* Node:Graph->Nodes) if(UAnimGraphNode_Root* Result=Cast<UAnimGraphNode_Root>(Node)) return Result;
    auto* Result=Make<UAnimGraphNode_Root>(Graph,1000,0);Pins(Result);return Result;
}
bool Compile(UAnimBlueprint* BP)
{
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    FKismetEditorUtilities::CompileBlueprint(BP);
    BP->MarkPackageDirty();
    return BP->GeneratedClass && BP->Status!=BS_Error;
}
UAnimGraphNode_Slot* Slot(UEdGraph* Graph,FName Name,int32 X,int32 Y)
{
    auto* Result=Make<UAnimGraphNode_Slot>(Graph,X,Y);Result->Node.SlotName=Name;
    Result->Node.bAlwaysUpdateSourcePose=true;Pins(Result);return Result;
}
bool FinishGraph(UEdGraph* Graph,UEdGraphNode* Source,UAnimGraphNode_Root* Result)
{
    auto* Full=Slot(Graph,TEXT("DefaultSlot"),650,0);
    auto* Smooth=Make<UAnimGraphNode_Inertialization>(Graph,900,0);Pins(Smooth);
    Result->NodePosX=1150;
    return Link(Source,Full,TEXT("Source")) && Link(Full,Smooth,TEXT("Source")) && Link(Smooth,Result,TEXT("Result"));
}
bool Player()
{
    UAnimBlueprint* Template=LoadObject<UAnimBlueprint>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed"));
    if(!Template || !Template->GeneratedClass || !Template->TargetSkeleton) return false;
    USkeleton* Skeleton=Template->TargetSkeleton;
    Skeleton->RegisterSlotNode(TEXT("DefaultSlot"));Skeleton->RegisterSlotNode(TEXT("ResearchUpperBody"));
    Skeleton->SetSlotGroupName(TEXT("ResearchUpperBody"),TEXT("ResearchUpperBodyGroup"));
    UAnimBlueprint* BP=NewBlueprint(TEXT("ABP_ResearchPlayer"),Skeleton,UAnimInstance::StaticClass());
    if(!BP) return false;
    UEdGraph* Graph=MotionGraph(BP);UAnimGraphNode_Root* Result=Root(Graph);
    if(Result->FindPin(TEXT("Result"))->LinkedTo.Num()>0) return true;
    auto* Locomotion=Make<UAnimGraphNode_LinkedAnimGraph>(Graph,-1100,0);
    Locomotion->Node.InstanceClass=Template->GeneratedClass;Pins(Locomotion);
    auto* Cache=Make<UAnimGraphNode_SaveCachedPose>(Graph,-800,0);Cache->CacheName=TEXT("ResearchLocomotion");Pins(Cache);
    auto* Base=Make<UAnimGraphNode_UseCachedPose>(Graph,-500,0);Base->SaveCachedPoseNode=Cache;Pins(Base);
    auto* UpperSource=Make<UAnimGraphNode_UseCachedPose>(Graph,-500,250);UpperSource->SaveCachedPoseNode=Cache;Pins(UpperSource);
    auto* Upper=Slot(Graph,TEXT("ResearchUpperBody"),-200,250);
    auto* Layer=Make<UAnimGraphNode_LayeredBoneBlend>(Graph,250,0);
    Layer->Node.AddPose();FBranchFilter Filter;Filter.BoneName=TEXT("spine_01");Filter.BlendDepth=3;
    Layer->Node.LayerSetup[0].BranchFilters.Add(Filter);Layer->Node.bMeshSpaceRotationBlend=true;Pins(Layer);
    if(!Link(Locomotion,Cache,TEXT("Pose")) || !Link(Base,Layer,TEXT("BasePose")) || !Link(UpperSource,Upper,TEXT("Source")) ||
        !Link(Upper,Layer,TEXT("BlendPoses_0")) || !FinishGraph(Graph,Layer,Result)) return false;
    return Compile(BP);
}
UBlendSpace* Locomotion(bool bDragon,USkeleton*& OutSkeleton)
{
    const FString Folder=bDragon ? TEXT("/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Animations/DragonTheNightmare/") :
        TEXT("/Game/ParagonSevarog/Characters/Heroes/Sevarog/Animations/");
    UAnimSequence* Idle=LoadObject<UAnimSequence>(nullptr,*(Folder+(bDragon ? TEXT("Idle01Anim") : TEXT("Idle"))));
    UAnimSequence* Forward=LoadObject<UAnimSequence>(nullptr,*(Folder+(bDragon ? TEXT("WalkAnim") : TEXT("Jog_Fwd"))));
    if(!Idle || !Forward) return nullptr;
    OutSkeleton=Idle->GetSkeleton();OutSkeleton->RegisterSlotNode(TEXT("DefaultSlot"));
    const TCHAR* Name=bDragon ? TEXT("BS_ResearchDragon") : TEXT("BS_ResearchSevarog");
    const FString Path=FString(TEXT("/Game/BossTest/Animation/"))+Name;
    UBlendSpace* Space=LoadObject<UBlendSpace>(nullptr,*(Path+TEXT(".")+Name));
    if(Space) return Space;
    Space=bDragon ? NewObject<UBlendSpace1D>(CreatePackage(*Path),Name,AssetFlags) : NewObject<UBlendSpace>(CreatePackage(*Path),Name,AssetFlags);
    Space->SetSkeleton(OutSkeleton);
    for(int32 Index=0;Index<(bDragon ? 1 : 2);++Index)
    {
        FBlendParameter& Axis=const_cast<FBlendParameter&>(Space->GetBlendParameter(Index));
        Axis.Min=bDragon ? 0 : -1;Axis.Max=1;Axis.GridNum=4;Axis.DisplayName=Index==0 ? TEXT("Forward") : TEXT("Right");
    }
    Space->TargetWeightInterpolationSpeedPerSec=7;
    Space->AddSample(Idle,FVector::ZeroVector);Space->AddSample(Forward,FVector(1,0,0));
    if(!bDragon)
    {
        for(const TPair<FString,FVector>& Entry:TArray<TPair<FString,FVector>>{
            {TEXT("Jog_Bwd"),FVector(-1,0,0)},{TEXT("Jog_Left"),FVector(0,-1,0)},{TEXT("Jog_Right"),FVector(0,1,0)}})
        {
            UAnimSequence* Sequence=LoadObject<UAnimSequence>(nullptr,*(Folder+Entry.Key));if(!Sequence) return nullptr;
            Space->AddSample(Sequence,Entry.Value);
        }
    }
    Space->ValidateSampleData();Space->ResampleData();Space->PostEditChange();Space->MarkPackageDirty();FAssetRegistryModule::AssetCreated(Space);return Space;
}
bool NPC(bool bDragon)
{
    USkeleton* Skeleton=nullptr;UBlendSpace* Space=Locomotion(bDragon,Skeleton);if(!Space || !Skeleton) return false;
    UAnimBlueprint* BP=NewBlueprint(bDragon ? TEXT("ABP_ResearchDragon") : TEXT("ABP_ResearchSevarog"),Skeleton,UCombatMotionAnimInstance::StaticClass());
    if(!BP) return false;
    UEdGraph* Graph=MotionGraph(BP);UAnimGraphNode_Root* Result=Root(Graph);
    if(Result->FindPin(TEXT("Result"))->LinkedTo.Num()>0) return true;
    auto* Move=Make<UAnimGraphNode_BlendSpacePlayer>(Graph,-100,0);Move->Node.SetBlendSpace(Space);Pins(Move);
    for(FOptionalPinFromProperty& Pin:Move->ShowPinForProperties)
        if(Pin.PropertyName==TEXT("X") || Pin.PropertyName==TEXT("Y") || Pin.PropertyName==TEXT("PlayRate")) Pin.bShowPin=true;
    Move->ReconstructNode();
    for(const TPair<FName,FName>& Binding:TArray<TPair<FName,FName>>{{TEXT("MotionX"),TEXT("X")},{TEXT("MotionY"),TEXT("Y")},{TEXT("LocomotionRate"),TEXT("PlayRate")}})
    {
        if(bDragon && Binding.Key==TEXT("MotionY")) continue;
        auto* Variable=Make<UK2Node_VariableGet>(Graph,-500,Binding.Key==TEXT("MotionX") ? 0 : Binding.Key==TEXT("MotionY") ? 120 : 240);
        Variable->VariableReference.SetSelfMember(Binding.Key);Pins(Variable);
        if(!Link(Variable,Move,Binding.Value)) return false;
    }
    if(!FinishGraph(Graph,Move,Result) || !Compile(BP)) return false;
    UCombatMotionAnimInstance* Defaults=Cast<UCombatMotionAnimInstance>(BP->GeneratedClass->GetDefaultObject());
    Defaults->bDirectional=!bDragon;Defaults->ReferenceSpeed=bDragon ? 260 : 310;BP->MarkPackageDirty();return true;
}
}
#endif

bool UAnimationPolishTools::PrepareMotionAssets()
{
#if WITH_EDITOR
    return AnimationPolish::Player() && AnimationPolish::NPC(false);
#else
    return false;
#endif
}
