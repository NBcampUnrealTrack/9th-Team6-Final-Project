// 플레이 화면에 현재 가능한 상호작용 안내를 표시합니다.
// 가까운 대상과 사용 입력을 바탕으로 채집·대화 같은 동작의 표시를 갱신합니다.

#include "UI/Gameplay/ICInteractionPromptHUD.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/Controller/ICPlayerController.h"
#include "Engine/Texture2D.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "UI/Gameplay/ICGameplayWidget.h"

namespace ICInteractionPromptHUD
{
namespace
{
const FLinearColor Ink(FColor::FromHex(TEXT("392B48")));

FSlateBrush Art(const TCHAR* Path)
{
    FSlateBrush Brush;
    Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr, Path));
    Brush.ImageSize = FVector2D(1., 1.);
    return Brush;
}

UTextBlock* Text(UWidgetTree& Tree, FName Name, const FText& Value, int32 Size, FLinearColor Color)
{
    auto* Label = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Label->SetText(Value);
    Label->SetFont(ICFrontendLayout::StoryFont(Size, true));
    Label->SetColorAndOpacity(Color);
    Label->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    Label->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Label;
}
}

void BuildRow(UWidgetTree& Tree)
{
    auto* Root = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("InteractionPrompt"));
    Root->SetVisibility(ESlateVisibility::HitTestInvisible);
    Tree.RootWidget = Root;
    auto* Backdrop = Tree.ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_PromptPaper"));
    Backdrop->SetBrush(Art(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Interaction/T_IC_InteractionPaper.T_IC_InteractionPaper")));
    auto* BackdropSlot = Root->AddChildToOverlay(Backdrop);
    BackdropSlot->SetHorizontalAlignment(HAlign_Fill);
    BackdropSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Content = Tree.ConstructWidget<UHorizontalBox>();
    auto* ContentSlot = Root->AddChildToOverlay(Content);
    ContentSlot->SetPadding(FMargin(12, 5));
    ContentSlot->SetVerticalAlignment(VAlign_Center);

    auto* KeySize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PromptKey"));
    KeySize->SetMinDesiredWidth(29);
    KeySize->SetMinDesiredHeight(28);
    auto* Key = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Frame_PromptKey"));
    Key->SetBrush(Art(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Interaction/T_IC_InteractionKey.T_IC_InteractionKey")));
    Key->SetPadding(FMargin(6, 1));
    Key->SetHorizontalAlignment(HAlign_Center);
    Key->SetVerticalAlignment(VAlign_Center);
    Key->SetContent(Text(Tree, TEXT("TXT_PromptKey"), INVTEXT("F"), 17, FLinearColor::White));
    KeySize->SetContent(Key);
    Content->AddChildToHorizontalBox(KeySize)->SetPadding(FMargin(0, 0, 8, 0));

    auto* LabelSize = Tree.ConstructWidget<USizeBox>();
    LabelSize->SetMaxDesiredWidth(485);
    LabelSize->SetContent(Text(Tree, TEXT("TXT_PromptAction"), ICText::Get(TEXT("GrowthDesk_Interact")), 20, Ink));
    Content->AddChildToHorizontalBox(LabelSize)->SetVerticalAlignment(VAlign_Center);
}

bool AddToHUD(UWidgetTree& Tree)
{
    if (Tree.FindWidget(TEXT("HUD_InteractionPrompts"))) return true;
    auto* Canvas = Cast<UCanvasPanel>(Tree.RootWidget);
    if (!Canvas) return false;
    auto* Group = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HUD_InteractionPrompts"));
    auto* Slot = Canvas->AddChildToCanvas(Group);
    Slot->SetAnchors(FAnchors(.5f, .79f));
    Slot->SetAlignment({.5f, 1.f});
    Slot->SetAutoSize(true);
    Slot->SetZOrder(4);
    auto* Rows = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InteractionRows"));
    Group->AddChildToVerticalBox(Rows)->SetHorizontalAlignment(HAlign_Center);
    auto* More = Text(Tree, TEXT("TXT_PromptSwitch"), FText::GetEmpty(), 14, FLinearColor::White);
    More->SetShadowColorAndOpacity(FLinearColor(.011f, .009f, .024f, 1.f));
    More->SetShadowOffset({1, 1});
    auto* MoreSlot = Group->AddChildToVerticalBox(More);
    MoreSlot->SetHorizontalAlignment(HAlign_Center);
    MoreSlot->SetPadding(FMargin(0, 4, 0, 0));
    More->SetVisibility(ESlateVisibility::Collapsed);
    if (auto* Legacy = Tree.FindWidget(TEXT("TXT_Hint"))) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    return true;
}
}

void UICGameplayWidget::RefreshInteractionPrompts(const AICPlayerController& Player)
{
    auto* Rows = Cast<UVerticalBox>(GetWidgetFromName(TEXT("InteractionRows")));
    if (!Rows) return;
    const int32 Wanted = Player.InteractionPrompts.Num();
    while (Rows->GetChildrenCount() > Wanted) Rows->RemoveChildAt(Rows->GetChildrenCount() - 1);
    while (Rows->GetChildrenCount() < Wanted)
    {
        auto* Row = ICWidgetTemplates::Create(this, TEXT("WBP_IC_InteractionPrompt"));
        if (!Row) break;
        auto* RowSlot = Rows->AddChildToVerticalBox(Row);
        RowSlot->SetHorizontalAlignment(HAlign_Center);
        RowSlot->SetPadding(FMargin(0, 0, 0, 3));
    }
    for (int32 Index = 0; Index < Rows->GetChildrenCount(); ++Index)
    {
        auto* Row = CastChecked<UUserWidget>(Rows->GetChildAt(Index));
        const auto& Prompt = Player.InteractionPrompts[Index];
        if (auto* Value = Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("TXT_PromptAction"))))
        {
            Value->SetText(Prompt.Label);
            const float Size = Prompt.bCompact ? 15.f : 20.f;
            if (Value->GetFont().Size != Size) Value->SetFont(ICFrontendLayout::StoryFont(Size, true));
        }
        if (auto* Key = Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("TXT_PromptKey"))))
            Key->SetText(Prompt.KeyOverride.IsEmpty() ? Player.InteractionPromptKey : Prompt.KeyOverride);
        if (auto* KeyFrame = Row->GetWidgetFromName(TEXT("PromptKey")))
            KeyFrame->SetVisibility(!Prompt.KeyOverride.IsEmpty() || (Prompt.bAllowsInput && Prompt.bSelected)
                ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        Row->SetRenderOpacity(Wanted > 1 && !Prompt.bSelected ? .72f : 1.f);
    }

    if (auto* Switch = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_PromptSwitch"))))
    {
        Switch->SetText(Player.InteractionPromptSwitchHint);
        Switch->SetVisibility(Player.InteractionPromptSwitchHint.IsEmpty()
            ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }
}
