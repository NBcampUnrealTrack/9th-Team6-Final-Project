#pragma once
#include "CoreMinimal.h"
#include "UI/Framework/ICScreenWidget.h"
#include "ICMainMenuWidget.generated.h"
class UButton;
UCLASS(Blueprintable)
class ISEKAICLASS_API UICMainMenuWidget : public UICScreenWidget
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable) void FocusStartButton();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
    virtual UWidget* NativeGetDesiredFocusTarget() const override;

private:
    UPROPERTY(Transient) TObjectPtr<UButton> StartButton;
    int32 Selected=0;
    int32 VisualSelection=INDEX_NONE;
    UFUNCTION() void Start();
    UFUNCTION() void Continue();
    UFUNCTION() void RefreshNotice(const FString& Notice);
    UFUNCTION() void SaveList();
    UFUNCTION() void Settings();
    UFUNCTION() void Quit();
};
