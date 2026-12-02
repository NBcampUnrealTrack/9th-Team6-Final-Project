#pragma once

#include "Blueprint/UserWidget.h"
#include "ICUnstuckWidget.generated.h"

UCLASS()
class ISEKAICLASS_API UICUnstuckWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    static void BuildLayout(UWidgetTree* Tree);

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    friend class FICUnstuckSettingsCheck;

    double Deadline = 0.0;
    int32 ShownSeconds = INDEX_NONE;

    UFUNCTION() void Cancel();
    void SetCountdown(int32 Seconds);
};
