// 일반 몬스터의 전투 대상을 정하고 패턴을 요청합니다.
// 대상 거리와 몬스터 상태에 맞춰 다음 행동을 선택합니다.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "OrdinaryMonsterAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;
class UBehaviorTree;
class UBlackboardComponent;
struct FAIStimulus;

namespace OrdinaryMonsterBB
{
    FORCEINLINE FName TargetActor() { static const FName Key(TEXT("TargetActor")); return Key; }
    FORCEINLINE FName LastKnownLocation() { static const FName Key(TEXT("LastKnownLocation")); return Key; }
    FORCEINLINE FName HomeLocation() { static const FName Key(TEXT("HomeLocation")); return Key; }
    FORCEINLINE FName HasLastKnownLocation() { static const FName Key(TEXT("HasLastKnownLocation")); return Key; }
    FORCEINLINE FName ShouldReturnHome() { static const FName Key(TEXT("ShouldReturnHome")); return Key; }
}

UCLASS(Blueprintable)
class BOSSTEST2_API AOrdinaryMonsterAIController : public AAIController
{
    GENERATED_BODY()

public:
    AOrdinaryMonsterAIController();
    virtual void Tick(float DeltaSeconds) override;
    virtual void OnPossess(APawn* InPawn) override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Monster AI")
    TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Monster AI|Perception", meta=(ClampMin="0.0"))
    float TargetMemorySeconds = 4.0f;

protected:
    UFUNCTION()
    void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

private:
    void RefreshVisibleTarget(AActor* LostActor, const FVector& LostLocation);
    void ForgetLastKnownLocation();

    UPROPERTY(VisibleAnywhere, Category="Monster AI|Perception")
    TObjectPtr<UAIPerceptionComponent> MonsterPerception;

    UPROPERTY()
    TObjectPtr<UAISenseConfig_Sight> SightConfig;

    UPROPERTY()
    TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

    FVector HomeLocation = FVector::ZeroVector;
    TWeakObjectPtr<AActor> CurrentTarget;
    FTimerHandle MemoryTimerHandle;
};




