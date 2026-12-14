// 전투 사건이 발생했을 때 연결된 화면 효과나 소리를 실행합니다.
// 발동 알림에 담긴 위치와 대상에 따라 플레이어에게 사건을 보여 줍니다.

#pragma once
#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "Data/Rows/Combat/ICCombatTypes.h"
#include "ICCombatCueNotify.generated.h"

UCLASS()
class ISEKAICLASS_API UICCombatCuePayload : public UObject
{
    GENERATED_BODY()
public:
    UPROPERTY() FICCombatPresentation Presentation;
    UPROPERTY() bool bImpact = false;
};

UCLASS(Blueprintable)
class ISEKAICLASS_API UICCombatCueNotify : public UGameplayCueNotify_Static
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, Category="IC|Cue") TSoftObjectPtr<UNiagaraSystem> DefaultVFX;
    UPROPERTY(EditDefaultsOnly, Category="IC|Cue") TSoftObjectPtr<USoundBase> DefaultSound;
    virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;
};
