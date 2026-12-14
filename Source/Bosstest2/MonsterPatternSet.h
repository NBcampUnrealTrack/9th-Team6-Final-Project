// 일반 몬스터에 지정할 수 있는 공격 패턴 묶음을 정의합니다.
// AI가 거리와 현재 상태에 맞는 패턴을 찾을 때 기준이 됩니다.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Animation/AnimSequenceBase.h"
#include "MonsterPatternSet.generated.h"

UENUM(BlueprintType)
enum class EMonsterPatternExecution : uint8
{
    Strike,
    Charge,
    TargetArea
};

USTRUCT(BlueprintType)
struct FMonsterAttackPattern
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern")
    FName PatternId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern")
    TObjectPtr<UAnimSequenceBase> Animation = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern", meta=(ClampMin="0.0", Units="Centimeters"))
    float MinRange = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern", meta=(ClampMin="0.0", Units="Centimeters"))
    float MaxRange = 500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern", meta=(ClampMin="0.0"))
    float SelectionWeight = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern", meta=(ClampMin="0.0", Units="Seconds"))
    float CooldownSeconds = 1.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern", meta=(ClampMin="0.0"))
    float Damage = 8.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern", meta=(ClampMin="0.0", Units="Seconds"))
    float DamageDelaySeconds = 0.35f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern|Execution")
    EMonsterPatternExecution Execution = EMonsterPatternExecution::Strike;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern|Execution", meta=(ClampMin="0.0", ClampMax="180.0"))
    float HitHalfAngleDegrees = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern|Execution", meta=(ClampMin="1.0"))
    float AreaRadius = 500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern|Execution", meta=(ClampMin="1.0"))
    float ChargeDistance = 1400.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern|Execution", meta=(ClampMin="1.0"))
    float ChargeSpeed = 1400.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern|Execution", meta=(ClampMin="1.0"))
    float ChargeHalfWidth = 220.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pattern|Execution", meta=(ClampMin="0.15", Units="Seconds"))
    float RecoverySeconds = 0.7f;
};

UCLASS(BlueprintType)
class BOSSTEST2_API UMonsterPatternSet : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Patterns")
    TArray<FMonsterAttackPattern> Patterns;
};




