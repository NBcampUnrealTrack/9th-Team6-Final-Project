// NPC 호감도를 하트 등 화면에서 읽기 쉬운 형태로 표시합니다.
// 실제 호감도 숫자를 받아 채워진 하트와 표시 상태를 갱신합니다.

#include "UI/Dialogue/ICAffinityHeartsWidget.h"
#include "Components/ProgressBar.h"

void UICAffinityHeartsWidget::NativePreConstruct()
{
    Super::NativePreConstruct();
    RefreshHearts();
}

void UICAffinityHeartsWidget::SetAffinity(int32 Value)
{
    Affinity = FMath::Clamp(Value, 0, 500);
    RefreshHearts();
}

void UICAffinityHeartsWidget::RefreshHearts()
{
    for (int32 Index = 0; Index < 5; ++Index)
        if (auto* Heart = Cast<UProgressBar>(GetWidgetFromName(FName(*FString::Printf(TEXT("AffinityHeart%d"), Index + 1)))))
            Heart->SetPercent(FMath::Clamp(Affinity / 100.f - Index, 0.f, 1.f));
}
