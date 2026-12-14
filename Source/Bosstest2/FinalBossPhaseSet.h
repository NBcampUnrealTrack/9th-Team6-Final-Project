// 최종 보스의 단계별 패턴과 전환 설정을 담습니다.
// 체력이나 전투 조건이 바뀌면 다음 단계에서 사용할 설정을 찾습니다.

#pragma once

#include "CoreMinimal.h"
#include "MonsterPatternSet.h"
#include "FinalBossPhaseSet.generated.h"

class USkeletalMesh;
class UParticleSystem;
class UMaterialInterface;
class UNiagaraSystem;
class UStaticMesh;

UENUM(BlueprintType)
enum class EFinalBossExecution : uint8
{
    Cleave, LineSlam, Quake, SoulBolt, RiftCross, SoulMines,
    MeteorRain, ExpandingRing, Worldbreaker, RiftFan
};

UENUM(BlueprintType)
enum class EFinalBossTransitionStage : uint8
{
    None, Awakening, Defeat, Smoke, Reviving
};

USTRUCT(BlueprintType)
struct FFinalBossAttackPattern
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FMonsterAttackPattern Attack;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    EFinalBossExecution Execution = EFinalBossExecution::Cleave;

    // Prefer this pattern at the phase's harassment distance, without changing its hit geometry.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Selection")
    bool bRangedHarass = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1",ClampMax="10"))
    int32 PulseCount = 3;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.2"))
    float PulseInterval = 0.75f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.2"))
    float ActiveSeconds = 1.8f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="20"))
    float RingHalfWidth = 150.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="30",ClampMax="300"))
    float SweepDegrees = 220.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fan", meta=(ClampMin="2",ClampMax="7"))
    int32 FanLaneCount = 3;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fan", meta=(ClampMin="10",ClampMax="150"))
    float FanSpreadDegrees = 60.0f;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="FX")
    TObjectPtr<UNiagaraSystem> WindupEffect;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="FX",meta=(ClampMin="20"))
    float WindupEffectRadius = 250.0f;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="FX")
    TObjectPtr<UParticleSystem> ImpactEffect;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="FX",meta=(ClampMin="0.1",ClampMax="5"))
    float ImpactEffectScale = 1.0f;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="FX")
    FLinearColor EffectColor = FLinearColor(1.0f,0.025f,0.015f,1.0f);
};

USTRUCT(BlueprintType)
struct FFinalBossPhaseDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText PhaseName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FLinearColor Color = FLinearColor::Green;

    // Phase 1 starts at 1.0. Later phases enter when health reaches this fraction.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0",ClampMax="1"))
    float EnterHealthFraction = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="100"))
    float MoveSpeed = 320.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0",Units="cm"))
    float RangedHarassDistance = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.5"))
    float TransitionSeconds = 1.8f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UAnimSequenceBase> TransitionAnimation;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FFinalBossAttackPattern> Patterns;
};

UCLASS(BlueprintType)
class BOSSTEST2_API UFinalBossPhaseSet : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FFinalBossPhaseDefinition> Phases;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Awakening")
    TObjectPtr<USkeletalMesh> AwakenedMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Awakening")
    TObjectPtr<UParticleSystem> AwakeningEffect;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Awakening")
    TObjectPtr<UMaterialInterface> AwakeningVeilMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Awakening", meta=(ClampMin="0.4",ClampMax="0.6"))
    float AppearanceSwapFraction = 0.5f;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Awakening")
    TObjectPtr<UNiagaraSystem> AwakeningAbsorptionEffect;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection")
    TObjectPtr<USkeletalMesh> ResurrectedMesh;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection")
    TObjectPtr<UAnimSequenceBase> DefeatAnimation;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection")
    TObjectPtr<UParticleSystem> ResurrectionSmokeEffect;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection")
    TObjectPtr<UMaterialInterface> ResurrectionSmokeMaterial;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection")
    TObjectPtr<UMaterialInterface> ResurrectionSmokeSpriteMaterial;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection",meta=(ClampMin="1"))
    float DefeatSeconds=2.6f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection",meta=(ClampMin="2"))
    float SmokeSeconds=3.0f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection",meta=(ClampMin="0.5"))
    float ReviveSeconds=1.3f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection",meta=(ClampMin="0.1",ClampMax="1"))
    float RevivedHealthFraction=1.0f;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection|Dropped Weapon")
    TObjectPtr<UStaticMesh> DroppedWeaponMesh;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection|Dropped Weapon")
    FName DroppedWeaponBone;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection|Dropped Weapon")
    int32 WeaponMaterialIndex=INDEX_NONE;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection|Dropped Weapon")
    TObjectPtr<UMaterialInterface> WeaponHiddenMaterial;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Resurrection|Dropped Weapon",meta=(ClampMin="1"))
    float DroppedWeaponSeconds=3.0f;
};
