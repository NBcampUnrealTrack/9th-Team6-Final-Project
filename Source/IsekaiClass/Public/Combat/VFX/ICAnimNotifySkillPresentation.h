// 스킬 애니메이션의 지정 프레임에서 보여 줄 연출을 요청합니다.
// 애니메이션 알림은 제작자가 타임라인에 찍어 두는 표시로, 효과가 재생되는 시점을 알려 줍니다.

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
    /** 같은 경로 이펙트를 정면 기준 여러 각도(도)로 뿌린다. 비어 있으면 정면 하나. 부채꼴 브레스용. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> PathYawOffsets;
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
private:
    void PlayLoadedBeat(USkeletalMeshComponent* Mesh, bool bPreview);
};
