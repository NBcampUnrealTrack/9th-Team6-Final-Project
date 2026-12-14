// 맵에서 여러 시스템이 공통으로 찾을 수 있는 기준 위치입니다.
// ID를 붙여 퀘스트나 이동 코드가 수치 좌표를 직접 반복 입력하지 않게 합니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ICWorldAnchor.generated.h"
UCLASS(Blueprintable)
class ISEKAICLASS_API AICWorldAnchor : public AActor
{
    GENERATED_BODY()
public:
    AICWorldAnchor();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(EditInstanceOnly,BlueprintReadOnly,Category="IC|Anchor") FName AnchorID;
};
