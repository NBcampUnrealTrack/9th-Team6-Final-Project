// 몬스터 전투를 검토할 시험 맵의 배치와 조건을 구성합니다.
// 테스트 대상을 실제 월드 진행과 분리해 비교할 수 있는 위치를 사용합니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ICMonsterTestLayout.generated.h"

/** Runtime anchors use the regular persistent spawn / respawn system. */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICMonsterTestLayout : public AActor
{
    GENERATED_BODY()
public:
    AICMonsterTestLayout();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="IC|Monster Test") FName SpawnerID=TEXT("SPN_R01_001");
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="IC|Monster Test") float SpacingCm=700;
    UFUNCTION(BlueprintPure, Category="IC|Monster Test") FTransform OriginTransform(int32 Index) const;
    UPROPERTY(Transient) TArray<TObjectPtr<class AICWorldAnchor>> GeneratedAnchors;
};
