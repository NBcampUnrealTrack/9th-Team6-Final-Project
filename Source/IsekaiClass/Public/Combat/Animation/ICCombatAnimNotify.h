// 공격 애니메이션의 정해진 시점에 타격이나 전투 동작을 요청합니다.
// 캐릭터가 휘두르는 모습과 게임이 타격을 처리하는 시점을 동기화합니다.

#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "ICCombatAnimNotify.generated.h"
UCLASS()
class ISEKAICLASS_API UICCombatAnimNotify : public UAnimNotify
{
    GENERATED_BODY()
public:
    virtual void Notify(USkeletalMeshComponent* MeshComp,UAnimSequenceBase* Animation,const FAnimNotifyEventReference& EventReference) override;
    virtual FString GetNotifyName_Implementation() const override;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Combat") FName Event=TEXT("AN_EffectCommit");
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Combat",meta=(ClampMin="0")) int32 HitIndex=0;
};
