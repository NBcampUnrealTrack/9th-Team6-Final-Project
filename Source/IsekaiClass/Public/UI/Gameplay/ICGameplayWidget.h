// 플레이 중 항상 보이는 핵심 HUD와 표시 갱신을 맡습니다.
// 캐릭터 상태나 게임 사건을 HUD의 글자·수치·표식으로 연결합니다.

#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICGameplayWidget.generated.h"

class AICPlayerController;

UCLASS(Blueprintable)
class ISEKAICLASS_API UICGameplayNoticeWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;

private:
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> MessageText;
    double ShownAt = 0.;
    UFUNCTION() void ShowNotice(const FString& Notice);
};

UCLASS(Blueprintable)
class ISEKAICLASS_API UICGameplayWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category = "IC|UI") AICPlayerController* GetICPlayerController() const;
    UFUNCTION(BlueprintCallable, Category = "IC|UI") void RefreshCurrentScreen();
    UFUNCTION(BlueprintCallable, Category = "IC|UI") void RefreshSkillCooldown();
    UFUNCTION(BlueprintCallable, Category = "IC|UI") void RefreshTargetInfo();
    UFUNCTION(BlueprintPure,Category="IC|Time") static FText FormatGameClock(double GameMinute);
    UFUNCTION(BlueprintImplementableEvent, Category = "IC|UI") void OnRefreshGameplayUI();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
    virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
    virtual FReply NativeOnKeyUp(const FGeometry& Geometry,const FKeyEvent& Event) override;

private:
    friend class FICHUDVisibilityKeyCheck;
    UPROPERTY(Transient) TObjectPtr<UWidget> AimReticle;
    TWeakObjectPtr<class UTextBlock> DisplayedClock;
    int64 DisplayedGameMinute = INDEX_NONE;
    FName HUDRegion;
    void RefreshInteractionPrompts(const AICPlayerController& Player);
    UFUNCTION() void Back();
    UFUNCTION() void Resume();
    UFUNCTION() void Save();
    UFUNCTION() void Load();
    UFUNCTION() void Settings();
    UFUNCTION() void GameSettings();
    UFUNCTION() void ReturnToTitle();
    UFUNCTION() void Quit();
};
