// 전투 연출 에셋을 프로젝트 설정에 맞게 준비하는 에디터 도구입니다.
// 효과를 스킬이나 타격 위치와 연결할 때 반복 작업을 줄입니다.

#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ICCombatVFXSetupLibrary.generated.h"
class UNiagaraSystem;
class UNiagaraComponent;
class UStaticMesh;
class UMaterialInterface;

/** Editor authoring for the editable combat effects; no editor code is cooked. */
UCLASS()
class ISEKAICLASS_API UICCombatVFXSetupLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="IC|Editor")
    static UNiagaraSystem* CreateCombatNiagara(const FString& Path,FName Shape);
    UFUNCTION(BlueprintCallable,Category="IC|Editor")
    static UNiagaraSystem* DuplicateCombatNiagara(const FString& Path,UNiagaraSystem* Source);
    UFUNCTION(BlueprintCallable,Category="IC|Editor")
    static UNiagaraSystem* CreateSkillChoreographyLayer(const FString& Path, FName Shape, float Variant, FLinearColor Color, float Duration);
    UFUNCTION(BlueprintCallable,Category="IC|Editor")
    static UNiagaraSystem* CreateSimpleSwordSlash(const FString& Path,UNiagaraSystem* Source,UStaticMesh* SlashMesh,UMaterialInterface* Material);
    UFUNCTION(BlueprintPure,Category="IC|Editor")
    static bool IsCombatNiagaraReady(UNiagaraSystem* System);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool CompileCombatNiagara(UNiagaraSystem* System);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool RepairCombatNiagaraColor(UNiagaraSystem* System);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool SetCombatNiagaraPreviewDefaults(UNiagaraSystem* System,FLinearColor Color,float Duration);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static int32 ApplySkillNiagaraPalette(UNiagaraSystem* System,FLinearColor Color);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool DumpCombatNiagara(UNiagaraSystem* System);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static int32 GetCombatParticleCount(UNiagaraComponent* Component);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static FString DescribeCombatParticles(UNiagaraComponent* Component);
};
