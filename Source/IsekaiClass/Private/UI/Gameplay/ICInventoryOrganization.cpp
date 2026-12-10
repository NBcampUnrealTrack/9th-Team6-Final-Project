#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Framework/ICText.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"

void UICInventoryMenuWidget::SortItems()
{
    if(IsBusy())return;
    CloseItem();PageIndex=0;SelectedItem=0;
    if(auto* Inv=Inventory())Inv->SortBag();
    RefreshInventory();
}
void UICInventoryMenuWidget::CycleFilter()
{
    SelectBagView(static_cast<EICBagView>((static_cast<int32>(BagView)+1)%3));
}
void UICInventoryMenuWidget::LockSelected()
{
    auto* Inv=Inventory();const auto Item=CurrentItem();if(!Inv||!bDetailOpen||Item.InstanceID!=DetailInstance||!VisibleBagIndices.IsValidIndex(SelectedItem)||VisibleBagIndices[SelectedItem]<0)return;
    Inv->ToggleLock(VisibleBagIndices[SelectedItem]);RefreshInventory();
}
void UICInventoryMenuWidget::SplitSelected()
{
    auto* Inv=Inventory();const auto Item=CurrentItem();if(!Inv||!bDetailOpen||Item.InstanceID!=DetailInstance||Item.bLocked||Item.Count<2)return;
    auto* Popup=Cast<UICInventoryItemPopupWidget>(GetWidgetFromName(TEXT("ItemPopup")));auto* Quantity=Popup?Cast<USpinBox>(Popup->GetWidgetFromName(TEXT("SplitQuantity"))):nullptr;
    if(!Quantity||!VisibleBagIndices.IsValidIndex(SelectedItem)||VisibleBagIndices[SelectedItem]<0)return;
    if(Inv->SplitStack(VisibleBagIndices[SelectedItem],FMath::Clamp(FMath::RoundToInt(Quantity->GetValue()),1,Item.Count-1)))CloseItem();RefreshInventory();
}
