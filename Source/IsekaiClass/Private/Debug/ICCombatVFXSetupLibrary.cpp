// 전투 연출 에셋을 프로젝트 설정에 맞게 준비하는 에디터 도구입니다.
// 효과를 스킬이나 타격 위치와 연결할 때 반복 작업을 줄입니다.

#include "Debug/ICCombatVFXSetupLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraScript.h"
#include "NiagaraComponent.h"
#include "NiagaraSystemInstanceController.h"
#include "NiagaraSystemInstance.h"
#include "NiagaraEmitterInstance.h"
#include "NiagaraDataSetAccessor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"
#if WITH_EDITOR
#include "NiagaraEmitter.h"
#include "NiagaraDataInterfaceSpline.h"
#include "NiagaraEmitterFactoryNew.h"
#include "NiagaraSystemFactoryNew.h"
#include "NiagaraScriptSource.h"
#include "NiagaraGraph.h"
#include "NiagaraNodeOutput.h"
#include "NiagaraNodeAssignment.h"
#include "NiagaraNodeCustomHlsl.h"
#include "NiagaraMeshRendererProperties.h"
#include "ViewModels/Stack/NiagaraStackGraphUtilities.h"
#include "ViewModels/Stack/NiagaraParameterHandle.h"
#include "NiagaraEditorUtilities.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectHash.h"
#include "Misc/PackageName.h"

namespace ICCombatNiagaraAuthoring
{
const FString CaptureColor=TEXT("CustomHLSLOutput = Particles.Color;");
void Expression(UNiagaraNodeFunctionCall* Module,FName Target,const FNiagaraTypeDefinition& Type,const FString& Code)
{
    const auto Handle=FNiagaraParameterHandle::CreateAliasedModuleParameterHandle(
        FNiagaraParameterHandle::CreateModuleParameterHandle(Target),Module);
    auto& Override=FNiagaraStackGraphUtilities::GetOrCreateStackFunctionInputOverridePin(*Module,Handle,Type,FGuid(),FGuid());
    auto* Graph=Module->GetGraph();
    auto* Node=NewObject<UNiagaraNodeCustomHlsl>(Graph,NAME_None,RF_Transactional);
    Node->ScriptUsage=ENiagaraScriptUsage::Function;
    Node->Signature.Name=FName(*(TEXT("IC_")+Target.ToString().Replace(TEXT("."),TEXT("_"))));
    Node->Signature.Inputs={FNiagaraVariable(FNiagaraTypeDefinition::GetParameterMapDef(),TEXT("Map"))};
    Node->Signature.Outputs={FNiagaraVariable(Type,TEXT("CustomHLSLOutput"))};
    // CustomHlsl is an editor property; use reflection because its setter is
    // private to NiagaraEditor in the installed engine's MinimalAPI build.
    FindFProperty<FStrProperty>(Node->GetClass(),TEXT("CustomHlsl"))->SetPropertyValue_InContainer(Node,Code);
    Graph->AddNode(Node,false,false);Node->CreateNewGuid();
    static_cast<UEdGraphNode*>(Node)->AllocateDefaultPins();
    UEdGraphPin* Map=nullptr;UEdGraphPin* Value=nullptr;
    for(auto* Pin:Node->Pins){if(Pin->Direction==EGPD_Input&&Pin->PinName==TEXT("Map"))Map=Pin;if(Pin->Direction==EGPD_Output&&Pin->PinName==TEXT("CustomHLSLOutput"))Value=Pin;}
    auto* OverrideNode=Override.GetOwningNode();UEdGraphPin* Previous=nullptr;
    for(auto* Pin:OverrideNode->Pins)if(Pin->Direction==EGPD_Input&&Pin->LinkedTo.Num()&&Pin->PinType.PinSubCategoryObject==FNiagaraTypeDefinition::GetParameterMapDef().GetStruct())Previous=Pin->LinkedTo[0];
    check(Map&&Value&&Previous);Map->MakeLinkTo(Previous);Value->MakeLinkTo(&Override);
}
template<class T> void User(UNiagaraSystem* System,FName Name,const FNiagaraTypeDefinition& Type,const T& Value)
{
    FNiagaraVariable Variable(Type,Name);Variable.SetValue(Value);
    System->GetExposedParameters().AddParameter(Variable,true);
    System->GetExposedParameters().SetParameterValue(Value,Variable,true);
}
UNiagaraNodeFunctionCall* Module(UNiagaraNodeOutput* Output,const TCHAR* Path)
{
    auto* Script=LoadObject<UNiagaraScript>(nullptr,Path);check(Script);
    return FNiagaraStackGraphUtilities::AddScriptModuleToStack(Script,*Output);
}
void Parameters(UNiagaraSystem* System)
{
    User(System,TEXT("User.IC_Color"),FNiagaraTypeDefinition::GetColorDef(),FLinearColor(.5f,.8f,1,1));
    User(System,TEXT("User.IC_Duration"),FNiagaraTypeDefinition::GetFloatDef(),.24f);
    User(System,TEXT("User.IC_Radius"),FNiagaraTypeDefinition::GetFloatDef(),220.f);
    User(System,TEXT("User.IC_Angle"),FNiagaraTypeDefinition::GetFloatDef(),90.f);
    User(System,TEXT("User.IC_Slope"),FNiagaraTypeDefinition::GetFloatDef(),.22f);
    User(System,TEXT("User.IC_Width"),FNiagaraTypeDefinition::GetFloatDef(),2.f);
    User(System,TEXT("User.IC_Floor"),FNiagaraTypeDefinition::GetFloatDef(),-83.f);
    User(System,TEXT("User.IC_Scale"),FNiagaraTypeDefinition::GetVec3Def(),FVector3f(1));
}
void AddMeshEmitter(UNiagaraSystem* System,FName Shape,int32 Part=0)
{
    auto* Emitter=NewObject<UNiagaraEmitter>(System,NAME_None,RF_Transactional);
    UNiagaraEmitterFactoryNew::InitializeEmitter(Emitter,false);
    auto* Data=Emitter->GetLatestEmitterData();Data->bLocalSpace=true;Data->bDeterminism=true;
    Data->InterpolatedSpawnMode=ENiagaraInterpolatedSpawnMode::NoInterpolation;
    Data->SpawnScriptProps.Script->SetUsage(ENiagaraScriptUsage::ParticleSpawnScript);
    auto* Graph=CastChecked<UNiagaraScriptSource>(Data->GraphSource)->NodeGraph.Get();
    auto* EmitterUpdate=Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::EmitterUpdateScript);
    auto* Spawn=Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::ParticleSpawnScript);
    auto* Update=Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::ParticleUpdateScript);
    Module(EmitterUpdate,TEXT("/Niagara/Modules/Emitter/EmitterState.EmitterState"));
    auto* Burst=Module(EmitterUpdate,TEXT("/Niagara/Modules/Emitter/SpawnBurst_Instantaneous.SpawnBurst_Instantaneous"));
    const bool Arc=Shape==TEXT("Slash")||Shape==TEXT("Range"),Impact=Shape==TEXT("Impact");
    const int32 Num=Shape==TEXT("Range")?14:Arc||Impact?12:1;
    const auto CountHandle=FNiagaraParameterHandle::CreateAliasedModuleParameterHandle(FNiagaraParameterHandle(TEXT("Module.Spawn Count")),Burst);
    auto& Count=FNiagaraStackGraphUtilities::GetOrCreateStackFunctionInputOverridePin(*Burst,CountHandle,FNiagaraTypeDefinition::GetIntDef(),FGuid(),FGuid());Count.DefaultValue=FString::FromInt(Num);
    auto Rapid=FNiagaraUtilities::ConvertVariableToRapidIterationConstantName(FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(),CountHandle.GetParameterHandleString()),*Emitter->GetUniqueEmitterName(),Data->EmitterUpdateScriptProps.Script->GetUsage());
    Rapid.SetValue(Num);Data->EmitterUpdateScriptProps.Script->RapidIterationParameters.SetParameterData(Rapid.GetData(),Rapid,true);
    auto* Index=FNiagaraStackGraphUtilities::AddParameterModuleToStack({FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(),TEXT("Particles.IC_Index"))},*Spawn,INDEX_NONE,{TEXT("0")});
    Expression(Index,TEXT("Particles.IC_Index"),FNiagaraTypeDefinition::GetIntDef(),TEXT("CustomHLSLOutput = ExecIndex();"));
    FString Code=TEXT("int i = Particles.IC_Index; float t = saturate(Engine.System.Age / max(User.IC_Duration, 0.001)); float3 a = float3(0,0,0); float3 b = float3(0,0,1); float expand = 1.0;\n");
    FString Position,Scale,Rotation;const TCHAR* MeshName=TEXT("Sphere");
    if(Arc)
    {
        MeshName=TEXT("Cylinder");
        Code+=TEXT("float halfAngle = User.IC_Angle * 0.008726646; float aa = -halfAngle + 2.0*halfAngle*i/12.0; float bb = -halfAngle + 2.0*halfAngle*(i+1)/12.0; a = float3(User.IC_Radius*cos(aa),User.IC_Radius*sin(aa),0); b = float3(User.IC_Radius*cos(bb),User.IC_Radius*sin(bb),0);\n");
        if(Shape==TEXT("Range"))Code+=TEXT("float edge=(i==12?-halfAngle:halfAngle); float ax=(i>=12?0.0:a.x); float ay=(i>=12?0.0:a.y); float bx=(i>=12?User.IC_Radius*cos(edge):b.x); float by=(i>=12?User.IC_Radius*sin(edge):b.y); a=float3(ax,ay,User.IC_Floor); b=float3(bx,by,User.IC_Floor);\n");
        else Code+=TEXT("a.z = -12.0+a.y*User.IC_Slope; b.z = -12.0+b.y*User.IC_Slope;\n");
    }
    else if(Impact)
    {
        MeshName=TEXT("Cylinder");
        Code+=TEXT("float pitch=fmod(float(i),3.0)*1.04719755; float yaw=i*2.39982772; float3 dir=float3(cos(pitch)*cos(yaw),cos(pitch)*sin(yaw),sin(pitch)); a=dir*3.0; b=dir*18.0; expand=1.0+t*1.6;\n");
    }
    if(Arc||Impact)
    {
        Position=TEXT("(a+b)*0.5*expand*User.IC_Scale");
        Scale=TEXT("float3(User.IC_Width/50.0,User.IC_Width/50.0,length(b-a)/100.0)*expand*User.IC_Scale");
        // The CPU VectorVM compiler cannot swizzle a normalize() expression.
        Code+=TEXT("float dx=b.x-a.x; float dy=b.y-a.y; float dz=b.z-a.z; float inv=rsqrt(max(dx*dx+dy*dy+dz*dz,0.0001)); float qw=1.0+dz*inv; float qlen=rsqrt(max(2.0*qw,0.0001));\n");
        Rotation=TEXT("float4(-dy*inv*qlen,dx*inv*qlen,0.0,qw*qlen)");
    }
    else if(Shape==TEXT("Trail"))
    {MeshName=TEXT("Cylinder");Position=TEXT("float3(-26,0,0)*User.IC_Scale");Scale=TEXT("float3(User.IC_Width/50.0,User.IC_Width/50.0,0.55)*User.IC_Scale");Rotation=TEXT("float4(0,0.70710678,0,0.70710678)");}
    else if(Shape==TEXT("Arrow")&&Part==1)
    {MeshName=TEXT("Cone");Position=TEXT("float3(6,0,0)*User.IC_Scale");Scale=TEXT("float3(0.09,0.09,0.16)*User.IC_Scale");Rotation=TEXT("float4(0,0.70710678,0,0.70710678)");}
    else
    {Position=TEXT("float3(0,0,0)");Scale=Shape==TEXT("Arrow")?TEXT("float3(0.28,0.035,0.035)*User.IC_Scale"):TEXT("float3(0.14,0.14,0.14)*User.IC_Scale");Rotation=TEXT("float4(0,0,0,1)");}
    FString Color=TEXT("User.IC_Color");
    if(Arc||Impact)Color=TEXT("User.IC_Color * (1.0-t)");
    if(Shape==TEXT("Slash"))Color+=TEXT(" * (float(i)/12.0 <= t*1.8 ? 1.0 : 0.0)");
    const TArray<FNiagaraVariable> Vars={FNiagaraVariable(FNiagaraTypeDefinition::GetPositionDef(),TEXT("Particles.Position")),FNiagaraVariable(FNiagaraTypeDefinition::GetVec3Def(),TEXT("Particles.Scale")),FNiagaraVariable(FNiagaraTypeDefinition::GetQuatDef(),TEXT("Particles.MeshOrientation")),FNiagaraVariable(FNiagaraTypeDefinition::GetColorDef(),TEXT("Particles.Color")),FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(),TEXT("Particles.Lifetime")),FNiagaraVariable(FNiagaraTypeDefinition::GetBoolDef(),TEXT("Particles.Alive"))};
    const TArray<FString> Defaults={TEXT("0,0,0"),TEXT("1,1,1"),TEXT("0,0,0,1"),TEXT("1,1,1,1"),TEXT("1"),TEXT("true")};
    for(auto* Output:{Spawn,Update})
    {
        auto* Values=FNiagaraStackGraphUtilities::AddParameterModuleToStack(Vars,*Output,INDEX_NONE,Defaults);
        Expression(Values,TEXT("Particles.Position"),FNiagaraTypeDefinition::GetPositionDef(),Code+TEXT("CustomHLSLOutput = ")+Position+TEXT(";"));
        Expression(Values,TEXT("Particles.Scale"),FNiagaraTypeDefinition::GetVec3Def(),Code+TEXT("CustomHLSLOutput = ")+Scale+TEXT(";"));
        Expression(Values,TEXT("Particles.MeshOrientation"),FNiagaraTypeDefinition::GetQuatDef(),Code+TEXT("CustomHLSLOutput = ")+Rotation+TEXT(";"));
        Expression(Values,TEXT("Particles.Color"),FNiagaraTypeDefinition::GetColorDef(),Code+TEXT("CustomHLSLOutput = ")+Color+TEXT(";"));
        Expression(Values,TEXT("Particles.Alive"),FNiagaraTypeDefinition::GetBoolDef(),TEXT("CustomHLSLOutput = Engine.System.Age < User.IC_Duration;"));
    }
    auto* Renderer=NewObject<UNiagaraMeshRendererProperties>(Emitter);
    FNiagaraMeshRendererMeshProperties Mesh;Mesh.Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),MeshName,MeshName));Renderer->Meshes.Reset();Renderer->Meshes.Add(Mesh);
    Renderer->bOverrideMaterials=true;FNiagaraMeshMaterialOverride Mat;Mat.ExplicitMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IsekaiClass/VFX/CombatEffect/Materials/M_IC_CombatParticle.M_IC_CombatParticle"));Renderer->OverrideMaterials.Add(Mat);
    Emitter->AddRenderer(Renderer,Data->Version.VersionGuid);
    FNiagaraEditorUtilities::AddEmitterToSystem(*System,*Emitter,Data->Version.VersionGuid);
}
void AddChoreographyEmitter(UNiagaraSystem* System, FName Shape, float Variant, int32 Layer)
{
    auto* Emitter = NewObject<UNiagaraEmitter>(System, NAME_None, RF_Transactional);
    UNiagaraEmitterFactoryNew::InitializeEmitter(Emitter, false);
    auto* Data = Emitter->GetLatestEmitterData();
    Data->bLocalSpace = true;
    Data->bDeterminism = true;
    Data->InterpolatedSpawnMode = ENiagaraInterpolatedSpawnMode::NoInterpolation;
    Data->SpawnScriptProps.Script->SetUsage(ENiagaraScriptUsage::ParticleSpawnScript);
    auto* Graph = CastChecked<UNiagaraScriptSource>(Data->GraphSource)->NodeGraph.Get();
    auto* EmitterUpdate = Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::EmitterUpdateScript);
    auto* Spawn = Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::ParticleSpawnScript);
    auto* Update = Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::ParticleUpdateScript);
    Module(EmitterUpdate, TEXT("/Niagara/Modules/Emitter/EmitterState.EmitterState"));
    auto* Burst = Module(EmitterUpdate, TEXT("/Niagara/Modules/Emitter/SpawnBurst_Instantaneous.SpawnBurst_Instantaneous"));

    const bool bBloom = Shape == TEXT("Bloom") || Shape == TEXT("SpringBloom");
    const bool bLantern = Shape == TEXT("DawnLantern");
    const bool bPetalMesh = Shape == TEXT("SpringBloom") && Layer == 0;
    const int32 Count = Layer == 0 ? (bPetalMesh ? 1 : bBloom ? 64 : bLantern ? 56 : 32) : Layer == 1 ? 26 : 11;
    const auto CountHandle = FNiagaraParameterHandle::CreateAliasedModuleParameterHandle(
        FNiagaraParameterHandle(TEXT("Module.Spawn Count")), Burst);
    auto& CountPin = FNiagaraStackGraphUtilities::GetOrCreateStackFunctionInputOverridePin(
        *Burst, CountHandle, FNiagaraTypeDefinition::GetIntDef(), FGuid(), FGuid());
    CountPin.DefaultValue = FString::FromInt(Count);
    auto Rapid = FNiagaraUtilities::ConvertVariableToRapidIterationConstantName(
        FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), CountHandle.GetParameterHandleString()),
        *Emitter->GetUniqueEmitterName(), Data->EmitterUpdateScriptProps.Script->GetUsage());
    Rapid.SetValue(Count);
    Data->EmitterUpdateScriptProps.Script->RapidIterationParameters.SetParameterData(Rapid.GetData(), Rapid, true);

    auto* Index = FNiagaraStackGraphUtilities::AddParameterModuleToStack(
        {FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("Particles.IC_Index"))}, *Spawn, INDEX_NONE, {TEXT("0")});
    Expression(Index, TEXT("Particles.IC_Index"), FNiagaraTypeDefinition::GetIntDef(), TEXT("CustomHLSLOutput = ExecIndex();"));

    FString Hlsl = FString::Printf(TEXT(
        "float i = float(Particles.IC_Index); float u = i / %d.0; float seed = %.5f;"
        "float n = frac(i * 0.6180339 + seed); float angle = u * 6.2831853 + seed;"
        "float age = Engine.System.Age / max(0.025, User.IC_Duration);"
        "float t = saturate((age - %s) / %s);"
        "float ease = 1.0 - (1.0-t)*(1.0-t);"
        "float span = User.IC_Radius * (0.78 + 0.28 * seed);"
        "float3 a = float3(0,0,0); float3 b = float3(0,0,1); float visibility = 1.0;"
        "float width = 2.0; float gain = 1.0;"),
        Count, Variant, Layer == 0 ? TEXT("0.0") : Layer == 1 ? TEXT("0.09") : TEXT("0.24"),
        Layer == 0 ? TEXT("0.70") : Layer == 1 ? TEXT("0.84") : TEXT("0.76"));

    if (Layer == 0)
    {
        if (bPetalMesh)
        {
            Hlsl += TEXT("visibility=saturate(t*8.0);");
        }
        else if (bBloom)
        {
            Hlsl += TEXT(
                "float petal=floor(i/8.0); float u0=frac(i/8.0); float u1=u0+0.125;"
                "float theta=petal*0.785398+seed*0.4+t*0.24;"
                "float opening=saturate((t-petal*0.015)*4.2);"
                "float r0=(0.22+0.66*sin(u0*3.141593))*span*opening;"
                "float r1=(0.22+0.66*sin(u1*3.141593))*span*opening;"
                "float a0=theta+0.29*(u0-0.5); float a1=theta+0.29*(u1-0.5);"
                "float z0=0.025+sin(u0*3.141593)*lerp(0.58,0.18,opening);"
                "float z1=0.025+sin(u1*3.141593)*lerp(0.58,0.18,opening);"
                "a=float3(cos(a0)*r0,sin(a0)*r0,z0*span);"
                "b=float3(cos(a1)*r1,sin(a1)*r1,z1*span);"
                "width=1.1+2.6*sin(u0*3.141593); visibility=opening; gain=1.95;");
        }
        else if (bLantern)
        {
            Hlsl += TEXT(
                "float h=span*(0.68+0.35*ease); float r=span*(0.12+0.08*ease);"
                "float theta=fmod(i,8.0)*0.785398+t*0.88; float next=theta+0.785398;"
                "float3 rim=float3(cos(theta)*r,sin(theta)*r,h);"
                "float3 rimNext=float3(cos(next)*r,sin(next)*r,h);"
                "float cap=step(24.0,i)-step(32.0,i); float ground=step(32.0,i);"
                "float top=step(8.0,i)-step(16.0,i); float foot=step(16.0,i)-step(24.0,i);"
                "float3 capOffset=float3(0,0,r*0.52);"
                "float3 capScale=float3(0.61,0.61,1.0);"
                "float floorTheta=(i-32.0)*0.261799; float floorNext=floorTheta+0.261799;"
                "float disk=span*(0.25+0.63*ease);"
                "float3 floorA=float3(cos(floorTheta)*disk,sin(floorTheta)*disk,1.0);"
                "float3 floorB=float3(cos(floorNext)*disk,sin(floorNext)*disk,1.0);"
                "a=rim*(1.0-cap-ground)+(rim*capScale+capOffset)*cap+floorA*ground;"
                "b=rimNext*(1.0-cap-ground-top-foot)+(rimNext*capScale+capOffset)*cap+floorB*ground"
                "+float3(0,0,h+r*1.30)*top+float3(0,0,h-r*1.05)*foot;"
                "width=lerp(3.1,1.8,ground); visibility=saturate(t*5.0); gain=lerp(2.25,1.33,ground);");
        }
        else if (Shape == TEXT("Filament") || Shape == TEXT("Lattice"))
        {
            Hlsl += TEXT(
                "float k=floor(i/8.0); float f=frac(i/8.0); float g=f+0.125; float az=k*1.570796+seed;"
                "float ja=sin(f*27.0+k*7.3+seed*5.0)*(0.08+f*0.10);"
                "float jb=sin(g*27.0+k*7.3+seed*5.0)*(0.08+g*0.10);"
                "a=float3(cos(az)*f-sin(az)*ja,sin(az)*f+cos(az)*ja,0.12+abs(ja)*0.5)*span*ease;"
                "b=float3(cos(az)*g-sin(az)*jb,sin(az)*g+cos(az)*jb,0.12+abs(jb)*0.5)*span*ease;"
                "width=lerp(3.1,0.7,g); visibility=saturate((t*2.1-f)*8.0); gain=1.93;");
        }
        else if (Shape == TEXT("Shear") || Shape == TEXT("Feather") || Shape == TEXT("Wake"))
        {
            Hlsl += TEXT(
                "float side=floor(i/16.0); float f=frac(i/16.0); float g=f+0.0625;"
                "float aa=-1.38+2.74*f+side*0.48; float bb=-1.38+2.74*g+side*0.48;"
                "float sweep=(0.7+0.28*ease)*(1.0-side*0.22);"
                "a=float3(cos(aa),sin(aa),sin(aa)*(seed-0.30))*span*sweep;"
                "b=float3(cos(bb),sin(bb),sin(bb)*(seed-0.30))*span*sweep;"
                "width=0.52+sin(f*3.14159)*3.9; gain=lerp(2.1,0.82,side);"
                "visibility=saturate((t*2.7-f)*10.0);");
        }
        else if (Shape == TEXT("Rain") || Shape == TEXT("Needle") || Shape == TEXT("Lance"))
        {
            Hlsl += TEXT(
                "float wave=0.14+0.48*n; float r=span*(0.12+u*0.72);"
                "float3 base=float3(cos(angle)*r,sin(angle)*r,0);"
                "float z=(1.0-t)*span*(0.75+n*0.93);"
                "a=base+float3(0,0,z); b=a+float3(-span*0.18*n,0,span*wave);"
                "width=0.8+2.2*n; visibility=saturate((t*2.4-n)*7.0); gain=1.68;");
        }
        else
        {
            const float Height = Shape == TEXT("Veil") ? .64f : Shape == TEXT("Crown") ? .48f :
                Shape == TEXT("Orbit") ? .33f : Shape == TEXT("Petals") ? .24f : .06f;
            const float Pulse = Shape == TEXT("Well") ? -1.f : 1.f;
            Hlsl += FString::Printf(TEXT(
                "float delta=0.19634954; float r=span*(%.1f>0 ? (0.19+0.81*ease) : (1.05-0.80*ease));"
                "float facet=0.82+0.18*cos((angle+t)*6.0); float next=0.82+0.18*cos((angle+delta+t)*6.0);"
                "float z=span*%.3f; float z0=0.15+sin(angle+1.6*t)*0.85; float z1=0.15+sin(angle+delta+1.6*t)*0.85;"
                "a=float3(cos(angle)*r*facet,sin(angle)*r*facet,z*z0);"
                "b=float3(cos(angle+delta)*r*next,sin(angle+delta)*r*next,z*z1);"
                "width=1.5+2.0*n; gain=1.50;"), Pulse, Height);
        }
    }
    else if (Layer == 1 && bBloom)
    {
        Hlsl += TEXT(
            "float theta=angle+t*2.8; float r=span*(0.12+0.33*n)*ease;"
            "float z=span*(0.05+(0.38+0.72*n)*ease);"
            "a=float3(cos(theta)*r,sin(theta)*r,z);"
            "b=a+float3(0,0,span*(0.064+0.23*n)*(1.0-0.66*t));"
            "visibility=saturate((t*3.4-n)*5.3); width=0.62+1.33*n; gain=1.17+n*1.04;");
    }
    else if (Layer == 1 && bLantern)
    {
        Hlsl += TEXT(
            "float theta=angle+t*2.1; float r=span*(0.18+0.58*n)*ease;"
            "float z=span*(0.06+(1.07-0.59*n)*(1.0-t));"
            "a=float3(cos(theta)*r,sin(theta)*r,z);"
            "b=a+float3(0,0,span*(0.035+0.16*n));"
            "visibility=saturate((t*4.1-n)*5.0); width=0.68+1.25*n; gain=1.27+n*1.14;");
    }
    else if (Layer == 1)
    {
        Hlsl += TEXT(
            "float theta=angle*3.0+n*2.0; float r=span*ease*(0.35+0.57*n);"
            "float z=span*max(0.0,(1.10+n)*t-1.67*t*t)*(0.42+0.56*n);"
            "a=float3(cos(theta)*r,sin(theta)*r,z);"
            "b=a+float3(cos(theta),sin(theta),0.25+n*0.7)*span*(0.023+0.13*n)*(1.0-0.68*t);"
            "visibility=saturate((t*3.4-n)*5.0); width=0.41+1.44*n; gain=0.93+n*1.17;");
    }
    else
    {
        Hlsl += TEXT(
            "float drift=angle+t*1.7; float r=span*(0.2+0.68*n)*(0.82+t*0.25);"
            "a=float3(cos(drift)*r,sin(drift)*r,span*(0.09+0.32*n+0.18*t));"
            "b=a+float3(0,0,3.0+9.0*n);"
            "visibility=0.4+0.6*sin(t*3.14159); width=1.15+1.85*n; gain=0.82;");
    }
    Hlsl += TEXT(
        "float3 d=b-a; float inv=rsqrt(max(dot(d,d),0.0001));"
        "float qw=1.0+d.z*inv; float qr=rsqrt(max(2.0*qw,0.0001));"
        "float fade = visibility * (1.0-t)*(1.0-t*0.30);");

    const TArray<FNiagaraVariable> Variables = {
        {FNiagaraTypeDefinition::GetPositionDef(), TEXT("Particles.Position")},
        {FNiagaraTypeDefinition::GetVec3Def(), TEXT("Particles.Scale")},
        {FNiagaraTypeDefinition::GetQuatDef(), TEXT("Particles.MeshOrientation")},
        {FNiagaraTypeDefinition::GetColorDef(), TEXT("Particles.Color")},
        {FNiagaraTypeDefinition::GetBoolDef(), TEXT("Particles.Alive")},
    };
    for (auto* Output : {Spawn, Update})
    {
        auto* Values = FNiagaraStackGraphUtilities::AddParameterModuleToStack(Variables, *Output, INDEX_NONE,
            {TEXT("0,0,0"), TEXT("1,1,1"), TEXT("0,0,0,1"), TEXT("1,1,1,1"), TEXT("true")});
        Expression(Values, TEXT("Particles.Position"), FNiagaraTypeDefinition::GetPositionDef(),
            Hlsl + TEXT("CustomHLSLOutput=(a+b)*0.5*User.IC_Scale;"));
        Expression(Values, TEXT("Particles.Scale"), FNiagaraTypeDefinition::GetVec3Def(),
            Hlsl + (bPetalMesh
                ? TEXT("float opening=0.16+0.84*ease; CustomHLSLOutput=float3(opening,opening,1.1-0.48*ease)*User.IC_Scale;")
                : TEXT("CustomHLSLOutput=float3(width/50.0,width/50.0,length(d)/100.0)*max(fade,0.001)*User.IC_Scale;")));
        Expression(Values, TEXT("Particles.MeshOrientation"), FNiagaraTypeDefinition::GetQuatDef(),
            Hlsl + TEXT("CustomHLSLOutput=float4(-d.y*inv*qr,d.x*inv*qr,0.0,qw*qr);"));
        Expression(Values, TEXT("Particles.Color"), FNiagaraTypeDefinition::GetColorDef(),
            Hlsl + (bPetalMesh
                ? TEXT("CustomHLSLOutput=float4(User.IC_Color.rgb*1.06,fade);")
                : TEXT("CustomHLSLOutput=float4(User.IC_Color.rgb*gain*(0.75+0.25*n)*fade,fade);")));
        Expression(Values, TEXT("Particles.Alive"), FNiagaraTypeDefinition::GetBoolDef(),
            TEXT("CustomHLSLOutput=Engine.System.Age < User.IC_Duration;"));
    }

    auto* Renderer = NewObject<UNiagaraMeshRendererProperties>(Emitter);
    FNiagaraMeshRendererMeshProperties Mesh;
    const TCHAR* MeshName = Layer == 0 ? TEXT("Cylinder") : Layer == 1 ? TEXT("Cone") : TEXT("Sphere");
    Mesh.Mesh = bPetalMesh
        ? LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S25/Geometry/SM_IC_SpringBloom.SM_IC_SpringBloom"))
        : LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),MeshName,MeshName));
    Renderer->Meshes.Reset();
    Renderer->Meshes.Add(Mesh);
    Renderer->bOverrideMaterials = true;
    FNiagaraMeshMaterialOverride Material;
    Material.ExplicitMat = bPetalMesh
        ? LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S25/Geometry/M_IC_SpringBloomPetal.M_IC_SpringBloomPetal"))
        : LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IsekaiClass/VFX/CombatEffect/Materials/M_IC_CombatParticle.M_IC_CombatParticle"));
    Renderer->OverrideMaterials.Add(Material);
    Emitter->AddRenderer(Renderer, Data->Version.VersionGuid);
    FNiagaraEditorUtilities::AddEmitterToSystem(*System, *Emitter, Data->Version.VersionGuid);
}

}
#endif

UNiagaraSystem* UICCombatVFXSetupLibrary::CreateCombatNiagara(const FString& Path,FName Shape)
{
#if WITH_EDITOR
    using namespace ICCombatNiagaraAuthoring;
    if(!Path.StartsWith(TEXT("/Game/IsekaiClass/VFX/CombatEffect/")))return nullptr;
    if(auto* Existing=LoadObject<UNiagaraSystem>(nullptr,*Path))return Existing;
    auto* System=NewObject<UNiagaraSystem>(CreatePackage(*Path),*FPackageName::GetLongPackageAssetName(Path),RF_Public|RF_Standalone|RF_Transactional);
    UNiagaraSystemFactoryNew::InitializeSystem(System,true);
    Parameters(System);AddMeshEmitter(System,Shape);if(Shape==TEXT("Arrow"))AddMeshEmitter(System,Shape,1);
    System->RequestCompile(true);System->WaitForCompilationComplete(false,false);
    FAssetRegistryModule::AssetCreated(System);System->MarkPackageDirty();
    return System;
#else
    return nullptr;
#endif
}
UNiagaraSystem* UICCombatVFXSetupLibrary::CreateSkillChoreographyLayer(
    const FString& Path, FName Shape, float Variant, FLinearColor Color, float Duration)
{
#if WITH_EDITOR
    using namespace ICCombatNiagaraAuthoring;
    if (!Path.StartsWith(TEXT("/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/"))) return nullptr;
    if (auto* Existing = LoadObject<UNiagaraSystem>(nullptr, *Path, nullptr, LOAD_NoWarn)) return Existing;
    auto* System = NewObject<UNiagaraSystem>(CreatePackage(*Path), *FPackageName::GetLongPackageAssetName(Path),
        RF_Public | RF_Standalone | RF_Transactional);
    UNiagaraSystemFactoryNew::InitializeSystem(System, true);
    Parameters(System);
    SetCombatNiagaraPreviewDefaults(System, Color, Duration);
    for (int32 Layer = 0; Layer < 3; ++Layer) AddChoreographyEmitter(System, Shape, Variant, Layer);
    if (!CompileCombatNiagara(System)) return nullptr;
    FAssetRegistryModule::AssetCreated(System);
    System->MarkPackageDirty();
    return System;
#else
    return nullptr;
#endif
}

bool UICCombatVFXSetupLibrary::IsCombatNiagaraReady(UNiagaraSystem* System)
{
    if(!System)return false;
#if WITH_EDITOR
    if(System->HasOutstandingCompilationRequests())return false;
    for(const auto& Handle:System->GetEmitterHandles())if(auto* Data=Handle.GetEmitterData())
        if(Data->SpawnScriptProps.Script->GetLastCompileStatus()==ENiagaraScriptCompileStatus::NCS_Error||Data->UpdateScriptProps.Script->GetLastCompileStatus()==ENiagaraScriptCompileStatus::NCS_Error)return false;
    return System->GetSystemSpawnScript()->GetLastCompileStatus()!=ENiagaraScriptCompileStatus::NCS_Error;
#else
    return System->IsReadyToRun();
#endif
}

UNiagaraSystem* UICCombatVFXSetupLibrary::DuplicateCombatNiagara(const FString& Path,UNiagaraSystem* Source)
{
#if WITH_EDITOR
    using namespace ICCombatNiagaraAuthoring;
    if(!Source||!Path.StartsWith(TEXT("/Game/IsekaiClass/VFX/CombatEffect/")))return nullptr;
    if(auto* Existing=LoadObject<UNiagaraSystem>(nullptr,*Path))return Existing;
    auto* System=DuplicateObject<UNiagaraSystem>(Source,CreatePackage(*Path),*FPackageName::GetLongPackageAssetName(Path));
    Parameters(System);
    const bool bUsesSpline=Path.EndsWith(TEXT("_Path"));
    if(bUsesSpline)
        ForEachObjectWithOuter(System,[](UObject* Object)
        {
            if(auto* Spline=Cast<UNiagaraDataInterfaceSpline>(Object))
                Spline->SourceMode=ENDISpline_SourceMode::AttachParentOnly;
        },true);
    // Imported ScaleColor modules read Initial.Color. Attribute trimming can
    // discard that state after adding the tint backup/restore expressions.
    System->SetTrimAttributesOnCook(false);
    for(const auto& Handle:System->GetEmitterHandles())if(auto* Data=Handle.GetEmitterData())
    {
        if(!bUsesSpline)Data->bLocalSpace=true;
        auto* Graph=CastChecked<UNiagaraScriptSource>(Data->GraphSource)->NodeGraph.Get();
        auto* Spawn=Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::ParticleSpawnScript);
        auto* Update=Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::ParticleUpdateScript);
        if(!Spawn||!Update)continue;
        TArray<FNiagaraVariable> BaseVars={FNiagaraVariable(FNiagaraTypeDefinition::GetColorDef(),TEXT("Particles.IC_UntintedColor"))};
        auto* Capture=FNiagaraStackGraphUtilities::AddParameterModuleToStack(BaseVars,*Spawn,INDEX_NONE,{TEXT("1,1,1,1")});
        Expression(Capture,TEXT("Particles.IC_UntintedColor"),FNiagaraTypeDefinition::GetColorDef(),CaptureColor);
        auto* Restore=FNiagaraStackGraphUtilities::AddParameterModuleToStack({FNiagaraVariable(FNiagaraTypeDefinition::GetColorDef(),TEXT("Particles.Color"))},*Update,0,{TEXT("1,1,1,1")});
        Expression(Restore,TEXT("Particles.Color"),FNiagaraTypeDefinition::GetColorDef(),TEXT("CustomHLSLOutput = Particles.IC_UntintedColor;"));
        auto* Remember=FNiagaraStackGraphUtilities::AddParameterModuleToStack(BaseVars,*Update,INDEX_NONE,{TEXT("1,1,1,1")});
        Expression(Remember,TEXT("Particles.IC_UntintedColor"),FNiagaraTypeDefinition::GetColorDef(),CaptureColor);
        for(auto* Output:{Spawn,Update})
        {
            auto* Tint=FNiagaraStackGraphUtilities::AddParameterModuleToStack({FNiagaraVariable(FNiagaraTypeDefinition::GetColorDef(),TEXT("Particles.Color"))},*Output,INDEX_NONE,{TEXT("1,1,1,1")});
            Expression(Tint,TEXT("Particles.Color"),FNiagaraTypeDefinition::GetColorDef(),TEXT("CustomHLSLOutput = Particles.IC_UntintedColor * User.IC_Color;"));
        }
    }
    System->RequestCompile(true);System->WaitForCompilationComplete(false,false);System->SetFlags(RF_Public|RF_Standalone);
    FAssetRegistryModule::AssetCreated(System);System->MarkPackageDirty();return System;
#else
    return nullptr;
#endif
}

bool UICCombatVFXSetupLibrary::SetCombatNiagaraPreviewDefaults(UNiagaraSystem* System,FLinearColor Color,float Duration)
{
#if WITH_EDITOR
    if(!System||!System->GetPathName().StartsWith(TEXT("/Game/IsekaiClass/VFX/CombatEffect/New_Skill/")))return false;
    using namespace ICCombatNiagaraAuthoring;
    User(System,TEXT("User.IC_Color"),FNiagaraTypeDefinition::GetColorDef(),Color);
    User(System,TEXT("User.IC_Duration"),FNiagaraTypeDefinition::GetFloatDef(),FMath::Max(.01f,Duration));
    System->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}

bool UICCombatVFXSetupLibrary::DumpCombatNiagara(UNiagaraSystem* System)
{
#if WITH_EDITOR
    if(!System)return false;
    auto* Dump=IConsoleManager::Get().FindConsoleVariable(TEXT("fx.ForceNiagaraTranslatorDump"));
    const int32 OldDump=Dump?Dump->GetInt():0;if(Dump)Dump->Set(1);
    System->RequestCompile(true);System->WaitForCompilationComplete(false,false);
    if(Dump)Dump->Set(OldDump);
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("CombatVFXDiagnostics")/System->GetName();IFileManager::Get().MakeDirectory(*Folder,true);
    auto Save=[&](UNiagaraScript* Script,const FString& Name){if(Script)FFileHelper::SaveStringToFile(Script->GetVMExecutableData().LastHlslTranslation,*(Folder/(Name+TEXT(".hlsl"))));};
    Save(System->GetSystemSpawnScript(),TEXT("SystemSpawn"));Save(System->GetSystemUpdateScript(),TEXT("SystemUpdate"));
    int32 Index=0;for(const auto& Handle:System->GetEmitterHandles())if(auto* Data=Handle.GetEmitterData())
    {const FString Prefix=FString::FromInt(Index++);Save(Data->EmitterSpawnScriptProps.Script,Prefix+TEXT("EmitterSpawn"));Save(Data->EmitterUpdateScriptProps.Script,Prefix+TEXT("EmitterUpdate"));Save(Data->SpawnScriptProps.Script,Prefix+TEXT("ParticleSpawn"));Save(Data->UpdateScriptProps.Script,Prefix+TEXT("ParticleUpdate"));}
    return true;
#else
    return false;
#endif
}

UNiagaraSystem* UICCombatVFXSetupLibrary::CreateSimpleSwordSlash(const FString& Path,UNiagaraSystem* Source,UStaticMesh* SlashMesh,UMaterialInterface* Material)
{
#if WITH_EDITOR
    using namespace ICCombatNiagaraAuthoring;
    if(!Source||!SlashMesh||!Material||!Path.StartsWith(TEXT("/Game/IsekaiClass/VFX/CombatEffect/NormalAttack/")))return nullptr;
    if(auto* Existing=LoadObject<UNiagaraSystem>(nullptr,*Path))return Existing;
    // Keep a derived copy of the owned effect, but reduce it to one crescent mesh.
    auto* System=DuplicateObject<UNiagaraSystem>(Source,CreatePackage(*Path),*FPackageName::GetLongPackageAssetName(Path));
    TSet<FGuid> OldHandles;
    for(const auto& Handle:System->GetEmitterHandles())OldHandles.Add(Handle.GetId());
    System->RemoveEmitterHandlesById(OldHandles);
    Parameters(System);
    auto* Emitter=NewObject<UNiagaraEmitter>(System,NAME_None,RF_Transactional);
    UNiagaraEmitterFactoryNew::InitializeEmitter(Emitter,false);
    auto* Data=Emitter->GetLatestEmitterData();Data->bLocalSpace=true;Data->bDeterminism=true;
    Data->InterpolatedSpawnMode=ENiagaraInterpolatedSpawnMode::NoInterpolation;
    Data->SpawnScriptProps.Script->SetUsage(ENiagaraScriptUsage::ParticleSpawnScript);
    auto* Graph=CastChecked<UNiagaraScriptSource>(Data->GraphSource)->NodeGraph.Get();
    auto* EmitterUpdate=Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::EmitterUpdateScript);
    auto* Spawn=Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::ParticleSpawnScript);
    auto* Update=Graph->FindEquivalentOutputNode(ENiagaraScriptUsage::ParticleUpdateScript);
    Module(EmitterUpdate,TEXT("/Niagara/Modules/Emitter/EmitterState.EmitterState"));
    auto* Burst=Module(EmitterUpdate,TEXT("/Niagara/Modules/Emitter/SpawnBurst_Instantaneous.SpawnBurst_Instantaneous"));
    const auto CountHandle=FNiagaraParameterHandle::CreateAliasedModuleParameterHandle(FNiagaraParameterHandle(TEXT("Module.Spawn Count")),Burst);
    auto& Count=FNiagaraStackGraphUtilities::GetOrCreateStackFunctionInputOverridePin(*Burst,CountHandle,FNiagaraTypeDefinition::GetIntDef(),FGuid(),FGuid());Count.DefaultValue=TEXT("1");
    auto Rapid=FNiagaraUtilities::ConvertVariableToRapidIterationConstantName(FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(),CountHandle.GetParameterHandleString()),*Emitter->GetUniqueEmitterName(),Data->EmitterUpdateScriptProps.Script->GetUsage());
    Rapid.SetValue(1);Data->EmitterUpdateScriptProps.Script->RapidIterationParameters.SetParameterData(Rapid.GetData(),Rapid,true);
    const TArray<FNiagaraVariable> Vars={
        FNiagaraVariable(FNiagaraTypeDefinition::GetPositionDef(),TEXT("Particles.Position")),
        FNiagaraVariable(FNiagaraTypeDefinition::GetVec3Def(),TEXT("Particles.Scale")),
        FNiagaraVariable(FNiagaraTypeDefinition::GetQuatDef(),TEXT("Particles.MeshOrientation")),
        FNiagaraVariable(FNiagaraTypeDefinition::GetColorDef(),TEXT("Particles.Color")),
        FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(),TEXT("Particles.Lifetime")),
        FNiagaraVariable(FNiagaraTypeDefinition::GetBoolDef(),TEXT("Particles.Alive"))};
    const TArray<FString> Defaults={TEXT("0,0,0"),TEXT("1,1,1"),TEXT("0,0,0,1"),TEXT("1,1,1,1"),TEXT("1"),TEXT("true")};
    for(auto* Output:{Spawn,Update})
    {
        auto* Values=FNiagaraStackGraphUtilities::AddParameterModuleToStack(Vars,*Output,INDEX_NONE,Defaults);
        Expression(Values,TEXT("Particles.Position"),FNiagaraTypeDefinition::GetPositionDef(),TEXT("CustomHLSLOutput = float3(0,0,0);"));
        Expression(Values,TEXT("Particles.Scale"),FNiagaraTypeDefinition::GetVec3Def(),TEXT("CustomHLSLOutput = float3(1,1,1);"));
        // The material keeps a 104-degree sector. Rotate it so its leading edge is the live blade.
        Expression(Values,TEXT("Particles.MeshOrientation"),FNiagaraTypeDefinition::GetQuatDef(),TEXT("CustomHLSLOutput = float4(0,0,-0.43837115,0.89879405);"));
        Expression(Values,TEXT("Particles.Color"),FNiagaraTypeDefinition::GetColorDef(),TEXT("float t = saturate(Engine.System.Age / max(User.IC_Duration, 0.001)); float tail = saturate((t-0.35)/0.65); float fade = saturate(t / 0.12) * (1.0-tail*tail*(3.0-2.0*tail)); CustomHLSLOutput = float4(User.IC_Color.rgb,min(1.0,User.IC_Color.a)*fade);"));
        Expression(Values,TEXT("Particles.Lifetime"),FNiagaraTypeDefinition::GetFloatDef(),TEXT("CustomHLSLOutput = max(User.IC_Duration,0.001);"));
        Expression(Values,TEXT("Particles.Alive"),FNiagaraTypeDefinition::GetBoolDef(),TEXT("CustomHLSLOutput = Engine.System.Age < User.IC_Duration;"));
    }
    auto* Renderer=NewObject<UNiagaraMeshRendererProperties>(Emitter);
    FNiagaraMeshRendererMeshProperties Mesh;Mesh.Mesh=SlashMesh;Renderer->Meshes.Reset();Renderer->Meshes.Add(Mesh);
    Renderer->bOverrideMaterials=true;FNiagaraMeshMaterialOverride Override;Override.ExplicitMat=Material;Renderer->OverrideMaterials.Add(Override);
    Emitter->AddRenderer(Renderer,Data->Version.VersionGuid);
    FNiagaraEditorUtilities::AddEmitterToSystem(*System,*Emitter,Data->Version.VersionGuid);
    System->RequestCompile(true);System->WaitForCompilationComplete(false,false);
    System->SetFlags(RF_Public|RF_Standalone);FAssetRegistryModule::AssetCreated(System);System->MarkPackageDirty();
    return IsCombatNiagaraReady(System)?System:nullptr;
#else
    return nullptr;
#endif
}
bool UICCombatVFXSetupLibrary::CompileCombatNiagara(UNiagaraSystem* System)
{
#if WITH_EDITOR
    if(!System)return false;System->RequestCompile(true);System->WaitForCompilationComplete(true,false);
    return IsCombatNiagaraReady(System);
#else
    return System!=nullptr;
#endif
}
bool UICCombatVFXSetupLibrary::RepairCombatNiagaraColor(UNiagaraSystem* System)
{
#if WITH_EDITOR
    if(!System||!System->GetPathName().StartsWith(TEXT("/Game/IsekaiClass/VFX/CombatEffect/")))return false;
    System->SetTrimAttributesOnCook(false);
    for(const auto& Handle:System->GetEmitterHandles())if(auto* Data=Handle.GetEmitterData())
    {
        auto* Source=Cast<UNiagaraScriptSource>(Data->GraphSource);if(!Source)continue;
        for(const auto& GraphNode:Source->NodeGraph->Nodes)if(auto* Node=Cast<UNiagaraNodeCustomHlsl>(GraphNode.Get()))
            if(Node->Signature.Name==TEXT("IC_Particles_IC_UntintedColor"))
            {
                auto* Property=FindFProperty<FStrProperty>(Node->GetClass(),TEXT("CustomHlsl"));
                Property->SetPropertyValue_InContainer(Node,ICCombatNiagaraAuthoring::CaptureColor);
                Node->MarkNodeRequiresSynchronization(TEXT("Preserve original color and Initial.Color while tinting"),true);
            }
    }
    System->MarkPackageDirty();return CompileCombatNiagara(System);
#else
    return false;
#endif
}
int32 UICCombatVFXSetupLibrary::GetCombatParticleCount(UNiagaraComponent* Component)
{
#if WITH_EDITOR
    if(Component)if(auto Controller=Component->GetSystemInstanceController())
    {Controller->WaitForConcurrentTickAndFinalize();if(auto* Instance=Controller->GetSystemInstance_Unsafe()){int32 Count=0;for(const auto& Emitter:Instance->GetEmitters())Count+=Emitter->GetNumParticles();return Count;}}
#endif
    return -1;
}
FString UICCombatVFXSetupLibrary::DescribeCombatParticles(UNiagaraComponent* Component)
{
    FString Result;
#if WITH_EDITOR
    if(Component)if(auto Controller=Component->GetSystemInstanceController())
    {
        Controller->WaitForConcurrentTickAndFinalize();if(auto* Instance=Controller->GetSystemInstance_Unsafe())for(const auto& Emitter:Instance->GetEmitters())if(Emitter->GetNumParticles()>0)
        {
            const auto& Data=Emitter->GetParticleData();
            if(Emitter->GetSimTarget()==ENiagaraSimTarget::GPUComputeSim||!Data.GetCurrentData()||Data.GetCurrentData()->GetNumInstances()==0)
            {Result+=FString::Printf(TEXT("Count=%d GPU/no CPU readback "),Emitter->GetNumParticles());continue;}
            FNiagaraDataSetAccessor<FVector3f> Scale(Data,TEXT("Scale"));auto ScaleReader=Scale.GetReader(Data.GetCurrentData());
            FNiagaraDataSetAccessor<FLinearColor> Color(Data,TEXT("Color"));auto ColorReader=Color.GetReader(Data.GetCurrentData());
            Result+=FString::Printf(TEXT("Count=%d Scale=%s Color=%s "),Emitter->GetNumParticles(),*ScaleReader.GetSafe(0,FVector3f(-1)).ToString(),*ColorReader.GetSafe(0,FLinearColor::Black).ToString());
        }
    }
#endif
    return Result;
}
