// 가방 아이템, 장비 슬롯과 선택한 아이템의 설명을 표시합니다.
// 이동·사용·착용 요청은 가방 시스템에 넘겨 화면과 실제 아이템 기록을 맞춥니다.

#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inventory/Types/ICInventoryTypes.h"
#include "ICInventoryMenuWidget.generated.h"

class UWidgetTree;
class UTexture2D;
class UBorder;
class UICWorldStateSubsystem;
class UICInventoryComponent;
struct FICItemRow;
UENUM(BlueprintType)
enum class EICBagView : uint8 { All, Use, Weapons };
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICInventoryCellPicked,int32,Index);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICItemConfirmation,bool,bAccept);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FICInventoryAction);

UCLASS(Blueprintable)
class ISEKAICLASS_API UICInventorySlotWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly) int32 CellIndex=0;
    UPROPERTY(BlueprintAssignable) FICInventoryCellPicked OnPicked;
    void Present(int32 Index,FText Name,UTexture2D* Icon,int32 Count,bool bSelected,int32 SeedGrade=INDEX_NONE);
    void UseBagStyle(int32 Width,int32 Height,bool bShowName);
    static bool BuildLayout(UWidgetTree* Tree);
#if WITH_EDITOR
    static bool BuildBagLayout(UWidgetTree& Tree);
#endif
protected:
    virtual void NativeOnInitialized() override;
private:
    bool bBagStyle=false;
    UPROPERTY(Transient) TObjectPtr<UBorder> BagNameBacking;
    float BagNameWidth=0;
    UFUNCTION() void Pick();
};

UCLASS(Blueprintable)
class ISEKAICLASS_API UICItemConfirmWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly) int32 Choice=1;
    UPROPERTY(BlueprintAssignable) FICItemConfirmation OnResolved;
    void Present(FText Message);
    void UseBagStyle();
    bool HandleKey(FKey Key,bool bRepeat);
    static bool BuildLayout(UWidgetTree* Tree);
protected:
    virtual void NativeOnInitialized() override;
private:
    bool bBagStyle=false;
    void RefreshChoice();
    UFUNCTION() void Accept();
    UFUNCTION() void Cancel();
};

UCLASS(Blueprintable)
class ISEKAICLASS_API UICInventoryItemPopupWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly) int32 ActionIndex=0;
    UPROPERTY(BlueprintAssignable) FICInventoryAction OnEquip;
    UPROPERTY(BlueprintAssignable) FICInventoryAction OnUse;
    UPROPERTY(BlueprintAssignable) FICInventoryAction OnQuick;
    UPROPERTY(BlueprintAssignable) FICInventoryAction OnTrash;
    UPROPERTY(BlueprintAssignable) FICInventoryAction OnBack;
    UPROPERTY(BlueprintAssignable) FICInventoryAction OnLock;
    UPROPERTY(BlueprintAssignable) FICInventoryAction OnSplit;
    void Present(FText Name,FText Description,UTexture2D* Icon,EPlayerItemKind Kind,bool CanDiscard,bool CanBind,bool CanUse=true,int32 SeedGrade=INDEX_NONE);
    void PresentForBag(FText Name,FText Description,EICBagView View,bool bCanAct,bool bQuickBound,bool bCanBind,bool bHasItem,int32 SeedGrade=INDEX_NONE);
    void PresentCooldown(double Remaining,bool bCanUse);
    void SetMessage(FText Message);
    void ConfigureStack(bool Locked,int32 Count,bool AllowLock,bool AllowSplit);
    bool HandleKey(FKey Key,bool Repeat);
    static bool BuildLayout(UWidgetTree* Tree);
protected:
    virtual void NativeOnInitialized() override;
private:
    TArray<FName> Buttons;
    void RefreshSelection();
    UFUNCTION() void Equip();
    UFUNCTION() void Use();
    UFUNCTION() void Quick();
    UFUNCTION() void Trash();
    UFUNCTION() void Back();
    UFUNCTION() void Lock();
    UFUNCTION() void Split();
};

UCLASS(Blueprintable)
class ISEKAICLASS_API UICInventoryMenuWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly) TArray<FName> Members;
    UPROPERTY(BlueprintReadOnly) FName SelectedCharacter;
    UPROPERTY(BlueprintReadOnly) int32 SelectedMember=0;
    UPROPERTY(BlueprintReadOnly) EICBagView BagView=EICBagView::All;
    UPROPERTY(BlueprintReadOnly) int32 PageIndex=0;
    UPROPERTY(BlueprintReadOnly) int32 SelectedItem=0;
    /** 0 roster, 1 weapons, 2 item tabs, 3 bag, 4 item popup, 5 quick slots. */
    UPROPERTY(BlueprintReadOnly) int32 NavigationArea=0;
    UPROPERTY(BlueprintReadOnly) int32 EquipmentIndex=0;
    UPROPERTY(BlueprintReadOnly) int32 ActionIndex=0;
    UPROPERTY(BlueprintReadOnly) int32 QuickIndex=0;
    UPROPERTY(BlueprintReadOnly) bool bPickingQuickSlot=false;
    UPROPERTY(BlueprintReadOnly) bool bPickingUseTarget=false;
    UPROPERTY(BlueprintReadOnly) bool bConfirming=false;
    UPROPERTY(BlueprintReadOnly) bool bDetailOpen=false;
    UPROPERTY(BlueprintAssignable) FICInventoryAction OnNavigationChanged;
    UFUNCTION(BlueprintCallable) void RefreshInventory();
    UFUNCTION(BlueprintCallable) bool SelectMember(int32 Index);
    UFUNCTION(BlueprintCallable) void SelectItemTab(EPlayerItemTab Tab);
    UFUNCTION(BlueprintCallable) void SelectBagView(EICBagView View);
    UFUNCTION(BlueprintCallable) bool SelectItem(int32 Index);
    UFUNCTION(BlueprintCallable) bool OpenItem(int32 Index);
    UFUNCTION(BlueprintCallable) void CloseItem();
    UFUNCTION(BlueprintCallable) bool BeginQuickSlot();
    UFUNCTION(BlueprintCallable) bool ChooseQuickSlot(int32 Index);
    UFUNCTION(BlueprintCallable) bool BeginTrash();
    UFUNCTION(BlueprintCallable) bool EquipSelected();
    UFUNCTION(BlueprintCallable) bool BeginUseSelected();
    UFUNCTION(BlueprintCallable) bool ChooseUseTarget(int32 Index);
    UFUNCTION(BlueprintCallable) void CancelUseTarget();
    UFUNCTION(BlueprintCallable) void SortItems();
    UFUNCTION(BlueprintCallable) void CycleFilter();
    UFUNCTION(BlueprintCallable) void LockSelected();
    UFUNCTION(BlueprintCallable) void SplitSelected();
    UFUNCTION(BlueprintCallable) void ResolveConfirmation(bool bAccept);
    bool HandleMenuKey(FKey Key,bool bRepeat=false);
    bool IsBusy() const {return bPickingQuickSlot||bConfirming||bPickingUseTarget;}
    FText NavigationHint(bool Gamepad=false) const;
    void Activate();
    static bool BuildLayout(UWidgetTree* Tree);
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaSeconds) override;
private:
    UPROPERTY(Transient) TObjectPtr<UICWorldStateSubsystem> BoundState;
    TArray<int32> VisibleBagIndices;
    TArray<int32> EquipmentCells;
    bool bRefreshing=false;
    int32 PendingWeapon=INDEX_NONE;
    FName PendingMember;
    FGuid PendingWeaponInstance;
    int32 PendingBagIndex=INDEX_NONE;
    FPlayerItemInstance PendingItem;
    FName PendingPreviousQuick;
    FGuid DetailInstance;
    double NextCooldownRefresh=0;
    UICInventoryComponent* Inventory() const;
    FText ItemName(FName ID) const;
    FText ItemName(const FPlayerItemInstance& Item) const;
    FPlayerItemInstance CurrentItem() const;
    bool CanQuickSlot() const;
    bool CanTrash() const;
    bool PendingStillValid() const;
    bool HasUsableEffect(const FICItemRow* Definition) const;
    int32 PageCount() const;
    FPlayerItemInstance EquippedItem(int32 Index) const;
    FText EquipmentDescription(const FPlayerItemInstance& Item) const;
    void RefreshCooldowns();
    void RefreshEquipment();
    void RefreshItems();
    void RefreshPresentation();
    void CancelPending();
    void RefreshDetail();
    void NotifyNavigation();
    UFUNCTION() void CharacterChanged(FName ID);
    UFUNCTION() void PortraitPicked(int32 Index);
    UFUNCTION() void ItemPicked(int32 Index);
    UFUNCTION() void EquipmentPicked(int32 Index);
    UFUNCTION() void QuickPicked(int32 Index);
    UFUNCTION() void AllTab();
    UFUNCTION() void UseTab();
    UFUNCTION() void WeaponsTab();
    UFUNCTION() void PreviousPage();
    UFUNCTION() void NextPage();
    UFUNCTION() void AcceptQuick();
    UFUNCTION() void QuickAction();
    UFUNCTION() void UseAction();
    UFUNCTION() void UseTargetPicked(int32 Index);
    UFUNCTION() void TrashAction();
    UFUNCTION() void EquipAction();
    UFUNCTION() void CancelAction();
};
