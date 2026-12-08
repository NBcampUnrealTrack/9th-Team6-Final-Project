#include "UI/Dialogue/ICDialogueEntryWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "UI/Framework/ICFrontendLayout.h"

FText UICDialogueEntryWidget::GetEntryText() const {return EntryLabel?EntryLabel->GetText():FText::GetEmpty();}
bool UICDialogueEntryWidget::CanSelectEntry() const {return EntryButton&&EntryButton->GetIsEnabled()&&IsVisible();}
bool UICDialogueEntryWidget::HasEntryFocus() const {return EntryButton&&EntryButton->HasKeyboardFocus();}
void UICDialogueEntryWidget::FocusEntry() {if(CanSelectEntry())EntryButton->SetKeyboardFocus();}
void UICDialogueEntryWidget::ActivateEntry() {if(CanSelectEntry())HandleClicked();}
void UICDialogueEntryWidget::SetSelected(bool Selected)
{
    bSelected = Selected;
    const bool bActive = EntryButton && EntryButton->GetIsEnabled();
    if (EntryButton) EntryButton->SetBackgroundColor(FLinearColor::White.CopyWithNewOpacity(!bActive ? .44f : Selected ? 1.f : .88f));
    if (EntryLabel) EntryLabel->SetColorAndOpacity(Selected ? FLinearColor(.16f, .12f, .29f) : FLinearColor(.26f, .20f, .39f));
}

void UICDialogueEntryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    EntryButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
    // A stationary mouse must not replace keyboard selection when choices are rebuilt.
}

void UICDialogueEntryWidget::NativeDestruct()
{
    EntryButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleClicked);
    Super::NativeDestruct();
}

void UICDialogueEntryWidget::SetEntry(FName InEntryID, const FText& InLabel, bool IsEnabled)
{
    EntryID = InEntryID;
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
            FButtonStyle Style = EntryButton->GetStyle();
            Style.SetNormal(Art).SetHovered(Art).SetPressed(Art).SetDisabled(Art);
            Style.SetNormalPadding(FMargin(74, 4, 15, 0)).SetPressedPadding(FMargin(74, 5, 15, 0));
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

void UICDialogueEntryWidget::HandleHovered()
{if(CanSelectEntry())OnEntryFocused.Broadcast(EntryID);}

void UICDialogueEntryWidget::NativeOnAddedToFocusPath(const FFocusEvent& FocusEvent)
{
    Super::NativeOnAddedToFocusPath(FocusEvent);
    if(CanSelectEntry())OnEntryFocused.Broadcast(EntryID);
}
