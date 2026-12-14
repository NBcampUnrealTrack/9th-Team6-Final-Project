// 채집·벌목·채광 작업의 남은 진행을 화면에 표시합니다.
// 실제 작업 시스템에서 받은 진행률을 바꾸고 작업이 끝나면 화면에서 정리됩니다.

#include "UI/Gameplay/ICGatherProgressWidget.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Framework/ICText.h"

void UICGatherProgressWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(false);
}

void UICGatherProgressWidget::SetGatherProgress(const FText& ResourceName, float Value)
{
    SetFishingProgress(FText::Format(ICLocalization::Localize(NSLOCTEXT("ICLife", "Working", "{0} · 진행 중")),
        ICLocalization::Localize(ResourceName)), Value);
}

void UICGatherProgressWidget::SetFishingProgress(const FText& Status, float Value)
{
    if (auto* Keys = GetWidgetFromName(TEXT("FishingRhythmKeys"))) Keys->SetVisibility(ESlateVisibility::Collapsed);
    ActiveDirection = INDEX_NONE;
    UpdateProgress(ICLocalization::Localize(Status), Value);
}

void UICGatherProgressWidget::UpdateProgress(const FText& Caption, float Value)
{
    Progress = FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.f, 1.f) : 0.f;
    if (auto* Bar = Cast<UProgressBar>(GetWidgetFromName(TEXT("BAR_GatherProgress")))) Bar->SetPercent(Progress);
    if (auto* Name = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_GatherName"))); Name && !Name->GetText().EqualTo(Caption))
        Name->SetText(Caption);
}

void UICGatherProgressWidget::SetFishingDirection(int32 Direction, int32 Step, int32 Total, float Value, bool bGamepad)
{
    UpdateProgress(ICText::FormatText(TEXT("FishingRhythmStep"), Step, Total), Value);
    if (auto* Keys = GetWidgetFromName(TEXT("FishingRhythmKeys"))) Keys->SetVisibility(ESlateVisibility::HitTestInvisible);
    if (ActiveDirection == Direction && bDirectionUsesGamepad == bGamepad) return;
    ActiveDirection = Direction;
    bDirectionUsesGamepad = bGamepad;
    const TCHAR* Keyboard[] = {TEXT("W"),TEXT("D"),TEXT("S"),TEXT("A")};
    const TCHAR* Pad[] = {TEXT("↑"),TEXT("→"),TEXT("↓"),TEXT("←")};
    for (int32 Index=0; Index<4; ++Index)
    {
        if (auto* Chip = Cast<UBorder>(GetWidgetFromName(*FString::Printf(TEXT("FishingKey%d"),Index))))
        {
            const bool bActive = Index == Direction;
            Chip->SetBrush(ICUITheme::WatercolorWash(bActive));
            Chip->SetBrushColor(bActive ? FLinearColor(.78f,.69f,.96f) : FLinearColor(1,1,1,.70f));
            if (auto* Key = Cast<UTextBlock>(Chip->GetContent()))
                Key->SetText(FText::AsCultureInvariant(bGamepad ? Pad[Index] : Keyboard[Index]));
        }
    }
}
