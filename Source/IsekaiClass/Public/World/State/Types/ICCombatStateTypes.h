// 전투에서 기록해야 하는 재사용 시간, 효과와 상태를 표현합니다.
// 캐릭터를 다시 불러오거나 전투 수치를 검사할 때 같은 형식을 씁니다.

#pragma once
#include "CoreMinimal.h"
#include "ICCombatStateTypes.generated.h"


USTRUCT(BlueprintType)
struct FICActiveEffectState
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FGuid InstanceID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName EffectID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName SourceEntityID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 Stacks = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bInfinite = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bHarmful = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double ExpiresAtPlaySecond = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double NextTickPlaySecond = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double RemainingShield = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TMap<FName, double> CapturedMagnitudes;
    /** Food preparation captures this once; later buff changes cannot alter the meal. */
    double ModifierPotency() const
    {
        const double* Value=CapturedMagnitudes.Find(TEXT("ItemPotency"));
        return Value&&FMath::IsFinite(*Value)?FMath::Clamp(*Value,1.,1.25):1.;
    }
    double ScaleMultiplier(double Base) const { return FMath::Max(.01,1.+(Base-1.)*ModifierPotency()); }
};

USTRUCT(BlueprintType)
struct FICCombatState
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<FICActiveEffectState> Effects;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TMap<FName, double> SkillReadyAtPlaySecond;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double LastCapturedPlaySecond = 0;
};
