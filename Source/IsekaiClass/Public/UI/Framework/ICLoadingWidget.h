// 맵이나 플레이 상태를 읽는 동안 보여 주는 로딩 위젯입니다.
// 플레이할 수 있도록 준비되는 동안 배경과 안내를 표시합니다.

#pragma once
#include "CoreMinimal.h"
#include "UI/Framework/ICScreenWidget.h"
#include "ICLoadingWidget.generated.h"
UCLASS(Blueprintable)
class ISEKAICLASS_API UICLoadingWidget : public UICScreenWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaSeconds) override;
    virtual void NativeDestruct() override;
    virtual UWidget* NativeGetDesiredFocusTarget() const override;

private:
    uint64 FirstPoseFrame=MAX_uint64;
    double InitializationStarted=0.0;
    double WorldWarmupStarted=0.0;
    TWeakObjectPtr<class UAnimInstance> PreparedAnimation;
    TWeakObjectPtr<class UCharacterMovementComponent> HeldMovement;
    void ReleaseMovement();
    UFUNCTION() void Refresh();
    UFUNCTION() void Retry();
    UFUNCTION() void Title();
};
