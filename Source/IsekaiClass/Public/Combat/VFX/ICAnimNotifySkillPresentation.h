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
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<USoundBase> Sound;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Volume = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Pitch = 1.f;
};

/** The montage preview has its own presentation. Gameplay uses combat cues and confirmed hits. */
UCLASS(meta=(DisplayName="IC Skill Presentation Preview"))
class ISEKAICLASS_API UICAnimNotifySkillPresentation : public UAnimNotify
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Presentation") FICSkillPresentationBeat Beat;

    virtual FString GetNotifyName_Implementation() const override;
    virtual bool ShouldFireInEditor() override { return true; }
    virtual void Notify(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference) override;
};
