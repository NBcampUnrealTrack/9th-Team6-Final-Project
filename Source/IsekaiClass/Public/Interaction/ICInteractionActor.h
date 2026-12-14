// 플레이어가 가까이에서 사용할 수 있는 월드 오브젝트의 공통 기반입니다.
// 현재 상호작용이 가능한지 확인하고 실제 요청을 오브젝트 종류별 처리에 넘깁니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ICInteractionActor.generated.h"
class UStaticMeshComponent;
class UTextRenderComponent;
class AICPlayerController;
UCLASS(Blueprintable)
class ISEKAICLASS_API AICInteractionActor : public AActor
{
    GENERATED_BODY()
public:
    AICInteractionActor();
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Shape;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UTextRenderComponent> Label;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Interaction") FText InteractionText;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FName Action;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Interaction") FName WorkAnchorID;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FName ContainerID;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bHome=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bAccessGranted=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Interaction") FName ItemID;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Interaction",meta=(ClampMin="1")) int32 ItemCount=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Interaction") bool bDestroyAfterUse=false;
    UFUNCTION(BlueprintPure,Category="IC|Interaction") virtual FText GetInteractionText() const;
    UFUNCTION(BlueprintNativeEvent,BlueprintCallable,Category="IC|Interaction") bool TryInteract(AICPlayerController* Controller);
};
