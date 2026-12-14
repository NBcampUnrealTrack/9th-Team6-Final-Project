// 게임의 여러 UI 화면을 붙이는 가장 바깥 위젯입니다.
// HUD와 메뉴 등 각 층에 사용할 표시 공간을 제공해 함께 그려질 순서를 정합니다.

#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICUIRootWidget.generated.h"

class UOverlay;
class UCanvasPanel;
class UCommonActivatableWidgetStack;

UCLASS(Blueprintable)
class ISEKAICLASS_API UICUIRootWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void Mount(UUserWidget* Widget, int32 ZOrder);
    void Unmount(UUserWidget* Widget);
    void SetHUD(UUserWidget* Widget);
    void AddHUDWidget(UUserWidget* Widget);
    void SetHUDVisible(bool bVisible);

protected:
    virtual void NativeOnInitialized() override;

private:
    UPROPERTY(Transient) TObjectPtr<UOverlay> HUDLayer;
    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> LegacyLayer;
    UPROPERTY(Transient) TObjectPtr<UCommonActivatableWidgetStack> ScreenLayer;
    UPROPERTY(Transient) TObjectPtr<UCommonActivatableWidgetStack> ModalLayer;
    UPROPERTY(Transient) TObjectPtr<UCommonActivatableWidgetStack> LoadingLayer;
    /** HUD를 숨길 때 접어 둔 HUD 조각과 원래 표시 상태(보스 HP 바는 남김). */
    TMap<TWeakObjectPtr<UWidget>, ESlateVisibility> HiddenHUDParts;
};
