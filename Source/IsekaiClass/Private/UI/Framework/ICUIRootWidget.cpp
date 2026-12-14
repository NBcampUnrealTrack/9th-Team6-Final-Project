// 게임의 여러 UI 화면을 붙이는 가장 바깥 위젯입니다.
// HUD와 메뉴 등 각 층에 사용할 표시 공간을 제공해 함께 그려질 순서를 정합니다.

#include "UI/Framework/ICUIRootWidget.h"
#include "Components/Overlay.h"
#include "Components/PanelWidget.h"
#include "Components/OverlaySlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "CommonActivatableWidget.h"

void UICUIRootWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (auto* Design = GetWidgetFromName(TEXT("IC_DesignSize")))
        Design->SetClipping(EWidgetClipping::ClipToBoundsAlways);

    HUDLayer = Cast<UOverlay>(GetWidgetFromName(TEXT("Layer_HUD")));
    LegacyLayer = Cast<UCanvasPanel>(GetWidgetFromName(TEXT("Layer_Legacy")));
    ScreenLayer = Cast<UCommonActivatableWidgetStack>(GetWidgetFromName(TEXT("Layer_Screen")));
    ModalLayer = Cast<UCommonActivatableWidgetStack>(GetWidgetFromName(TEXT("Layer_Modal")));
    LoadingLayer = Cast<UCommonActivatableWidgetStack>(GetWidgetFromName(TEXT("Layer_Loading")));
    for (auto* Stack : {ScreenLayer.Get(), ModalLayer.Get(), LoadingLayer.Get()})
        if (Stack)
            Stack->SetTransitionDuration(0.f);
}

void UICUIRootWidget::SetHUDVisible(bool bVisible)
{
    if (!HUDLayer)
        return;
    // HUD를 숨겨도(Z 키) 보스 HP 바(HUD_BossBar)는 남긴다.
    // 레이어는 켜 둔 채 보스 바가 없는 부분만 접고, 다시 켤 때 원래 표시 상태로 되돌린다.
    // 보스 바 자체의 표시 여부는 전투 상태(ICGameplayTargetInfo)가 계속 정한다.
    auto Hide = [this](UWidget* Part)
    {
        if (!Part || HiddenHUDParts.Contains(Part)) return;
        HiddenHUDParts.Add(Part, Part->GetVisibility());
        Part->SetVisibility(ESlateVisibility::Collapsed);
        // 퀘스트 알림처럼 자기 표시 상태를 스스로 다시 켜는 위젯도 보이지 않게 투명도까지 0으로 둔다.
        Part->SetRenderOpacity(0.f);
    };
    if (bVisible)
    {
        for (const auto& Entry : HiddenHUDParts)
            if (UWidget* Part = Entry.Key.Get())
            {
                Part->SetRenderOpacity(1.f);
                if (Part->GetVisibility() == ESlateVisibility::Collapsed)
                    Part->SetVisibility(Entry.Value);
            }
        HiddenHUDParts.Reset();
        HUDLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        return;
    }
    bool bHasBossBar = false;
    for (UWidget* Child : HUDLayer->GetAllChildren())
    {
        auto* HUD = Cast<UUserWidget>(Child);
        UWidget* BossBar = HUD ? HUD->GetWidgetFromName(TEXT("HUD_BossBar")) : nullptr;
        auto* Root = HUD ? Cast<UPanelWidget>(HUD->GetRootWidget()) : nullptr;
        if (!BossBar || !Root) { Hide(Child); continue; }
        bHasBossBar = true;
        for (UWidget* Part : Root->GetAllChildren())
        {
            bool bHoldsBossBar = false;
            for (const UWidget* Walk = BossBar; Walk; Walk = Walk->GetParent())
                if (Walk == Part) { bHoldsBossBar = true; break; }
            if (!bHoldsBossBar) Hide(Part);
        }
    }
    HUDLayer->SetVisibility(bHasBossBar ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
}

void UICUIRootWidget::Mount(UUserWidget* Widget, int32 ZOrder)
{
    if (!Widget)
        return;
    if (auto* Screen = Cast<UCommonActivatableWidget>(Widget))
    {
        auto* Layer = ZOrder >= 10000 ? LoadingLayer.Get() : ZOrder >= 100 ? ModalLayer.Get() : ScreenLayer.Get();
        if (Layer)
            Layer->AddWidgetInstance(*Screen);
    }
    else if (LegacyLayer)
    {
        auto* PanelSlot = LegacyLayer->AddChildToCanvas(Widget);
        PanelSlot->SetAnchors(FAnchors(0, 0, 1, 1));
        PanelSlot->SetOffsets(FMargin(0));
        PanelSlot->SetZOrder(ZOrder);
    }
}

void UICUIRootWidget::Unmount(UUserWidget* Widget)
{
    if (auto* Screen = Cast<UCommonActivatableWidget>(Widget))
        for (auto* Stack : {ScreenLayer.Get(), ModalLayer.Get(), LoadingLayer.Get()})
            if (Stack)
                Stack->RemoveWidget(*Screen);
    if (Widget)
        Widget->RemoveFromParent();
}

void UICUIRootWidget::SetHUD(UUserWidget* Widget)
{
    if (!HUDLayer)
        return;
    HUDLayer->ClearChildren();
    AddHUDWidget(Widget);
}

void UICUIRootWidget::AddHUDWidget(UUserWidget* Widget)
{
    if(!HUDLayer)return;
    if (Widget)
    {
        auto* PanelSlot = HUDLayer->AddChildToOverlay(Widget);
        PanelSlot->SetHorizontalAlignment(HAlign_Fill);
        PanelSlot->SetVerticalAlignment(VAlign_Fill);
    }
}
