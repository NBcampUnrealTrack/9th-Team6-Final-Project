// 맵 위에 떨어진 아이템의 외형과 획득 상호작용을 다룹니다.
// 플레이어가 주운 아이템이 가방에 들어가면 월드에 보이던 오브젝트를 정리합니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Inventory/Types/ICPlayerItemTypes.h"
#include "World/State/Types/ICWorldProgressStateTypes.h"
#include "ICDroppedItem.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class AICPlayerController;

UCLASS(Blueprintable)
class ISEKAICLASS_API AICDroppedItem : public AActor
{
    GENERATED_BODY()
public:
    AICDroppedItem();
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(BlueprintReadOnly) FGuid RecordID;
    UPROPERTY(BlueprintReadOnly) FName DropID;
    UPROPERTY(BlueprintReadOnly) FPlayerItemInstance Item;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Label;
    void Initialize(const FICDropState& Record);
    void TryPickup(AICPlayerController* Controller);
};
