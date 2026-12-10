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
