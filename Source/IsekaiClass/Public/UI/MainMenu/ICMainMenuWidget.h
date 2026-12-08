#pragma once
#include "CoreMinimal.h"
#include "UI/Framework/ICScreenWidget.h"
#include "ICMainMenuWidget.generated.h"
class UButton;
class UMaterialInstanceDynamic;
UCLASS(Blueprintable)
class ISEKAICLASS_API UICMainMenuWidget : public UICScreenWidget
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable) void FocusStartButton();
    void FocusDefaultAction();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeOnActivated() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
    virtual UWidget* NativeGetDesiredFocusTarget() const override;

private:
    UPROPERTY(Transient) TObjectPtr<UButton> StartButton;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> SelectionBrush;
    UPROPERTY(Transient) TObjectPtr<UWidget> SelectionArrow;
    int32 Selected=0;
    int32 VisualSelection=INDEX_NONE;
    float BrushElapsed = 0.f;
    UFUNCTION() void Start();
    UFUNCTION() void Continue();
    UFUNCTION() void RefreshContinueAvailability();
    UFUNCTION() void RefreshNotice(const FString& Notice);
    UFUNCTION() void SaveList();
    UFUNCTION() void Settings();
    UFUNCTION() void Quit();
    UFUNCTION() void HighlightSettings();
    UFUNCTION() void RestoreSettings();
    UFUNCTION() void HighlightQuitCorner();
    UFUNCTION() void RestoreQuitCorner();
};
