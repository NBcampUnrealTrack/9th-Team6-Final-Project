#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SemiBossAssetTools.generated.h"
class UParticleSystem;
class UMaterialInterface;

// Editor authoring only; the saved assets run without editor modules in a game build.
UCLASS()
class BOSSTEST2_API USemiBossAssetTools : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="Boss Test|Editor")
    static bool CreateSemiBossBehaviorTree();
    UFUNCTION(BlueprintCallable,Category="Boss Test|Editor")
    static bool ConfigureFinalBossAttackObserver();
    UFUNCTION(BlueprintCallable,Category="Boss Test|Editor")
    static bool CreateSoftResurrectionSmoke(UParticleSystem* Source,UMaterialInterface* Material);
};
