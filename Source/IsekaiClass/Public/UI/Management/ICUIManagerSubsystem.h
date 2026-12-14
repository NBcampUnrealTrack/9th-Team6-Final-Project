// 게임에서 어떤 UI가 활성화되어 있는지 관리합니다.
// 메뉴, 대화, HUD의 열기와 닫기를 조정하며 화면에 맞는 입력 모드를 설정합니다.

#pragma once
#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "Tickable.h"
#include "ICUIManagerSubsystem.generated.h"
class UUserWidget;
class UWidget;
class APlayerController;
class UICUIRootWidget;
class UICMapWidget;
class IInputProcessor;
UCLASS()
class ISEKAICLASS_API UICUIManagerSubsystem : public ULocalPlayerSubsystem, public FTickableGameObject
{
    GENERATED_BODY()
public:
    static void PlayButtonHoverSound(APlayerController* Player);
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override;
    virtual bool IsTickableWhenPaused() const override
    {
        return true;
    }
    virtual UWorld* GetTickableGameObjectWorld() const override
    {
        return GetWorld();
    }
    virtual TStatId GetStatId() const override;
    UFUNCTION(BlueprintCallable, Category = "IC|UI")
    bool OpenScreen(UUserWidget* Widget, bool PauseWorld, int32 ZOrder = 10);
    void SetScreenPreparingWorld(UUserWidget* Widget, bool bPreparing);
    UFUNCTION(BlueprintCallable, Category = "IC|UI") void CloseScreen(UUserWidget* Widget);
    UFUNCTION(BlueprintCallable, Category = "IC|UI")
    void SetMenuContext(APlayerController* Controller, UUserWidget* Focus, bool MenuOpen);
    UFUNCTION(BlueprintCallable, Category = "IC|UI") void CloseAllScreens();
    UFUNCTION(BlueprintCallable, Category = "IC|UI") void SetHUD(UUserWidget* Widget);
    void AddHUDWidget(UUserWidget* Widget);
    UFUNCTION(BlueprintCallable, Category = "IC|UI") void ToggleHUDVisibility();
    UFUNCTION(BlueprintPure, Category = "IC|UI") bool IsHUDVisible() const { return bUserHUDVisible; }
    UFUNCTION(BlueprintPure, Category = "IC|UI") bool IsPointerUIActive() const;

private:
    UPROPERTY(Transient) TObjectPtr<UICUIRootWidget> Root;
    bool EnsureRoot();
    struct FScreen
    {
        TWeakObjectPtr<UUserWidget> Widget;
        bool Pause = false;
        int32 Z = 0;
    };
    TArray<FScreen> Screens;
    TWeakObjectPtr<APlayerController> MenuController;
    TWeakObjectPtr<UUserWidget> MenuFocus;
    TWeakObjectPtr<UWidget> PendingFocus;
    TWeakObjectPtr<UUserWidget> PreparingWorldScreen;
    TSharedPtr<IInputProcessor> ButtonHoverInput;
    bool bMenuOpen = false;
    bool bUserHUDVisible = true;
    bool bKeyboardNavigationRegistered = false;
#if WITH_DEV_AUTOMATION_TESTS
#endif
    void RefreshContext();
};
