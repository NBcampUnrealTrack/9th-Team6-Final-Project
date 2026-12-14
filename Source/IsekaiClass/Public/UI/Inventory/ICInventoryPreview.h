// 가방에서 선택한 아이템이나 캐릭터의 미리보기 표현을 관리합니다.
// 선택한 항목이 바뀌면 해당 모델이나 표시를 갱신합니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ICInventoryPreview.generated.h"

class USkeletalMeshComponent;
class USceneCaptureComponent2D;
class UPointLightComponent;
class UTextureRenderTarget2D;
class AICPlayerCharacter;

UCLASS(Transient, Blueprintable)
class ISEKAICLASS_API AICInventoryPreview : public AActor
{
    GENERATED_BODY()
public:
    AICInventoryPreview();
    UFUNCTION(BlueprintCallable,Category="IC|UI") void UpdateFromCharacter(AICPlayerCharacter* Character);
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> PortraitMesh;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Capture;
    UPROPERTY() TObjectPtr<UPointLightComponent> Light;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") TObjectPtr<UTextureRenderTarget2D> Target;
};
