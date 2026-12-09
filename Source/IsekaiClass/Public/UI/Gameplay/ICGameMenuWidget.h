#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/CanvasPanelSlot.h"
#include "ICGameMenuWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FICMenuActionRequested);

UCLASS(Blueprintable)
class ISEKAICLASS_API UICGameMenuWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Menu") bool SelectTab(FName Tab);
    UFUNCTION(BlueprintPure, Category="Menu") FName GetSelectedTab() const { return SelectedTab; }
    UFUNCTION(BlueprintCallable, Category="Menu") bool HandleMenuKey(FKey Key,bool bRepeat=false);
    UPROPERTY(BlueprintReadOnly, Category="Menu") int32 NavigationArea = 1; // 0: tabs, 1: content
    UPROPERTY(BlueprintReadOnly, Category="Menu") int32 SettingsActionIndex = 0;
    void SetSessionPresentation(const FString& Menu, const FText& Message);
    UPROPERTY(BlueprintAssignable, Category="Menu") FICMenuActionRequested OnResumeRequested;
    UPROPERTY(BlueprintAssignable, Category="Menu") FICMenuActionRequested OnBackRequested;
    UPROPERTY(BlueprintAssignable, Category="Menu") FICMenuActionRequested OnSaveRequested;
    UPROPERTY(BlueprintAssignable, Category="Menu") FICMenuActionRequested OnLoadRequested;
    UPROPERTY(BlueprintAssignable, Category="Menu") FICMenuActionRequested OnGameSettingsRequested;
    UPROPERTY(BlueprintAssignable, Category="Menu") FICMenuActionRequested OnReturnToTitleRequested;
    UPROPERTY(BlueprintAssignable, Category="Menu") FICMenuActionRequested OnQuitRequested;
    static const TArray<FName>& Tabs();
protected:
    virtual void NativeOnInitialized() override;
    virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
private:
    UPROPERTY(Transient) FName SelectedTab = TEXT("Party");
    FString LastSessionMenu;
    FAnchorData WatercolorCardLayout;
    FMargin WatercolorCardPadding;
    UPROPERTY(Transient) FSlateBrush WatercolorCardBrush;
    FLinearColor WatercolorCardTint = FLinearColor::White;
    FLinearColor WatercolorDimTint = FLinearColor::Black;
    UPROPERTY(Transient) TArray<FButtonStyle> OriginalTabStyles;
    UPROPERTY(EditDefaultsOnly, Category="Menu Layout") FVector2D PartyCloseOffset = FVector2D(-16.f, 12.f);
    FVector2D AuthoredCloseTranslation = FVector2D::ZeroVector;
    bool bPartyAppearance = false;
    void ApplyPartyAppearance(bool bShow);
    void RefreshNavigation();
    void MoveTab(int32 Direction);
    void RefreshMastery();
    UFUNCTION() void CodexNavigationChanged();
    UFUNCTION() void InventoryNavigationChanged();
    UFUNCTION() void NPCNavigationChanged();
    UFUNCTION() void Party();
    UFUNCTION() void Inventory();
    UFUNCTION() void Quest();
    UFUNCTION() void Codex();
    UFUNCTION() void NPC();
    UFUNCTION() void Mastery();
    UFUNCTION() void Settings();
    UFUNCTION() void Resume();
    UFUNCTION() void Save();
    UFUNCTION() void Load();
    UFUNCTION() void GameSettings();
    UFUNCTION() void ReturnToTitle();
    UFUNCTION() void Quit();
};
