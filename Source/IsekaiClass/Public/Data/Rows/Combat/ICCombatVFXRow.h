// 스킬에 연결할 시각 효과와 재생 설정을 한 줄에 저장합니다.
// 효과의 Unreal 에셋과 위치 등 연출에 필요한 정보를 전투 코드가 읽습니다.

#pragma once
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ICCombatVFXRow.generated.h"
class UNiagaraSystem;
class USoundBase;

/** Visual controls never alter damage, collision or the authored attack timing. */
USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICNiagaraEffect
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bEnabled=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TSoftObjectPtr<UNiagaraSystem> System;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FLinearColor Color=FLinearColor::White;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="0")) float Intensity=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FVector Scale=FVector::OneVector;
    /** Imported systems scale their component; IC-authored systems consume User.IC_Scale. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bUseComponentScale=false;
    /** Zero follows the particle asset or the projectile's lifetime. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="0")) float Duration=0;
    /** Set for imported assets with a fixed authored lifetime, to retime them. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="0")) float ReferenceDuration=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FVector Offset=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FRotator Rotation=FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="0.01")) float WidthCm=2;
};

/** Shared by DT_IC_Class combo stages and DT_IC_Skill/DT_IC_SkillEffect. */
USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICCombatVFXRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FText Description;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FICNiagaraEffect Slash;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FICNiagaraEffect Range;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FICNiagaraEffect Projectile;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FICNiagaraEffect Trail;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FICNiagaraEffect Cast;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FICNiagaraEffect Impact;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FICNiagaraEffect> CastLayers;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FICNiagaraEffect> ImpactLayers;
    /** Played once on release, even when no target is hit. Impact audio is handled by the combat cue. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TSoftObjectPtr<USoundBase> ReleaseSound;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bCastAtTarget=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bImpactFollowsTarget=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bImpactAtFeet=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bCompactNearbyImpact=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SlashSlope=.22f;
    /** Normal sword afterimages follow the live blade instead of drawing a fixed damage cone. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bFollowWeaponSwing=false;
    /** Retain the original mesh effect if a Niagara asset is missing. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bLegacyMeshFallback=true;
};
