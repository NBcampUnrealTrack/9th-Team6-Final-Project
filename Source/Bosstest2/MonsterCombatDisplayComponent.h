// 몬스터 전투에서 화면과 모델로 표시할 상태를 갱신합니다.
// 현재 전투 상태가 바뀌면 관련 표식이나 연출을 실제 오브젝트에 반영합니다.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MonsterCombatDisplayComponent.generated.h"

class UTextRenderComponent;

UENUM(BlueprintType)
enum class EMonsterCombatStage : uint8
{
    Unconfigured,
    Idle,
    Windup,
    DamageCheck,
    Recovery,
    Dead,
    Active,
    PhaseTransition
};

UENUM(BlueprintType)
enum class EMonsterAttackDisplayShape : uint8
{
    Circle,
    Sector,
    Lane
};

USTRUCT(BlueprintType)
struct FMonsterCombatDisplayState
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText AttackName;

    UPROPERTY(BlueprintReadOnly)
    FText StatusLine;

    UPROPERTY(BlueprintReadOnly)
    bool bUsePhaseColor = false;

    UPROPERTY(BlueprintReadOnly)
    FLinearColor PhaseColor = FLinearColor::White;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EMonsterAttackDisplayShape Shape = EMonsterAttackDisplayShape::Circle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bUseFixedCenter = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FVector Center = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FVector Facing = FVector::ForwardVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float HalfAngleDegrees = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float LaneHalfWidth = 220.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MinRange = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MaxRange = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EMonsterCombatStage Stage = EMonsterCombatStage::Unconfigured;

    UPROPERTY(BlueprintReadOnly)
    float WindupDurationSeconds = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float WindupRemainingSeconds = 0.0f;
};

// Reusable research display: the attack implementation supplies the same ranges used for damage.
UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class BOSSTEST2_API UMonsterCombatDisplayComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMonsterCombatDisplayComponent();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintCallable, Category="Combat Display")
    void SetDisplayState(const FMonsterCombatDisplayState& State);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat Display")
    bool bShowAttackRange = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat Display")
    bool bShowAttackName = true;

    /** 머리 위 상태 글씨(패턴 이름·선딜 카운트다운). 끄면 바닥 범위 표시만 남는다. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat Display")
    bool bShowStatusText = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat Display")
    bool bShowWindupTiming = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat Display", meta=(ClampMin="10.0"))
    float TextSize = 32.0f;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UTextRenderComponent> StatusText;

    FMonsterCombatDisplayState CurrentState;
    FString LastText;
};

