// 스킬에 연결되는 애니메이션·효과 등 연출 정보를 에디터에서 구성합니다.
// 타격이나 스킬 시작 시 올바른 연출 에셋을 찾도록 데이터 연결을 맞춥니다.

#pragma once

#include "Combat/VFX/ICAnimNotifySkillPresentation.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ICSkillPresentationSetupLibrary.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;

USTRUCT(BlueprintType)
struct FICSkillMontageClip
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Animation;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SourceStart = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SourceEnd = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Duration = 0.f;
};

/** An additional, smoothly enveloped local-space rotation for an authored clip. */
USTRUCT(BlueprintType)
struct FICBossBoneMotion
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Bone;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator Rotation = FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float PhaseRadians = 0.f;
    /** Lift and return to rest once, suitable for an individual paw strike. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSingleStroke = false;
};

UCLASS()
class ISEKAICLASS_API UICSkillPresentationSetupLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="IC|Editor")
    static bool BakeSkillMotion(UAnimSequence* Output, USkeletalMesh* PreviewMesh,
        const TArray<FICSkillMontageClip>& Clips);

    /** Adds a transiently enveloped rotation to bones on an already baked sequence. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor")
    static bool AddBossBoneMotion(UAnimSequence* Output, const TArray<FICBossBoneMotion>& Motions);

    /** Evaluate an exact animation pose for an isolated editor preview capture. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor")
    static bool SetBossPreviewTime(USkeletalMeshComponent* Component, float TimeSeconds);

    UFUNCTION(BlueprintCallable, Category="IC|Editor")
    static bool AuthorSkillMontage(UAnimMontage* Montage, USkeletalMesh* PreviewMesh,
        const TArray<FICSkillMontageClip>& Clips, const TArray<FICSkillPresentationBeat>& Beats);
};
