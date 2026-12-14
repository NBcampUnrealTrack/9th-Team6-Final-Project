// 스킬 선택 화면이나 분류에서 사용할 설정을 제작하는 보조 도구입니다.
// 스킬 데이터와 함께 화면에 들어갈 표현의 기반을 에디터에서 준비합니다.

#include "Debug/ICCombatVFXSetupLibrary.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionDesaturation.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/Crc.h"
#include "NiagaraEmitter.h"
#include "NiagaraMeshRendererProperties.h"
#include "NiagaraRibbonRendererProperties.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraSystem.h"

namespace
{
const FString Library = TEXT("/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/");
const FString PaletteFolder = Library + TEXT("PaletteMaterials/");
const FName PaletteParameter(TEXT("IC_SkillPalette"));

template <typename T>
T* AddExpression(UMaterial& Material)
{
    T* Expression = NewObject<T>(&Material, NAME_None, RF_Transactional);
    Expression->Material = &Material;
    Material.GetExpressionCollection().AddExpression(Expression);
    return Expression;
}

bool AddPaletteNodes(UMaterial& Material)
{
    UMaterialExpressionComponentMask* Hue = nullptr;
    bool bChanged = false;
    for (const EMaterialProperty Property : {MP_EmissiveColor, MP_BaseColor, MP_SubsurfaceColor})
    {
        FExpressionInput* Destination = Material.GetExpressionInputForProperty(Property);
        if (!Destination || !Destination->Expression)
        {
            continue;
        }
        if (!Hue)
        {
            UMaterialExpressionVectorParameter* Palette = AddExpression<UMaterialExpressionVectorParameter>(Material);
            Palette->ParameterName = PaletteParameter;
            Palette->DefaultValue = FLinearColor::White;
            Hue = AddExpression<UMaterialExpressionComponentMask>(Material);
            Hue->R = Hue->G = Hue->B = true;
            Hue->Input.Connect(0, Palette);
        }
        UMaterialExpressionDesaturation* Neutral = AddExpression<UMaterialExpressionDesaturation>(Material);
        Neutral->Input = *Destination;
        Neutral->LuminanceFactors = FLinearColor(.30f, .45f, .25f);
        UMaterialExpressionMultiply* Tinted = AddExpression<UMaterialExpressionMultiply>(Material);
        Tinted->A.Connect(0, Neutral);
        Tinted->B.Connect(0, Hue);
        Destination->Connect(0, Tinted);
        bChanged = true;
    }
    return bChanged;
}

void RegisterPaletteMaterial(UMaterialInterface& Material)
{
    Material.PostEditChange();
    Material.MarkPackageDirty();
    FAssetRegistryModule::AssetCreated(&Material);
}

UMaterialInterface* PaletteParent(UMaterialInterface* Source)
{
    if (!Source || Source->GetPathName().StartsWith(PaletteFolder))
    {
        return Source;
    }
    const FString Name = FString::Printf(TEXT("M_ICPalette_%s_%08x"), *Source->GetName(), FCrc::StrCrc32(*Source->GetPathName()));
    const FString Package = PaletteFolder + Name;
    if (UMaterialInterface* Existing = LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name), nullptr, LOAD_NoWarn))
    {
        return Existing;
    }
    if (UMaterialInstanceConstant* Instance = Cast<UMaterialInstanceConstant>(Source))
    {
        UMaterialInterface* Parent = PaletteParent(Instance->Parent);
        if (!Parent || Parent == Instance->Parent)
        {
            return Source;
        }
        auto* Copy = DuplicateObject<UMaterialInstanceConstant>(Instance, CreatePackage(*Package), *Name);
        Copy->SetFlags(RF_Public | RF_Standalone);
        Copy->SetParentEditorOnly(Parent);
        RegisterPaletteMaterial(*Copy);
        return Copy;
    }
    UMaterial* Material = Cast<UMaterial>(Source);
    if (!Material)
    {
        return Source;
    }
    // Distortion and other neutral materials can have no color outputs.
    const auto HasLink = [Material](EMaterialProperty Property)
    {
        const FExpressionInput* Input = Material->GetExpressionInputForProperty(Property);
        return Input && Input->Expression;
    };
    if (!HasLink(MP_EmissiveColor) && !HasLink(MP_BaseColor) && !HasLink(MP_SubsurfaceColor))
    {
        return Source;
    }
    auto* Copy = DuplicateObject<UMaterial>(Material, CreatePackage(*Package), *Name);
    Copy->SetFlags(RF_Public | RF_Standalone);
    check(AddPaletteNodes(*Copy));
    RegisterPaletteMaterial(*Copy);
    return Copy;
}

void SetPalette(FNiagaraRendererMaterialParameters& Parameters, FLinearColor Color)
{
    auto* Value = Parameters.VectorParameters.FindByPredicate([](const FNiagaraRendererMaterialVectorParameter& Parameter)
    {
        return Parameter.MaterialParameterName == PaletteParameter;
    });
    if (!Value)
    {
        Value = &Parameters.VectorParameters.AddDefaulted_GetRef();
        Value->MaterialParameterName = PaletteParameter;
    }
    Value->Value = Color;
}

bool SetMeshPalette(UNiagaraMeshRendererProperties& Renderer, FLinearColor Color)
{
    TArray<UMaterialInterface*> Materials;
    for (const auto& Entry : Renderer.Meshes)
    {
        if (!Entry.Mesh)
        {
            continue;
        }
        const int32 Count = Entry.Mesh->GetStaticMaterials().Num();
        if (Materials.Num() < Count)
        {
            Materials.SetNum(Count);
        }
        for (int32 Slot = 0; Slot < Count; ++Slot)
        {
            if (!Materials[Slot])
            {
                Materials[Slot] = Entry.Mesh->GetMaterial(Slot);
            }
        }
    }
    const bool bHadOverrides = Renderer.bOverrideMaterials;
    if (Renderer.OverrideMaterials.Num() < Materials.Num())
    {
        Renderer.OverrideMaterials.SetNum(Materials.Num());
    }
    bool bChanged = false;
    for (int32 Slot = 0; Slot < Renderer.OverrideMaterials.Num(); ++Slot)
    {
        auto& Override = Renderer.OverrideMaterials[Slot];
        UMaterialInterface* Source = bHadOverrides && Override.ExplicitMat ? Override.ExplicitMat.Get()
            : Materials.IsValidIndex(Slot) ? Materials[Slot] : nullptr;
        UMaterialInterface* Material = PaletteParent(Source);
        if (Material && Material->GetPathName().StartsWith(PaletteFolder))
        {
            Override.ExplicitMat = Material;
            Override.UserParamBinding.Parameter = FNiagaraVariable();
            bChanged = true;
        }
    }
    if (bChanged)
    {
        Renderer.bOverrideMaterials = true;
        SetPalette(Renderer.MaterialParameters, Color);
    }
    return bChanged;
}

template <typename T>
bool SetParticlePalette(T& Renderer, FLinearColor Color)
{
    UMaterialInterface* Material = PaletteParent(Renderer.Material);
    if (!Material || !Material->GetPathName().StartsWith(PaletteFolder))
    {
        return false;
    }
    Renderer.Material = Material;
    Renderer.MaterialUserParamBinding.Parameter = FNiagaraVariable();
    SetPalette(Renderer.MaterialParameters, Color);
    return true;
}
}
#endif

int32 UICCombatVFXSetupLibrary::ApplySkillNiagaraPalette(UNiagaraSystem* System,FLinearColor Color)
{
#if WITH_EDITOR
    if (!System || !System->GetPathName().StartsWith(Library))
    {
        return 0;
    }
    int32 Painted = 0;
    for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
    {
        if (const auto* Data = Handle.GetEmitterData())
        {
            for (UNiagaraRendererProperties* Renderer : Data->GetRenderers())
            {
                bool bPainted = false;
                if (auto* Sprite = Cast<UNiagaraSpriteRendererProperties>(Renderer))
                {
                    bPainted = SetParticlePalette(*Sprite, Color);
                }
                else if (auto* Ribbon = Cast<UNiagaraRibbonRendererProperties>(Renderer))
                {
                    bPainted = SetParticlePalette(*Ribbon, Color);
                }
                else if (auto* Mesh = Cast<UNiagaraMeshRendererProperties>(Renderer))
                {
                    bPainted = SetMeshPalette(*Mesh, Color);
                }
                if (bPainted)
                {
                    Renderer->PostEditChange();
                    ++Painted;
                }
            }
        }
    }
    if (Painted > 0)
    {
        System->MarkPackageDirty();
    }
    return Painted;
#else
    return 0;
#endif
}
