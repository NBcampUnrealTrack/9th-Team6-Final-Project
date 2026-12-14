// 집 안의 수족관과 물고기 표시를 관리합니다.
// 저장된 배치 정보를 읽어 수족관을 플레이 화면에 보여 주는 역할입니다.

#pragma once

#include "Interaction/ICInteractionActor.h"
#include "ICAquarium.generated.h"

UCLASS(Blueprintable)
class ISEKAICLASS_API AICAquarium : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICAquarium();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Glass;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class USkeletalMeshComponent> Fish;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FGuid PieceID;

private:
    FName SelectedFish;
    float SwimTime = 0;
    FString Prefix() const;
    UFUNCTION() void RefreshFish();
};
