// 전투 모션을 에디터에서 점검하고 손보는 도구입니다.
// 보스나 몬스터의 동작과 장착 연출에 필요한 애니메이션 에셋을 다룹니다.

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
