#include "UI/Dialogue/ICNPCGiftWidget.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/GridPanel.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICTextLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Internationalization/StringTable.h"
#include "NPC/Character/ICNPCBase.h"
#include "Settings/ICGameUserSettings.h"
#include "UI/Framework/ICText.h"
#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"

namespace
{
FText GiftItemName(const FICItemRow* Row, FName ID)
{
    return Row && !Row->DisplayName.IsEmpty() ? ICLocalization::Localize(Row->DisplayName) : FText::FromName(ID);
}

void SetGiftModalIcon(UUserWidget* Modal, const FICItemRow* Row)
{
    if (auto* Icon = Cast<UImage>(Modal->GetWidgetFromName(TEXT("GiftModalItemIcon"))))
    {
        auto* Texture = Row ? Row->Icon.LoadSynchronous() : nullptr;
        const bool bUseGiftIcon = Texture == nullptr;
        if (bUseGiftIcon)
            Texture = LoadObject<UTexture2D>(nullptr,
                TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/GiftPicker/T_IC_Gift_GiftIcon.T_IC_Gift_GiftIcon"));
        Icon->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        Icon->SetBrushFromTexture(Texture);
        auto Brush = Icon->GetBrush();
        Brush.SetUVRegion(bUseGiftIcon ? FBox2D({.125,.25}, {.31,.77}) : FBox2D({0,0}, {1,1}));
        Icon->SetBrush(Brush);
    }
}
}

void UICNPCGiftWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetIsFocusable(true);

    auto* Grid = CastChecked<UGridPanel>(GetWidgetFromName(TEXT("GiftGrid")));
    for (auto* Child : Grid->GetAllChildren())
    {
        auto* Cell = CastChecked<UICInventorySlotWidget>(Child);
        Cells.Add(Cell);
        Cell->OnPicked.AddUniqueDynamic(this, &ThisClass::ItemPicked);
    }
    check(Cells.Num() == SlotsPerPage);

    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_GiftBack")))->OnClicked.AddUniqueDynamic(this, &ThisClass::ClosePicker);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_GiftPrev")))->OnClicked.AddUniqueDynamic(this, &ThisClass::PreviousPage);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_GiftNext")))->OnClicked.AddUniqueDynamic(this, &ThisClass::NextPage);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Give")))->OnClicked.AddUniqueDynamic(this, &ThisClass::ConfirmSelection);
    CastChecked<UICItemConfirmWidget>(GetWidgetFromName(TEXT("GiftConfirm")))->OnResolved.AddUniqueDynamic(this, &ThisClass::ResolveGift);
    if (auto* Receipt = Cast<UICItemConfirmWidget>(GetWidgetFromName(TEXT("GiftReceipt"))))
        Receipt->OnResolved.AddUniqueDynamic(this, &ThisClass::AcknowledgeGiftReceipt);
}

void UICNPCGiftWidget::NativeConstruct()
{
    Super::NativeConstruct();
    BoundState = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    if (BoundState)
    {
        BoundState->OnInventoryChanged.AddUniqueDynamic(this, &ThisClass::RefreshItems);
        BoundState->OnWorldRestored.AddUniqueDynamic(this, &ThisClass::ClosePicker);
    }
}

void UICNPCGiftWidget::NativeDestruct()
{
    if (BoundState)
    {
        BoundState->OnInventoryChanged.RemoveDynamic(this, &ThisClass::RefreshItems);
        BoundState->OnWorldRestored.RemoveDynamic(this, &ThisClass::ClosePicker);
    }
    BoundState = nullptr;
    Super::NativeDestruct();
}

void UICNPCGiftWidget::OpenForNPC(AICNPCBase* InNPC)
{
    NPC = InNPC;
    bClosed = false;
    bConfirming = false;
    bShowingReceipt = false;
    if (auto* Receipt = GetWidgetFromName(TEXT("GiftReceipt")))
        Receipt->SetVisibility(ESlateVisibility::Collapsed);
    SelectedID = NAME_None;
    PendingID = NAME_None;
    PendingNPC = NAME_None;
    SelectedIndex = 0;
    PageIndex = 0;
    RefreshItems();
}

void UICNPCGiftWidget::RefreshItems()
{
    if (bSubmitting || bClosed || bShowingReceipt || !GetGameInstance()) return;

    const FName Previous = SelectedID;
    const auto Snapshot = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetInventorySnapshot();
    auto* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    ItemIDs.Reset();
    Counts.Reset();
    for (const auto& Item : Snapshot.Bag.Slots)
    {
        if (Item.IsEmpty() || Item.bLocked) continue;
        FICDefinitionResult Result;
        const auto* Row = Definitions->Find<FICItemRow>(Item.ItemID, Result);
        if (!Row || !Row->bCanGift || Row->Kind == EPlayerItemKind::Quest || Row->Tab == EPlayerItemTab::Quest) continue;

        int32* Count = Counts.Find(Item.ItemID);
        if (!Count) ItemIDs.Add(Item.ItemID);
        const int64 Total = int64(Count ? *Count : 0) + Item.Count;
        Counts.Add(Item.ItemID, static_cast<int32>(FMath::Min<int64>(MAX_int32, Total)));
    }

    if (bConfirming && !Counts.Contains(PendingID))
    {
        bConfirming = false;
        PendingID = NAME_None;
        PendingNPC = NAME_None;
        GetWidgetFromName(TEXT("GiftConfirm"))->SetVisibility(ESlateVisibility::Collapsed);
    }

    const int32 PreviousPosition = ItemIDs.IndexOfByKey(Previous);
    if (PreviousPosition != INDEX_NONE)
    {
        PageIndex = PreviousPosition / SlotsPerPage;
        Select(PreviousPosition % SlotsPerPage);
    }
    else
    {
        PageIndex = FMath::Clamp(PageIndex, 0, GetPageCount() - 1);
        Select(0);
    }

    auto* Status = CastChecked<UTextBlock>(GetWidgetFromName(TEXT("GiftStatus")));
    Status->SetText(ItemIDs.IsEmpty() ? ICText::Get(TEXT("NPC_GiftPickerEmpty")) : FText::GetEmpty());
    Status->SetVisibility(ItemIDs.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}

int32 UICNPCGiftWidget::GetPageCount() const
{
    return FMath::Max(1, FMath::DivideAndRoundUp(ItemIDs.Num(), SlotsPerPage));
}

void UICNPCGiftWidget::PreviousPage() { ChangePage(-1); }
void UICNPCGiftWidget::NextPage() { ChangePage(1); }

void UICNPCGiftWidget::ChangePage(int32 Direction)
{
    const int32 NextIndex = PageIndex + Direction;
    if (bClosed || bConfirming || bShowingReceipt || NextIndex < 0 || NextIndex >= GetPageCount()) return;
    PageIndex = NextIndex;
    Select(0);
}

void UICNPCGiftWidget::Select(int32 Index)
{
    SelectedIndex = Index;
    const int32 ItemIndex = PageIndex * SlotsPerPage + Index;
    SelectedID = ItemIDs.IsValidIndex(ItemIndex) ? ItemIDs[ItemIndex] : NAME_None;
    bFocusPending = true;
    RefreshPresentation();
}

void UICNPCGiftWidget::RefreshPresentation()
{
    auto* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    for (int32 Index = 0; Index < Cells.Num(); ++Index)
    {
        auto* Cell = Cells[Index].Get();
        const int32 ItemIndex = PageIndex * SlotsPerPage + Index;
        if (!ItemIDs.IsValidIndex(ItemIndex))
        {
            // Hidden widgets still occupy their grid slots.
            Cell->SetVisibility(ESlateVisibility::Hidden);
            continue;
        }

        const FName ID = ItemIDs[ItemIndex];
        FICDefinitionResult Result;
        const auto* Row = Definitions->Find<FICItemRow>(ID, Result);
        const bool bSelected = Index == SelectedIndex;
        const int32 Count = Counts.FindRef(ID);
        auto* ItemIcon = Row ? Row->Icon.LoadSynchronous() : nullptr;
        Cell->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        Cell->Present(Index, GiftItemName(Row, ID), ItemIcon, Count, bSelected);
        if (ItemIcon)
            CastChecked<UImage>(Cell->GetWidgetFromName(TEXT("IMG_Icon")))->SetDesiredSizeOverride(
                FVector2D(ItemIcon->GetSurfaceWidth(), ItemIcon->GetSurfaceHeight()));
        Cell->GetWidgetFromName(TEXT("IMG_WhitePaint"))->SetVisibility(bSelected ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
        Cell->GetWidgetFromName(TEXT("IMG_LilacPaint"))->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
        CastChecked<UTextBlock>(Cell->GetWidgetFromName(TEXT("TXT_Count")))->SetText(ICText::FormatText(TEXT("NPC_GiftPickerCount"), FText::AsNumber(Count)));
        CastChecked<UBorder>(Cell->GetWidgetFromName(TEXT("GiftCountBadge")))->SetBrushColor(
            FLinearColor::FromSRGBColor(bSelected ? FColor(216, 204, 236, 170) : FColor(238, 233, 241, 181)));
    }

    auto* Prev = CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_GiftPrev")));
    auto* Next = CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_GiftNext")));
    const bool bHasPrevious = PageIndex > 0;
    const bool bHasNext = PageIndex + 1 < GetPageCount();
    Prev->SetIsEnabled(bHasPrevious);
    Next->SetIsEnabled(bHasNext);
    Prev->SetToolTipText(bHasPrevious ? ICText::Get(TEXT("NPC_GiftPickerPrevious")) : FText::GetEmpty());
    Next->SetToolTipText(bHasNext ? ICText::Get(TEXT("NPC_GiftPickerNext")) : FText::GetEmpty());
    GetWidgetFromName(TEXT("BTN_Give"))->SetIsEnabled(!SelectedID.IsNone());
    GetWidgetFromName(TEXT("GiftBody"))->SetVisibility(
        bConfirming || bShowingReceipt ? ESlateVisibility::HitTestInvisible : ESlateVisibility::SelfHitTestInvisible);
}

void UICNPCGiftWidget::MoveSelection(int32 Horizontal, int32 Vertical)
{
    if (SelectedID.IsNone()) return;

    const int32 Column = SelectedIndex % GridColumns + Horizontal;
    if (Column < 0 || Column >= GridColumns)
    {
        ChangePage(Horizontal);
        return;
    }

    const int32 Target = SelectedIndex + Horizontal + Vertical * GridColumns;
    if (Target >= 0 && Target < SlotsPerPage && ItemIDs.IsValidIndex(PageIndex * SlotsPerPage + Target))
        Select(Target);
}

void UICNPCGiftWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
    Super::NativeTick(Geometry, DeltaSeconds);
    if (bClosed) return;
    if (!bShowingReceipt && (!IsValid(NPC) || NPC->IsActorBeingDestroyed()))
    {
        ClosePicker();
        return;
    }
    if (!bFocusPending) return;

    UWidget* Target = this;
    if (bShowingReceipt)
        Target = CastChecked<UUserWidget>(GetWidgetFromName(TEXT("GiftReceipt")))->GetWidgetFromName(TEXT("BTN_Accept"));
    else if (bConfirming)
    {
        auto* Confirm = CastChecked<UICItemConfirmWidget>(GetWidgetFromName(TEXT("GiftConfirm")));
        Target = Confirm->GetWidgetFromName(Confirm->Choice == 0 ? TEXT("BTN_Accept") : TEXT("BTN_Cancel"));
    }
    else if (Cells.IsValidIndex(SelectedIndex) && !SelectedID.IsNone())
    {
        Target = Cells[SelectedIndex]->GetWidgetFromName(TEXT("BTN_Select"));
    }
    Target->SetKeyboardFocus();
    bFocusPending = !Target->HasKeyboardFocus();
}

void UICNPCGiftWidget::ItemPicked(int32 Index)
{
    if (bClosed || bConfirming || bShowingReceipt || Index < 0 || Index >= SlotsPerPage ||
        !ItemIDs.IsValidIndex(PageIndex * SlotsPerPage + Index)) return;
    Select(Index);
}

void UICNPCGiftWidget::ConfirmSelection()
{
    if (bClosed || bConfirming || bShowingReceipt || SelectedID.IsNone() || !IsValid(NPC)) return;

    PendingID = SelectedID;
    PendingNPC = NPC->GetNPCDefinition().ID;
    FICDefinitionResult Result;
    const auto* Row = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICItemRow>(PendingID, Result);
    const auto Name = UICTextLibrary::ResolveText(LoadObject<UStringTable>(nullptr,
        TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions")), NPC->GetNPCDefinition().NameKey);
    bConfirming = true;
    bFocusPending = true;
    RefreshPresentation();
    auto* Confirm = CastChecked<UICItemConfirmWidget>(GetWidgetFromName(TEXT("GiftConfirm")));
    SetGiftModalIcon(Confirm, Row);
    Confirm->Present(
        ICText::FormatText(TEXT("NPC_GiftConfirmSummary"), GiftItemName(Row, PendingID), Name.bSuccess ? Name.Text : FText::FromName(PendingNPC)));
}

void UICNPCGiftWidget::ResolveGift(bool Accept)
{
    if (!bConfirming || bClosed || bSubmitting) return;

    const FName ItemID = PendingID;
    const FName NPCID = PendingNPC;
    bConfirming = false;
    PendingID = NAME_None;
    PendingNPC = NAME_None;
    GetWidgetFromName(TEXT("GiftConfirm"))->SetVisibility(ESlateVisibility::Collapsed);
    bFocusPending = true;
    RefreshPresentation();
    if (!Accept) return;

    auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    if (!IsValid(NPC) || !PC || NPC->GetNPCDefinition().ID != NPCID) return;

    bSubmitting = true;
    int32 AffinityDelta = 0;
    const bool bGiven = NPC->TryGiveGiftWithResult(PC, ItemID, AffinityDelta);
    bSubmitting = false;
    if (bGiven)
    {
        if (auto* Receipt = Cast<UICItemConfirmWidget>(GetWidgetFromName(TEXT("GiftReceipt"))))
        {
            FICDefinitionResult Result;
            const auto* Row = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICItemRow>(ItemID, Result);
            FNumberFormattingOptions Signed;
            Signed.SetAlwaysSign(AffinityDelta > 0);
            bShowingReceipt = true;
            bFocusPending = true;
            RefreshPresentation();
            SetGiftModalIcon(Receipt, Row);
            Receipt->Present(ICText::FormatText(TEXT("NPC_GiftReceiptDetails"),
                GiftItemName(Row, ItemID), FText::AsNumber(AffinityDelta, &Signed)));
        }
        else Finish(PC->NoticeDisplayText);
        return;
    }
    RefreshItems();
    auto* Status = CastChecked<UTextBlock>(GetWidgetFromName(TEXT("GiftStatus")));
    Status->SetText(PC->NoticeDisplayText);
    Status->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UICNPCGiftWidget::AcknowledgeGiftReceipt(bool bAccepted)
{
    if (bShowingReceipt) Finish(FText::GetEmpty());
}

void UICNPCGiftWidget::Finish(const FText& Message)
{
    if (bClosed) return;
    bClosed = true;
    bConfirming = false;
    bShowingReceipt = false;
    if (auto* Receipt = GetWidgetFromName(TEXT("GiftReceipt")))
        Receipt->SetVisibility(ESlateVisibility::Collapsed);
    if (auto* Local = GetOwningLocalPlayer()) Local->GetSubsystem<UICUIManagerSubsystem>()->CloseScreen(this);
    else RemoveFromParent();
    OnClosed.Broadcast(Message);
}

void UICNPCGiftWidget::ClosePicker() { Finish(FText::GetEmpty()); }

FReply UICNPCGiftWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (bClosed) return FReply::Handled();
    const auto Key = Event.GetKey();
    if (bShowingReceipt)
    {
        if (!Event.IsRepeat() && (Key == EKeys::G || Key == EKeys::F || Key == EKeys::Enter || Key == EKeys::SpaceBar ||
            Key == EKeys::Escape || UICGameUserSettings::IsGamepadAcceptKey(Key) || UICGameUserSettings::IsGamepadBackKey(Key)))
            AcknowledgeGiftReceipt(true);
        return FReply::Handled();
    }
    if (bConfirming)
    {
        CastChecked<UICItemConfirmWidget>(GetWidgetFromName(TEXT("GiftConfirm")))->HandleKey(Key, Event.IsRepeat());
        bFocusPending = true;
        return FReply::Handled();
    }
    if (Key == EKeys::W || Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up) { MoveSelection(0, -1); return FReply::Handled(); }
    if (Key == EKeys::S || Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down) { MoveSelection(0, 1); return FReply::Handled(); }
    if (Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left) { MoveSelection(-1, 0); return FReply::Handled(); }
    if (Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right) { MoveSelection(1, 0); return FReply::Handled(); }
    if (Key == EKeys::PageUp || Key == EKeys::Gamepad_LeftShoulder) { PreviousPage(); return FReply::Handled(); }
    if (Key == EKeys::PageDown || Key == EKeys::Gamepad_RightShoulder) { NextPage(); return FReply::Handled(); }
    if (Key == EKeys::G || Key == EKeys::F || Key == EKeys::Enter || UICGameUserSettings::IsGamepadAcceptKey(Key))
    {
        if (!Event.IsRepeat()) ConfirmSelection();
        return FReply::Handled();
    }
    if (Key == EKeys::Escape || Key == EKeys::Equals || UICGameUserSettings::IsGamepadBackKey(Key))
    {
        if (!Event.IsRepeat()) ClosePicker();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry, Event);
}
