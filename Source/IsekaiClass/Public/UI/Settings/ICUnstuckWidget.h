// 플레이어가 지형에 끼었을 때 복귀 위치를 선택하고 요청하는 화면입니다.
// 이동이 준비될 때 로딩 표시를 갱신하고 완료 후 플레이 화면으로 돌아갑니다.

#pragma once

#include "Blueprint/UserWidget.h"
#include "Containers/Ticker.h"
#include "ICUnstuckWidget.generated.h"

class FICDestinationStreaming;

UCLASS()
class ISEKAICLASS_API UICUnstuckWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    static void BuildLayout(UWidgetTree* Tree);

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    friend class FICUnstuckSettingsCheck;

    double Deadline = 0.0;
    double LoadingStartedAt = 0.0;
    uint64 LoadingShownFrame = 0;
    int32 ShownSeconds = INDEX_NONE;
    FTSTicker::FDelegateHandle CountdownTicker;
    TSharedPtr<FICDestinationStreaming> Destination;

    UFUNCTION() void Cancel();
    bool UpdateCountdown(float DeltaSeconds);
    void ClearDestination();
    void SetLoadingVisible(bool bLoading);
    void ShowFailure(const FString& Reason);
    void SetCountdown(int32 Seconds);
};
