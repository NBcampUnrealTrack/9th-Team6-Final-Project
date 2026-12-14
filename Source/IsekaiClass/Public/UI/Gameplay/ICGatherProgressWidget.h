// 채집·벌목·채광 작업의 남은 진행을 화면에 표시합니다.
// 실제 작업 시스템에서 받은 진행률을 바꾸고 작업이 끝나면 화면에서 정리됩니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICGatherProgressWidget.generated.h"

UCLASS(Blueprintable)
class ISEKAICLASS_API UICGatherProgressWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="IC|Life") void SetGatherProgress(const FText& ResourceName, float Value);
    void SetFishingProgress(const FText& Status, float Value);
    void SetFishingDirection(int32 Direction, int32 Step, int32 Total, float Value, bool bGamepad);
    UPROPERTY(BlueprintReadOnly, Category="IC|Life") float Progress = 0;
protected:
    virtual void NativeOnInitialized() override;
private:
    void UpdateProgress(const FText& Caption, float Value);
    int32 ActiveDirection = INDEX_NONE;
    bool bDirectionUsesGamepad = false;
};
