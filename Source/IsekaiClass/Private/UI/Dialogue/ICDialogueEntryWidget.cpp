// NPC와 대화할 때 선택하는 항목 하나를 구성합니다.
// 항목의 글자, 모양, 활성 상태와 눌렀을 때의 요청을 연결합니다.

#include "UI/Dialogue/ICDialogueEntryWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "UI/Framework/ICFrontendLayout.h"

namespace
{
struct FDialogueRibbonStyle
{
    const TCHAR* TextureName;
    FColor Ink;
    FColor ActiveTint;
};

const FDialogueRibbonStyle* FindServiceRibbon(FName Entry)
{
    static const FDialogueRibbonStyle House{TEXT("T_IC_DialogueHouseButton"), FColor(93, 48, 35), FColor(171, 121, 95)};
    static const FDialogueRibbonStyle Companion{TEXT("T_IC_DialogueCompanionButton"), FColor(35, 73, 54), FColor(101, 154, 118)};
    static const FDialogueRibbonStyle Gamble{TEXT("T_IC_DialogueGambleButton"), FColor(88, 40, 78), FColor(151, 103, 142)};
    static const FDialogueRibbonStyle Shop{TEXT("T_IC_DialogueShopButton"), FColor(37, 68, 100), FColor(108, 135, 189)};
    if (Entry == TEXT("IC.Dialogue.VillageLoan") || Entry == TEXT("IC.Dialogue.VillagePlot"))
        return &House;
    if (Entry == TEXT("IC.Dialogue.Recruit") || Entry == TEXT("IC.Dialogue.Dismiss"))
        return &Companion;
    if (Entry == TEXT("IC.Dialogue.Gacha")) return &Gamble;
    if (Entry == TEXT("IC.Dialogue.Trade")) return &Shop;
    return nullptr;
}
}

FText UICDialogueEntryWidget::GetEntryText() const {return EntryLabel?EntryLabel->GetText():FText::GetEmpty();}
bool UICDialogueEntryWidget::IsServiceEntry(FName EntryID) { return FindServiceRibbon(EntryID) != nullptr; }

#if WITH_EDITOR
bool UICDialogueEntryWidget::BuildServiceLayout(UWidgetTree& Tree)
{
    auto* Button = Cast<UButton>(Tree.FindWidget(TEXT("EntryButton")));
    auto* Label = Cast<UTextBlock>(Tree.FindWidget(TEXT("EntryLabel")));
    if (!Button || !Label || Button->GetContent() != Label) return false;

    auto* LabelScale = Tree.ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("EntryLabelScale"));
    LabelScale->SetStretch(EStretch::ScaleToFitX);
    LabelScale->SetStretchDirection(EStretchDirection::DownOnly);
    auto* ContentSlot = CastChecked<UButtonSlot>(Button->SetContent(LabelScale));
    ContentSlot->SetHorizontalAlignment(HAlign_Fill);
    ContentSlot->SetVerticalAlignment(VAlign_Center);
    LabelScale->SetContent(Label);
    return true;
}
#endif

bool UICDialogueEntryWidget::CanSelectEntry() const {return EntryButton&&EntryButton->GetIsEnabled()&&IsVisible();}
bool UICDialogueEntryWidget::HasEntryFocus() const {return EntryButton&&EntryButton->HasKeyboardFocus();}
void UICDialogueEntryWidget::FocusEntry() {if(CanSelectEntry())EntryButton->SetKeyboardFocus();}
void UICDialogueEntryWidget::ActivateEntry()
{
    if (!CanSelectEntry()) return;
    SetSelected(true, true);
    HandleClicked();
}
void UICDialogueEntryWidget::SetSelected(bool Selected, bool bUserNavigated)
{
    bSelected = Selected;
    bUserSelected = Selected && (bUserNavigated || bUserSelected);
    RefreshAppearance();
}

void UICDialogueEntryWidget::RefreshAppearance()
{
    if (!EntryButton || !EntryLabel) return;
    const bool bActive = EntryButton->GetIsEnabled();
    const bool bHighlighted = bActive && (bButtonPressed || bButtonHovered || bUserSelected);
    const FLinearColor IdleTint = FLinearColor::White.CopyWithNewOpacity(bActive ? .88f : .44f);
    const FLinearColor ActiveTint = bButtonPressed ? HighlightTint * FLinearColor(.72f, .72f, .72f, 1.f) : HighlightTint;
    static const FLinearColor HighlightedInk = FLinearColor::FromSRGBColor(FColor(244, 239, 233));
    EntryButton->SetBackgroundColor(bHighlighted ? ActiveTint : IdleTint);
    EntryLabel->SetColorAndOpacity(bHighlighted ? HighlightedInk : InkColor);
}

void UICDialogueEntryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    EntryButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
    EntryButton->OnPressed.AddUniqueDynamic(this, &ThisClass::HandlePressed);
    EntryButton->OnReleased.AddUniqueDynamic(this, &ThisClass::HandleReleased);
    EntryButton->OnUnhovered.AddUniqueDynamic(this, &ThisClass::HandleUnhovered);
}

void UICDialogueEntryWidget::NativeDestruct()
{
    EntryButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleClicked);
    EntryButton->OnPressed.RemoveDynamic(this, &ThisClass::HandlePressed);
    EntryButton->OnReleased.RemoveDynamic(this, &ThisClass::HandleReleased);
    EntryButton->OnUnhovered.RemoveDynamic(this, &ThisClass::HandleUnhovered);
    bButtonPressed = false;
    bButtonHovered = false;
    RefreshAppearance();
    Super::NativeDestruct();
}

void UICDialogueEntryWidget::SetEntry(FName InEntryID, const FText& InLabel, bool IsEnabled, bool bFullSizeRibbon)
{
    EntryID = InEntryID;
    bButtonPressed = false;
    bButtonHovered = false;
    EntryLabel->SetText(InLabel);
    EntryButton->SetIsEnabled(IsEnabled);
    const bool bGift = InEntryID == TEXT("IC.Dialogue.Gift");
    const bool bTalk = InEntryID == TEXT("IC.Dialogue.Talk") || InEntryID == TEXT("IC.Dialogue.Close");
    const bool bQuestMenu = InEntryID == TEXT("IC.Dialogue.Quests");
    const FDialogueRibbonStyle* Service = FindServiceRibbon(InEntryID);
    static const FDialogueRibbonStyle Gift{TEXT("T_IC_DialogueGiftButton"), FColor(73, 51, 108), FColor(129, 109, 179)};
    static const FDialogueRibbonStyle Talk{TEXT("T_IC_DialogueTalkButton"), FColor(85, 57, 45), FColor(157, 121, 109)};
    static const FDialogueRibbonStyle Quest{TEXT("T_IC_DialogueTalkButton"), FColor(73, 54, 87), FColor(135, 118, 161)};
    static const FDialogueRibbonStyle Default{nullptr, FColor(73, 54, 87), FColor(135, 118, 161)};
    const FDialogueRibbonStyle& Look = Service ? *Service : bGift ? Gift : bTalk ? Talk : bQuestMenu ? Quest : Default;
    InkColor = FLinearColor::FromSRGBColor(Look.Ink);
    HighlightTint = FLinearColor::FromSRGBColor(Look.ActiveTint);
    if (Look.TextureName)
    {
        const FString Path = FString::Printf(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/%s%s.%s"),
            Service ? TEXT("DialogueActions/") : TEXT(""), Look.TextureName, Look.TextureName);
        auto* Texture = LoadObject<UTexture2D>(nullptr, *Path);
        if (Texture)
        {
            FSlateBrush Art;
            Art.SetResourceObject(Texture);
            Art.DrawAs = ESlateBrushDrawType::Image;
            Art.SetUVRegion((bTalk || bQuestMenu) ? FBox2D(FVector2D(.045, .21), FVector2D(.96, .77))
                : FBox2D(FVector2D(.035, .18), FVector2D(.97, .76)));
            FButtonStyle Style = EntryButton->GetStyle();
            Style.SetNormal(Art).SetHovered(Art).SetPressed(Art).SetDisabled(Art);
            if (bFullSizeRibbon)
            {
                if (auto* Size = Cast<USizeBox>(GetRootWidget())) Size->SetMinDesiredHeight(121);
                FSlateFontInfo Font = EntryLabel->GetFont();
                Font.Size = FMath::Max(Font.Size, 27.f);
                EntryLabel->SetFont(Font);
                const float Left = Service ? 126.f : 100.f;
                Style.SetNormalPadding(FMargin(Left, 11, 60, 0)).SetPressedPadding(FMargin(Left, 13, 60, 0));
                // 서비스 버튼의 긴 번역은 WBP_IC_DialogueEntryService의 EntryLabelScale에서 줄인다.
                // 일반 대화와 퀘스트는 WBP_IC_DialogueEntry의 기존 레이아웃을 공유한다.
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
    if (!CanSelectEntry()) return;
    if (EntryID==TEXT("IC.Dialogue.Gift"))
    {
        bButtonPressed=false;
        bButtonHovered=false;
        SetSelected(false);
    }
    OnEntryPressed.Broadcast(EntryID);
}

void UICDialogueEntryWidget::HandlePressed()
{
    bButtonPressed = true;
    RefreshAppearance();
}

void UICDialogueEntryWidget::HandleReleased()
{
    bButtonPressed = false;
    RefreshAppearance();
}

FReply UICDialogueEntryWidget::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
    // Slate can enter a newly opened button under an unmoving cursor.
    if (!bButtonHovered && EntryButton->GetIsEnabled() && EntryButton->IsHovered()
        && !Event.IsTouchEvent() && !Event.GetCursorDelta().IsNearlyZero())
    {
        bButtonHovered = true;
        RefreshAppearance();
    }
    return Super::NativeOnMouseMove(Geometry, Event);
}

void UICDialogueEntryWidget::HandleUnhovered()
{
    if (!bButtonHovered) return;
    bButtonHovered = false;
    RefreshAppearance();
}

void UICDialogueEntryWidget::NativeOnAddedToFocusPath(const FFocusEvent& FocusEvent)
{
    Super::NativeOnAddedToFocusPath(FocusEvent);
    if(CanSelectEntry())OnEntryFocused.Broadcast(EntryID);
}
