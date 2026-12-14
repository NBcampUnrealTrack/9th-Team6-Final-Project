// NPC가 찾아갈 월드 기준 지점을 표시합니다.
// 집이나 작업 위치의 ID를 정해 NPC 일정 데이터와 실제 배치를 연결합니다.

#pragma once

#include "CoreMinimal.h"
#include "World/Anchors/ICWorldAnchor.h"
#include "ICNPCWorldAnchor.generated.h"

class UArrowComponent;
class UTextRenderComponent;


UCLASS(Blueprintable)
class ISEKAICLASS_API AICNPCWorldAnchor : public AICWorldAnchor
{
    GENERATED_BODY()

public:
    AICNPCWorldAnchor();
    virtual void PostLoad() override;
    virtual void OnConstruction(const FTransform& Transform) override;


    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|NPC Anchor")
    TObjectPtr<UArrowComponent> FacingArrow;


    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|NPC Anchor")
    TObjectPtr<UTextRenderComponent> AnchorLabel;

private:
    void RefreshEditorLabel();
};
