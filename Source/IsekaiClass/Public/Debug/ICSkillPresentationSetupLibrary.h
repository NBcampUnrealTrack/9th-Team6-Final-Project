#pragma once

#include "Combat/VFX/ICAnimNotifySkillPresentation.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ICSkillPresentationSetupLibrary.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class UAnimSequence;
class USkeletalMesh;

USTRUCT(BlueprintType)
struct FICSkillMontageClip
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Animation;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SourceStart = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SourceEnd = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Duration = 0.f;
};

UCLASS()
class ISEKAICLASS_API UICSkillPresentationSetupLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="IC|Editor")
    static bool BakeSkillMotion(UAnimSequence* Output, USkeletalMesh* PreviewMesh,
        const TArray<FICSkillMontageClip>& Clips);

    UFUNCTION(BlueprintCallable, Category="IC|Editor")
    static bool AuthorSkillMontage(UAnimMontage* Montage, USkeletalMesh* PreviewMesh,
        const TArray<FICSkillMontageClip>& Clips, const TArray<FICSkillPresentationBeat>& Beats);
};
