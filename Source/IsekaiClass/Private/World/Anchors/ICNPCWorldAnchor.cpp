// NPC가 찾아갈 월드 기준 지점을 표시합니다.
// 집이나 작업 위치의 ID를 정해 NPC 일정 데이터와 실제 배치를 연결합니다.

#include "World/Anchors/ICNPCWorldAnchor.h"

#include "Components/ArrowComponent.h"
#include "Components/TextRenderComponent.h"

AICNPCWorldAnchor::AICNPCWorldAnchor()
{
    FacingArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("FacingArrow"));
    FacingArrow->SetupAttachment(RootComponent);
    FacingArrow->ArrowColor = FColor(64, 220, 255);
    FacingArrow->ArrowSize = 1.5f;
    FacingArrow->bIsScreenSizeScaled = true;
    FacingArrow->SetHiddenInGame(true);

    AnchorLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("AnchorLabel"));
    AnchorLabel->SetupAttachment(RootComponent);
    AnchorLabel->SetRelativeLocation(FVector(0.0, 0.0, 120.0));
    AnchorLabel->SetHorizontalAlignment(EHTA_Center);
    AnchorLabel->SetVerticalAlignment(EVRTA_TextCenter);
    AnchorLabel->SetWorldSize(24.0f);
    AnchorLabel->SetTextRenderColor(FColor(64, 220, 255));
    AnchorLabel->SetHiddenInGame(true);

    RefreshEditorLabel();
}

void AICNPCWorldAnchor::PostLoad()
{
    Super::PostLoad();
#if WITH_EDITOR
    // 기존 맵에 저장된 개발용 식별자는 번역 대상이 아닙니다. 표시 문자열은 그대로 둡니다.
    if (AnchorLabel && !AnchorLabel->Text.IsCultureInvariant() && !AnchorLabel->Text.IsFromStringTable())
    {
        AnchorLabel->SetText(FText::AsCultureInvariant(AnchorLabel->Text.ToString()));
    }
#endif
}

void AICNPCWorldAnchor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RefreshEditorLabel();
}

void AICNPCWorldAnchor::RefreshEditorLabel()
{
    if (AnchorLabel)
    {
        AnchorLabel->SetText(AnchorID.IsNone() ? FText::AsCultureInvariant(TEXT("NPC Anchor")) : FText::AsCultureInvariant(AnchorID.ToString()));
    }
}
