// 가방 항목을 화면에서 읽기 좋게 분류·정렬하는 역할입니다.
// 아이템 종류 및 정렬 조건을 적용해 목록의 표시 순서를 결정합니다.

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
