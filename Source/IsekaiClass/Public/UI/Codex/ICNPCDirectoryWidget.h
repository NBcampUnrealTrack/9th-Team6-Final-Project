#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateEnums.h"
#include "ICNPCDirectoryWidget.generated.h"

class UBlueprint;
class UWidgetTree;
class UICNPCDirectorySubsystem;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FICNPCDirectoryNavigationChanged);

/** Editable NPC directory WBP backed by the existing codex and character state. */
UCLASS(Blueprintable)
class ISEKAICLASS_API UICNPCDirectoryWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintAssignable) FICNPCDirectoryNavigationChanged OnNavigationChanged;
    static bool BuildLayout(UWidgetTree* Tree);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool EnsureMenuTab(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="NPC Directory") void Activate();
    UFUNCTION(BlueprintCallable, Category="NPC Directory") void Refresh();
    UFUNCTION(BlueprintPure, Category="NPC Directory") bool IsModalOpen() const;
    bool IsRegionChoiceOpen() const;
    bool HandleMenuKey(FKey Key, bool Repeat = false);

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;

private:
    UPROPERTY(Transient) TObjectPtr<UICNPCDirectorySubsystem> Directory;
    bool bRefreshing = false;
    bool bConfirmSelected = true;
    bool bSkillReady = false;
    int32 CardIndices[3] = { INDEX_NONE, INDEX_NONE, INDEX_NONE };
    void SelectCard(int32 Position);
    void RefreshGifts();
    UFUNCTION() void RegionChanged(FString Value, ESelectInfo::Type Type);
    UFUNCTION() void PreviousRegion();
    UFUNCTION() void NextRegion();
    UFUNCTION() void PreviousNPC();
    UFUNCTION() void NextNPC();
    UFUNCTION() void Card0();
    UFUNCTION() void Card1();
    UFUNCTION() void Card2();
    UFUNCTION() void OpenTransfer();
    UFUNCTION() void ConfirmTransfer();
    UFUNCTION() void CancelTransfer();
};
