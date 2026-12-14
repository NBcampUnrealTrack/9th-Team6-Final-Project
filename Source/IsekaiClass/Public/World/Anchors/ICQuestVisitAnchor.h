// 퀘스트에서 방문해야 하는 실제 위치를 표시하는 월드 오브젝트입니다.
// 목표에서 지정한 방문 지점 ID를 맵 안의 좌표와 연결합니다.

#pragma once

#include "CoreMinimal.h"
#include "World/Anchors/ICWorldAnchor.h"
#include "ICQuestVisitAnchor.generated.h"

class USphereComponent;

UCLASS(Blueprintable)
class ISEKAICLASS_API AICQuestVisitAnchor : public AICWorldAnchor
{
    GENERATED_BODY()

public:
    AICQuestVisitAnchor();
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|Visit", meta=(AllowPrivateAccess="true"))
    TObjectPtr<USphereComponent> VisitArea;

    UFUNCTION()
    void HandleVisit(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool IsFromSweep,
        const FHitResult& SweepResult);
};
