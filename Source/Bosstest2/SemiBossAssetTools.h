// 중간 보스 외형, 모션과 테스트 에셋을 준비하는 에디터 도구입니다.
// 같은 과정으로 관련 보스 자산을 정비할 때 사용합니다.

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
