// 맵을 여는 동안 로딩 화면을 표시하고 전환을 끝냅니다.
// 데이터가 준비되는 시점과 실제로 플레이 화면을 보여 줄 시점을 조정합니다.

#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ICLoadingScreenSubsystem.generated.h"

UCLASS()
class ISEKAICLASS_API UICLoadingScreenSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    void Arm();

private:
    UPROPERTY(Transient) TObjectPtr<class UUserWidget> MovieWidget;
    bool bArmed = false;
    void AfterMap(UWorld* World);
    void TravelFailed(UWorld* World, ETravelFailure::Type Failure, const FString& Reason);
};
