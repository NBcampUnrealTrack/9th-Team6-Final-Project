#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AnimationPolishTools.generated.h"
class UFinalBossPhaseSet;

UCLASS()
class BOSSTEST2_API UAnimationPolishTools : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="Boss Test|Editor")
    static bool PrepareMotionAssets();
    UFUNCTION(BlueprintCallable,Category="Boss Test|Editor")
    static bool PrepareDroppedWeaponAsset(UFinalBossPhaseSet* PhaseSet);
};
