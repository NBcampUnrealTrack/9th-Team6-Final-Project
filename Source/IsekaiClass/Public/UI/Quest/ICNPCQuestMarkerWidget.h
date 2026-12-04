#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICNPCQuestMarkerWidget.generated.h"

UCLASS(Blueprintable)
class ISEKAICLASS_API UICNPCQuestMarkerWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="IC|Quest") void SetNPC(class AICNPCBase* Value);
    UFUNCTION(BlueprintCallable, Category="IC|Quest") void RefreshMarker();
protected:
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
    /** Distance in Unreal units at which an available quest becomes visible. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="IC|Quest", meta=(ClampMin="0", Units="cm"))
    float AvailableQuestDisplayDistance = 1000.f;
private:
    TWeakObjectPtr<class AICNPCBase> NPC;
    float RefreshRemaining=0;
};
