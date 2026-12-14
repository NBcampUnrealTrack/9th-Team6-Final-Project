// 무기를 꺼내거나 넣는 애니메이션에서 처리 시점을 알립니다.
// 타임라인에 지정한 때에 장착 화면과 무기 상태를 맞춥니다.

#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "ICWeaponAnimNotify.generated.h"

/** Reveals/hides only the weapon belonging to the active switch montage instance. */
UCLASS()
class ISEKAICLASS_API UICWeaponAnimNotify : public UAnimNotify
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|Weapons") bool bDraw = true;
    virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
    virtual FString GetNotifyName_Implementation() const override;
};
