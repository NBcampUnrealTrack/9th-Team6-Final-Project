#include "UI/Dialogue/ICDialogueEntryWidget.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "UI/Framework/ICFrontendLayout.h"

FText UICDialogueEntryWidget::GetEntryText() const {return EntryLabel?EntryLabel->GetText():FText::GetEmpty();}
bool UICDialogueEntryWidget::CanSelectEntry() const {return EntryButton&&EntryButton->GetIsEnabled()&&IsVisible();}
bool UICDialogueEntryWidget::HasEntryFocus() const {return EntryButton&&EntryButton->HasKeyboardFocus();}
void UICDialogueEntryWidget::FocusEntry() {if(CanSelectEntry())EntryButton->SetKeyboardFocus();}
void UICDialogueEntryWidget::ActivateEntry() {if(CanSelectEntry())HandleClicked();}
void UICDialogueEntryWidget::SetSelected(bool Selected, bool bUserNavigated)
{
    bSelected = Selected;
    bRibbonKeyboardSelected = Selected && (bUserNavigated || bRibbonKeyboardSelected);
    RefreshAppearance();
}

void UICDialogueEntryWidget::RefreshAppearance()
{
    if (!EntryButton || !EntryLabel) return;
    const bool bActive = EntryButton->GetIsEnabled();
    const bool bRibbon = RibbonHoverTint.IsSet();
    const bool bHover = bActive && bRibbon && bRibbonHovered;
    const float Opacity = !bActive ? .44f : (!bRibbon && bSelected) ? 1.f : .88f;
    EntryButton->SetBackgroundColor(bHover ? RibbonHoverTint.GetValue() : FLinearColor::White.CopyWithNewOpacity(Opacity));

    const bool bSelectedLabel = bRibbon ? bRibbonKeyboardSelected : bSelected;
    const FLinearColor LabelColor = bSelectedLabel ? FLinearColor(.16f, .12f, .29f) : FLinearColor(.26f, .20f, .39f);
    EntryLabel->SetColorAndOpacity(bHover ? FLinearColor::White : LabelColor);
}

void UICDialogueEntryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    EntryButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
    EntryButton->OnUnhovered.AddUniqueDynamic(this, &ThisClass::HandleUnhovered);
}

void UICDialogueEntryWidget::NativeDestruct()
{
    EntryButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleClicked);
    EntryButton->OnUnhovered.RemoveDynamic(this, &ThisClass::HandleUnhovered);
    HandleUnhovered();
    Super::NativeDestruct();
}

void UICDialogueEntryWidget::SetEntry(FName InEntryID, const FText& InLabel, bool IsEnabled, bool bFullSizeRibbon)
{
    EntryID = InEntryID;
    RibbonHoverTint.Reset();
    bRibbonHovered = false;
    EntryLabel->SetText(InLabel);
    EntryButton->SetIsEnabled(IsEnabled);
    const bool bGift = InEntryID == TEXT("IC.Dialogue.Gift");
    const bool bTalk = InEntryID == TEXT("IC.Dialogue.Talk") || InEntryID == TEXT("IC.Dialogue.Close");
    if (bGift || bTalk)
    {
        auto* Texture = LoadObject<UTexture2D>(nullptr, bGift
            ? TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_DialogueGiftButton.T_IC_DialogueGiftButton")
            : TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_DialogueTalkButton.T_IC_DialogueTalkButton"));
        if (Texture)
        {
            FSlateBrush Art;
            Art.SetResourceObject(Texture);
            Art.DrawAs = ESlateBrushDrawType::Image;
            Art.SetUVRegion(bGift ? FBox2D(FVector2D(.035, .18), FVector2D(.97, .76))
                                  : FBox2D(FVector2D(.045, .21), FVector2D(.96, .77)));
            RibbonHoverTint = bGift ? FLinearColor(.60f, .48f, .76f) : FLinearColor(.61f, .45f, .34f);
            FButtonStyle Style = EntryButton->GetStyle();
            Style.SetNormal(Art).SetHovered(Art).SetPressed(Art).SetDisabled(Art);
            if (bFullSizeRibbon)
            {
                if (auto* Size = Cast<USizeBox>(GetRootWidget())) Size->SetMinDesiredHeight(121);
                FSlateFontInfo Font = EntryLabel->GetFont();
                Font.Size = FMath::Max(Font.Size, 27.f);
                EntryLabel->SetFont(Font);
                Style.SetNormalPadding(FMargin(100, 11, 60, 0)).SetPressedPadding(FMargin(100, 13, 60, 0));
            }
            else
            {
                Style.SetNormalPadding(FMargin(74, 4, 15, 0)).SetPressedPadding(FMargin(74, 5, 15, 0));
            }
            EntryButton->SetStyle(Style);
        }
    }
    else if (InLabel.ToString().Len() > 16)
    {
        EntryLabel->SetFont(ICFrontendLayout::StoryFont(17, true));
    }
    SetSelected(false);
}

void UICDialogueEntryWidget::HandleClicked()
{
    if(CanSelectEntry())OnEntryPressed.Broadcast(EntryID);
}

FReply UICDialogueEntryWidget::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
    // Slate can enter a newly opened button under an unmoving cursor.
    if (RibbonHoverTint.IsSet() && !bRibbonHovered && EntryButton->GetIsEnabled() && EntryButton->IsHovered()
        && !Event.IsTouchEvent() && !Event.GetCursorDelta().IsNearlyZero())
    {
        bRibbonHovered = true;
        RefreshAppearance();
    }
    return Super::NativeOnMouseMove(Geometry, Event);
}

void UICDialogueEntryWidget::HandleUnhovered()
{
    if (!bRibbonHovered) return;
    bRibbonHovered = false;
    RefreshAppearance();
}

void UICDialogueEntryWidget::NativeOnAddedToFocusPath(const FFocusEvent& FocusEvent)
{
    Super::NativeOnAddedToFocusPath(FocusEvent);
    if(CanSelectEntry())OnEntryFocused.Broadcast(EntryID);
}
