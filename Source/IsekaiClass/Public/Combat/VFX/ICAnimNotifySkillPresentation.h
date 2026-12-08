#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "Data/Rows/Combat/ICCombatVFXRow.h"
#include "ICAnimNotifySkillPresentation.generated.h"

class USoundBase;

USTRUCT(BlueprintType)
struct FICSkillPresentationBeat
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Label;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Time = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Socket;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Offset = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float TravelDistance = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float TravelSeconds = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICNiagaraEffect> Effects;
    /** Optional in-world spline effect whose endpoints follow the casting socket and target. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftClassPtr<AActor> PathEffectBlueprint;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) float PathLifetimeSeconds = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) float PathMaximumDistance = 1800.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<USoundBase> Sound;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Volume = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Pitch = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bPlayDuringGameplay = false;
};

/** Motion effects use montage timing. Impact effects use the gameplay cue on the affected actor. */
UCLASS(meta=(DisplayName="IC Skill Presentation"))
class ISEKAICLASS_API UICAnimNotifySkillPresentation : public UAnimNotify
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Presentation") FICSkillPresentationBeat Beat;

    virtual FString GetNotifyName_Implementation() const override;
#if WITH_EDITOR
    virtual bool ShouldFireInEditor() override { return true; }
#endif
    virtual void Notify(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference) override;
};
