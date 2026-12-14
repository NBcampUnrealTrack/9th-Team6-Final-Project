// NPC 위에 보이는 퀘스트 상태 표식을 그립니다.
// 수락하거나 완료 가능한 상태 등 현재 진행 정보를 보고 표시를 바꿉니다.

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
    TWeakObjectPtr<class UTextBlock> DisplayedText;
    int32 DisplayedMarker = INDEX_NONE;
    float RefreshRemaining=0;
};
