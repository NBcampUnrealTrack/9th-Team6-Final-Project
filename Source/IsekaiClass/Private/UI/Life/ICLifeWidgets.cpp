// 제작과 생활 기능에 쓰는 여러 위젯·버튼의 화면 동작을 구현합니다.
// 생활 시스템의 상태를 화면에 반영하고 사용자의 선택을 실제 요청으로 연결합니다.

#include "UI/Life/ICLifeWidgets.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "UI/Framework/ICText.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICJournalPresentation.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Core/Controller/ICPlayerController.h"
#include "NPC/LifeNPC/ICShopSubsystem.h"
#include "Codex/ICCodexSubsystem.h"
#include "Life/World/ICLifeActor.h"
#include "Life/Production/ICGatheringSubsystem.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICLocalization.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "TimerManager.h"
#include "HAL/PlatformTime.h"

namespace ICExpandedLifeUI
{
UTextBlock* LifeLabel(UWidgetTree* Tree,FName Name,FText Value,int32 Font=20)
{auto* Label=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);Label->SetText(Value);Label->SetFont(ICFrontendLayout::Font(Font));Label->SetColorAndOpacity(FLinearColor::White);Label->SetAutoWrapText(true);return Label;}
void LifeCaption(UUserWidget* Widget,FName Name,FText Value){if(auto* Label=Cast<UTextBlock>(Widget->GetWidgetFromName(Name)))Label->SetText(Value);}
void LifeRow(UVerticalBox* Column,UWidget* Child,float Gap=10){Column->AddChildToVerticalBox(Child)->SetPadding(FMargin(0,0,0,Gap));}
UButton* LifeButton(UWidgetTree* Tree,FName Name,FText Value)
{auto* Button=Tree->ConstructWidget<UButton>(UButton::StaticClass(),Name);Button->SetContent(LifeLabel(Tree,NAME_None,Value));Button->SetBackgroundColor(FLinearColor(.15f,.25f,.35f));return Button;}
UVerticalBox* LifePanel(UWidgetTree* Tree,float Width,float Height)
{
    auto* Root=Tree->ConstructWidget<UOverlay>();Tree->RootWidget=Root;
    auto* Shade=Tree->ConstructWidget<UBorder>();Shade->SetBrushColor(FLinearColor(0,0,0,.7f));Root->AddChildToOverlay(Shade)->SetHorizontalAlignment(HAlign_Fill);
    auto* Body=Tree->ConstructWidget<UBorder>();Body->SetBrushColor(FLinearColor(.045f,.07f,.1f));Body->SetPadding(FMargin(24));
    auto* Box=Tree->ConstructWidget<USizeBox>();Box->SetWidthOverride(Width);Box->SetHeightOverride(Height);Box->SetContent(Body);
    auto* Fit=Tree->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);Fit->SetStretchDirection(EStretchDirection::DownOnly);Fit->SetContent(Box);
    auto* Place=Root->AddChildToOverlay(Fit);Place->SetHorizontalAlignment(HAlign_Fill);Place->SetVerticalAlignment(VAlign_Fill);
    auto* Column=Tree->ConstructWidget<UVerticalBox>();Body->SetContent(Column);return Column;
}
UICUIManagerSubsystem* LifeUI(UUserWidget* Widget){return Widget->GetOwningLocalPlayer()?Widget->GetOwningLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>():nullptr;}
FText LifeItem(UUserWidget* Widget,FName ID){return Widget->GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->ItemName(ID);}
}

namespace
{
UTextBlock* ShopText(UWidgetTree& Tree, FName Name, FText Text, int32 Size, bool bBold = false)
{
    auto* Label = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Label->SetText(ICLocalization::Localize(Text));
    Label->SetFont(ICFrontendLayout::StoryFont(Size, bBold));
    Label->SetColorAndOpacity(ICJournalPresentation::Ink);
    Label->SetAutoWrapText(true);
    return Label;
}

UButton* ShopButton(UWidgetTree& Tree, FName Name, FText Text, bool bPrimary = false)
{
    auto* Button = Tree.ConstructWidget<UButton>(UButton::StaticClass(), Name);
    auto* Label = ShopText(Tree, NAME_None, Text, 21, true);
    Label->SetJustification(ETextJustify::Center);
    Button->SetContent(Label);
    ICUITheme::PaintWashButton(*Button, bPrimary);
    return Button;
}

UICLifeChoiceButton* ShopItemRow(UUserWidget& Owner, int32 Index, const FICItemRow* Item, const FText& Name,
    const FText& Quantity, int64 PriceGold)
{
    // WBP_IC_ShopItemRow에서 상품·장바구니 행의 모양을 공통 수정한다.
    // 아래 코드는 버튼 이벤트와 거래에 필요한 이름·아이콘·수량·가격만 채운다.
    auto* Entry = ICWidgetTemplates::Create<UICLifeChoiceButton>(&Owner, TEXT("WBP_IC_ShopItemRow"));
    if (!Entry) return nullptr;
    Entry->Configure(Index, ICLocalization::Localize(Name));
    CastChecked<UImage>(Entry->GetWidgetFromName(TEXT("IMG_Item")))->SetBrushFromTexture(Item ? Item->Icon.LoadSynchronous() : nullptr);
    auto* Count = CastChecked<UTextBlock>(Entry->GetWidgetFromName(TEXT("TXT_Quantity")));
    Count->SetText(ICLocalization::Localize(Quantity));
    Count->SetVisibility(Quantity.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    auto* Price = CastChecked<UTextBlock>(Entry->GetWidgetFromName(TEXT("TXT_Price")));
    Price->SetText(FText::Format(FText::AsCultureInvariant(TEXT("{0} G")), FText::AsNumber(PriceGold)));
    return Entry;
}
}

bool UICShopWidget::BuildItemRowLayout(UWidgetTree& Tree)
{
    // 기존 LifeChoice WBP의 루트와 버튼 바인딩을 복제한 뒤, 기존 상점 런타임 배치를 에셋에 저장한다.
    auto* Button = Cast<UButton>(Tree.FindWidget(TEXT("BTN_Select")));
    auto* Label = Cast<UTextBlock>(Tree.FindWidget(TEXT("TXT_Label")));
    if (!Button || !Label) return false;
    Label->RemoveFromParent();
    auto* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ShopItemRow"));
    auto* RowSlot = CastChecked<UButtonSlot>(Button->SetContent(Row));
    RowSlot->SetHorizontalAlignment(HAlign_Fill);
    RowSlot->SetVerticalAlignment(VAlign_Center);
    ICJournalPresentation::Style(*Button);
    auto Style = Button->GetStyle();
    Style.SetNormalPadding(FMargin(12, 6)).SetPressedPadding(FMargin(12, 7, 12, 5));
    Button->SetStyle(Style);

    auto* IconBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("IconBounds"));
    IconBox->SetWidthOverride(40);
    IconBox->SetHeightOverride(40);
    auto* Icon = Tree.ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_Item"));
    Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
    IconBox->SetContent(Icon);
    auto* IconSlot = Row->AddChildToHorizontalBox(IconBox);
    IconSlot->SetVerticalAlignment(VAlign_Center);
    IconSlot->SetPadding(FMargin(0, 0, 12, 0));

    auto* Details = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ItemDetails"));
    auto* DetailsSlot = Row->AddChildToHorizontalBox(Details);
    DetailsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    DetailsSlot->SetVerticalAlignment(VAlign_Center);

    // 기존 공용 라벨의 바인딩 이름을 유지하고 상점에 쓰던 글꼴과 색을 적용한다.
    Label->SetText(FText::GetEmpty());
    Label->SetFont(ICFrontendLayout::StoryFont(18, true));
    Label->SetColorAndOpacity(ICJournalPresentation::Ink);
    Label->SetJustification(ETextJustify::Left);
    Label->SetAutoWrapText(true);
    Details->AddChildToVerticalBox(Label);

    auto* Count = ShopText(Tree, TEXT("TXT_Quantity"), FText::GetEmpty(), 15);
    Count->SetColorAndOpacity(ICJournalPresentation::Secondary);
    Details->AddChildToVerticalBox(Count);

    auto* Price = ShopText(Tree, TEXT("TXT_Price"), FText::GetEmpty(), 18, true);
    Price->SetJustification(ETextJustify::Right);
    Price->SetAutoWrapText(false);
    auto* PriceSlot = Row->AddChildToHorizontalBox(Price);
    PriceSlot->SetVerticalAlignment(VAlign_Center);
    PriceSlot->SetPadding(FMargin(10, 0, 0, 0));
    return true;
}

void UICLifeChoiceButton::Configure(int32 Index,FText Caption)
{
    Choice=Index;SetCaption(Caption);OnClicked.AddUniqueDynamic(this,&ThisClass::Choose);
}

void UICSleepSummaryWidget::BuildLayout(UWidgetTree* Tree)
{
    auto* Root = Tree->ConstructWidget<UOverlay>();
    Tree->RootWidget = Root;
    Root->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Bounds = Tree->ConstructWidget<USizeBox>();
    Bounds->SetMinDesiredWidth(390.f);
    auto* Placement = Root->AddChildToOverlay(Bounds);
    Placement->SetHorizontalAlignment(HAlign_Center);
    Placement->SetVerticalAlignment(VAlign_Top);
    Placement->SetPadding(FMargin(0, 38, 0, 0));

    auto* Card = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("SleepSummaryCard"));
    Card->SetPadding(FMargin(44, 29, 40, 33));
    Card->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr, TEXT(
        "/Game/IsekaiClass/UI/Textures/Watercolor/Sleep/T_IC_SleepPaper.T_IC_SleepPaper")));
    Bounds->SetContent(Card);
    auto* Row = Tree->ConstructWidget<UHorizontalBox>();
    Card->SetContent(Row);
    auto* Moon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_SleepSummaryMoon"));
    Moon->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr, TEXT(
        "/Game/IsekaiClass/UI/Textures/Watercolor/Sleep/T_IC_SleepMoon.T_IC_SleepMoon")));
    auto* MoonSize = Tree->ConstructWidget<USizeBox>();
    MoonSize->SetWidthOverride(54.f);
    MoonSize->SetHeightOverride(54.f);
    MoonSize->SetContent(Moon);
    auto* MoonSlot = Row->AddChildToHorizontalBox(MoonSize);
    MoonSlot->SetPadding(FMargin(0,0,18,0));
    MoonSlot->SetVerticalAlignment(VAlign_Center);
    auto* Lines = Tree->ConstructWidget<UVerticalBox>();
    Row->AddChildToHorizontalBox(Lines)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto AddLine = [&](FName Name, int32 Size, FColor Color, bool bBold, float Gap)
    {
        auto* Label = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
        Label->SetFont(ICFrontendLayout::StoryFont(Size, bBold));
        Label->SetColorAndOpacity(FLinearColor::FromSRGBColor(Color));
        ICExpandedLifeUI::LifeRow(Lines, Label, Gap);
    };
    AddLine(TEXT("TXT_SleepTimeRange"), 30, FColor(47,39,74), true, 5.f);
    AddLine(TEXT("TXT_SleepDuration"), 17, FColor(88,69,119), false, 4.f);
    AddLine(TEXT("TXT_SleepRecovery"), 18, FColor(51,83,71), true, 0.f);
}

void UICSleepSummaryWidget::NativeOnInitialized()
{Super::NativeOnInitialized();SetVisibility(ESlateVisibility::HitTestInvisible);}

UICSleepSummaryWidget* UICSleepSummaryWidget::Show(AICPlayerController& Player, const FICSleepSummary& Summary)
{
    auto* Type=LoadClass<UICSleepSummaryWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_SleepSummary.WBP_IC_SleepSummary_C"));
    auto* Widget = Type?CreateWidget<UICSleepSummaryWidget>(&Player, Type):nullptr;
    if (!Widget) return nullptr;
    const auto TimeOfDay = [](double GameMinute)
    {
        const int32 Minute = FMath::FloorToInt(FMath::Fmod(FMath::Max(0., GameMinute), 1440.));
        return FText::AsCultureInvariant(FString::Printf(TEXT("%02d:%02d"), Minute / 60, Minute % 60));
    };
    using namespace ICExpandedLifeUI;
    LifeCaption(Widget, TEXT("TXT_SleepTimeRange"),
        FText::Format(INVTEXT("{0} → {1}"), TimeOfDay(Summary.StartGameMinute), TimeOfDay(Summary.EndGameMinute)));
    const int64 SleptMinutes = FMath::RoundToInt64(FMath::Max(0., Summary.EndGameMinute - Summary.StartGameMinute));
    LifeCaption(Widget, TEXT("TXT_SleepDuration"), FText::Format(
        ICLocalization::Localize(NSLOCTEXT("ICSleepSummary", "Duration", "수면 {0}시간 {1}분")),
        FText::AsNumber(SleptMinutes / 60), FText::AsNumber(SleptMinutes % 60)));
    const FNumberFormattingOptions RecoveryFormat = FNumberFormattingOptions().SetMaximumFractionalDigits(1);
    LifeCaption(Widget, TEXT("TXT_SleepRecovery"), FText::Format(
        ICLocalization::Localize(NSLOCTEXT("ICSleepSummary", "Recovery", "HP {0} 증가   ·   SP {1} 증가")),
        FText::AsNumber(Summary.RecoveredHP, &RecoveryFormat), FText::AsNumber(Summary.RecoveredSP, &RecoveryFormat)));
    Widget->DismissAt = FPlatformTime::Seconds() + 3.;
    return Widget->AddToPlayerScreen(99) ? Widget : nullptr;
}

void UICSleepSummaryWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
    Super::NativeTick(Geometry, DeltaSeconds);
    if (DismissAt > 0 && FPlatformTime::Seconds() >= DismissAt) RemoveFromParent();
}


bool UICSeedPickerWidget::BuildLayout(UWidgetTree* Tree)
{
    using namespace ICExpandedLifeUI;auto* Body=LifePanel(Tree,700,570);
    LifeRow(Body,LifeLabel(Tree,NAME_None,NSLOCTEXT("ICFarm","ChooseSeed","심을 씨앗 선택"),28));
    LifeRow(Body,LifeLabel(Tree,TEXT("TXT_SeedInfo"),NSLOCTEXT("ICFarm","SeedInfo","씨앗 1개를 사용해 이 칸의 중앙에 심습니다.")));
    auto* List=Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("SeedList"));Body->AddChildToVerticalBox(List)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    LifeRow(Body,LifeButton(Tree,TEXT("BTN_SeedCancel"),NSLOCTEXT("ICFarm","SeedCancel","취소")),0);return true;
}
void UICSeedPickerWidget::NativeOnInitialized()
{Super::NativeOnInitialized();SetIsFocusable(true);CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_SeedCancel")))->OnClicked.AddUniqueDynamic(this,&ThisClass::ClosePicker);}
bool UICSeedPickerWidget::Open(AICPlayerController* Player,AICLifeActor* Plot)
{
    if(!Player||!Plot||!Player->GetLocalPlayer())return false;
    auto* Type=LoadClass<UICSeedPickerWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_SeedPicker.WBP_IC_SeedPicker_C"));
    auto* Widget=CreateWidget<UICSeedPickerWidget>(Player,Type);if(!Widget)return false;
    Widget->Target=Plot;auto* UI=ICExpandedLifeUI::LifeUI(Widget);if(!UI||!UI->OpenScreen(Widget,true,180))return false;Widget->Refresh();Widget->SetKeyboardFocus();return true;
}
void UICSeedPickerWidget::Refresh()
{
    using namespace ICExpandedLifeUI;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!PC)return;
    auto* Definitions=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();Definitions->GetDefinitionIDs(EICDefinitionType::Crop,CropIDs);CropIDs.Sort(FNameLexicalLess());
    auto* List=CastChecked<UScrollBox>(GetWidgetFromName(TEXT("SeedList")));List->ClearChildren();FICDefinitionResult R;
    for(int32 Index=0;Index<CropIDs.Num();++Index)if(const auto* Crop=Definitions->Find<FICCropRow>(CropIDs[Index],R))
    {
        const int32 Count=PC->GetInventory()->CountItem(Crop->SeedItemID);auto* Button=ICWidgetTemplates::Create<UICLifeChoiceButton>(this,TEXT("WBP_IC_LifeChoice"));
        Button->Configure(Index,FText::Format(NSLOCTEXT("ICFarm","SeedCount","{0}   보유 {1}개"),LifeItem(this,Crop->SeedItemID),FText::AsNumber(Count)));
        Button->SetIsEnabled(Count>0);Button->OnChoice.AddUniqueDynamic(this,&ThisClass::PickSeed);List->AddChild(Button);
    }
}
void UICSeedPickerWidget::PickSeed(int32 Index)
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!PC||!Target.IsValid()||!CropIDs.IsValidIndex(Index))return;
    FICDefinitionResult Lookup;const auto* Definition=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICCropRow>(CropIDs[Index],Lookup);
    if(!Definition||PC->GetInventory()->CountItem(Definition->SeedItemID)<1)return;
    TWeakObjectPtr<AICLifeActor> Plot=Target;TWeakObjectPtr<AICPlayerController> Player=PC;const FName Crop=CropIDs[Index];ClosePicker();
    PC->GetWorldTimerManager().SetTimerForNextTick([Plot,Player,Crop](){if(Plot.IsValid()&&Player.IsValid())Player->GetGameInstance()->GetSubsystem<UICGatheringSubsystem>()->StartPlant(Plot.Get(),Player.Get(),Crop);});
}
void UICSeedPickerWidget::ClosePicker(){if(auto* UI=ICExpandedLifeUI::LifeUI(this))UI->CloseScreen(this);else RemoveFromParent();}
FReply UICSeedPickerWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    const FKey Key=UICGameUserSettings::MenuKey(Event.GetKey());if(Key==EKeys::Escape){ClosePicker();return FReply::Handled();}
    if(Key==EKeys::W||Key==EKeys::Up||Key==EKeys::S||Key==EKeys::Down)
    {Selected=FMath::Clamp(Selected+(Key==EKeys::S||Key==EKeys::Down?1:-1),0,FMath::Max(0,CropIDs.Num()-1));auto* List=CastChecked<UScrollBox>(GetWidgetFromName(TEXT("SeedList")));if(List->GetChildAt(Selected)){List->ScrollWidgetIntoView(List->GetChildAt(Selected));List->GetChildAt(Selected)->SetKeyboardFocus();}return FReply::Handled();}
    if((Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)&&!Event.IsRepeat()){PickSeed(Selected);return FReply::Handled();}return Super::NativeOnPreviewKeyDown(Geometry,Event);
}

bool UICShopWidget::BuildLayout(UWidgetTree* Tree)
{
    using namespace ICExpandedLifeUI;
    auto* Root = Tree->ConstructWidget<UOverlay>();
    Tree->RootWidget = Root;
    auto* Shade = Tree->ConstructWidget<UBorder>();
    Shade->SetBrushColor(FLinearColor(.038f, .028f, .085f, .69f));
    ICJournalPresentation::Fill(*Root, Shade);

    auto* Fit = Tree->ConstructWidget<UScaleBox>();
    Fit->SetStretch(EStretch::ScaleToFit);
    Fit->SetStretchDirection(EStretchDirection::DownOnly);
    auto* Place = Root->AddChildToOverlay(Fit);
    Place->SetPadding(FMargin(28, 22));
    Place->SetHorizontalAlignment(HAlign_Fill);
    Place->SetVerticalAlignment(VAlign_Fill);
    auto* Bounds = Tree->ConstructWidget<USizeBox>();
    Bounds->SetWidthOverride(1120);
    Bounds->SetHeightOverride(674);
    Fit->SetContent(Bounds);
    auto* ShopPaperBorder = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ShopPaper"));
    ShopPaperBorder->SetBrush(ICUITheme::MenuPaperBrush());
    ShopPaperBorder->SetPadding(FMargin(88, 67, 88, 62));
    Bounds->SetContent(ShopPaperBorder);
    auto* Body = Tree->ConstructWidget<UVerticalBox>();
    ShopPaperBorder->SetContent(Body);

    auto* Header = Tree->ConstructWidget<UHorizontalBox>();
    LifeRow(Body, Header, 16);
    auto* Title = ShopText(*Tree, TEXT("TXT_ShopTitle"), NSLOCTEXT("ICShop","Title","씨앗 상점"), 35, true);
    Header->AddChildToHorizontalBox(Title)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Wallet = ICJournalPresentation::Panel(*Tree, TEXT("ShopWallet"), FMargin(18, 8));
    Wallet->SetContent(ShopText(*Tree, TEXT("TXT_ShopGold"), FText::GetEmpty(), 20, true));
    Header->AddChildToHorizontalBox(Wallet)->SetVerticalAlignment(VAlign_Center);

    auto* Columns = Tree->ConstructWidget<UHorizontalBox>();
    Body->AddChildToVerticalBox(Columns)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto AddColumn = [&](FName Name, float Weight, FMargin Margin)
    {
        auto* Panel = ICJournalPresentation::Panel(*Tree, Name, FMargin(13));
        auto* Slot = Columns->AddChildToHorizontalBox(Panel);
        FSlateChildSize Size(ESlateSizeRule::Fill);
        Size.Value = Weight;
        Slot->SetSize(Size);
        Slot->SetPadding(Margin);
        auto* Column = Tree->ConstructWidget<UVerticalBox>();
        Panel->SetContent(Column);
        return Column;
    };
    auto* Catalog = AddColumn(TEXT("ShopCatalogPanel"), 1.55f, FMargin(0, 0, 13, 0));
    auto* Basket = AddColumn(TEXT("ShopBasketPanel"), 1.f, FMargin(0));

    auto* Tabs = Tree->ConstructWidget<UHorizontalBox>();
    LifeRow(Catalog, Tabs, 9);
    auto* Buy = Tabs->AddChildToHorizontalBox(ShopButton(*Tree, TEXT("BTN_BuyTab"), NSLOCTEXT("ICShop","BuyTab","구매"), true));
    Buy->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Buy->SetPadding(FMargin(0, 0, 8, 0));
    Tabs->AddChildToHorizontalBox(ShopButton(*Tree, TEXT("BTN_SellTab"), NSLOCTEXT("ICShop","SellTab","판매")))
        ->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Items = Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("ShopItems"));
    Catalog->AddChildToVerticalBox(Items)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

    LifeRow(Basket, ShopText(*Tree, NAME_None,
        NSLOCTEXT("ICShop","Cart","장바구니 · 클릭하면 1개씩 제외"), 19, true), 8);
    auto* CartList = Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("ShopCart"));
    Basket->AddChildToVerticalBox(CartList)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Total = ShopText(*Tree, TEXT("TXT_ShopTotal"), FText::GetEmpty(), 23, true);
    Total->SetJustification(ETextJustify::Right);
    Basket->AddChildToVerticalBox(Total)->SetPadding(FMargin(0, 12, 4, 0));

    auto* Footer = Tree->ConstructWidget<UHorizontalBox>();
    Body->AddChildToVerticalBox(Footer)->SetPadding(FMargin(0, 13, 0, 0));
    auto* Notice = ShopText(*Tree, TEXT("TXT_ShopNotice"), FText::GetEmpty(), 17);
    auto* NoticeSlot = Footer->AddChildToHorizontalBox(Notice);
    NoticeSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    NoticeSlot->SetVerticalAlignment(VAlign_Center);
    NoticeSlot->SetPadding(FMargin(3, 0, 12, 0));
    auto AddAction = [&](FName Name, FText Label, float Width, bool bPrimary)
    {
        auto* Size = Tree->ConstructWidget<USizeBox>();
        Size->SetMinDesiredWidth(Width);
        Size->SetMinDesiredHeight(46);
        Size->SetContent(ShopButton(*Tree, Name, Label, bPrimary));
        Footer->AddChildToHorizontalBox(Size)->SetPadding(FMargin(8, 0, 0, 0));
    };
    AddAction(TEXT("BTN_ShopCancel"), NSLOCTEXT("ICShop","Cancel","취소하고 나가기"), 166, false);
    AddAction(TEXT("BTN_Checkout"), NSLOCTEXT("ICShop","CheckoutBuy","구매하기"), 146, true);
    return true;
}
void UICShopWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetIsFocusable(true);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_BuyTab")))->OnClicked.AddUniqueDynamic(this,&ThisClass::BuyTab);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_SellTab")))->OnClicked.AddUniqueDynamic(this,&ThisClass::SellTab);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Checkout")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Checkout);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_ShopCancel")))->OnClicked.AddUniqueDynamic(this,&ThisClass::CloseShop);
}
bool UICShopWidget::Open(AICPlayerController* Player,FName ServiceID)
{
    if(!Player||!Player->GetLocalPlayer())return false;FString Failure;
    if(!Player->GetGameInstance()->GetSubsystem<UICShopSubsystem>()->CanUseShop(ServiceID,Failure)){Player->Show(Failure);return false;}
    auto* Type=LoadClass<UICShopWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_Shop.WBP_IC_Shop_C"));auto* Widget=CreateWidget<UICShopWidget>(Player,Type);if(!Widget)return false;
    Player->SetMenu(TEXT(""));Widget->Service=ServiceID;auto* UI=ICExpandedLifeUI::LifeUI(Widget);if(!UI||!UI->OpenScreen(Widget,true,180))return false;Widget->Refresh();Widget->SetKeyboardFocus();return true;
}
void UICShopWidget::SelectTab(bool Sell){if(bSubmitting)return;bSelling=Sell;Selected=0;Cart.Reset();ICExpandedLifeUI::LifeCaption(this,TEXT("TXT_ShopNotice"),Sell?ICText::Get(TEXT("AtlasShopLowGradeSale")):FText::GetEmpty());Refresh();}
void UICShopWidget::Refresh()
{
    using namespace ICExpandedLifeUI;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!PC)return;auto* Shop=GetGameInstance()->GetSubsystem<UICShopSubsystem>();
    Items.Reset();Prices.Reset();auto* List=CastChecked<UScrollBox>(GetWidgetFromName(TEXT("ShopItems")));
    const float ItemOffset = List->GetScrollOffset();
    List->ClearChildren();TArray<FICShopOffer> Offers;FString Failure;
    if(!Shop->GetOffers(Service,Offers,Failure)){LifeCaption(this,TEXT("TXT_ShopNotice"),FText::FromString(Failure));return;}
    if(bSelling)
    {
        for(const auto& ItemSlot:PC->GetInventory()->GetSnapshot().Bag.Slots)if(!ItemSlot.IsEmpty()&&!Items.Contains(ItemSlot.ItemID))
            if(const auto* Item=PC->GetInventory()->Find(ItemSlot.ItemID);Item&&Item->bCanSell&&Item->SellPrice>0&&Item->Kind!=EPlayerItemKind::Quest&&Shop->GetSellableCount(PC,ItemSlot.ItemID)>0){int64 Quote=0;if(Shop->GetSellQuote(PC,ItemSlot.ItemID,1,Quote)){Items.Add(ItemSlot.ItemID);Prices.Add(ItemSlot.ItemID,static_cast<int32>(Quote));}}
    }
    else for(const auto& Offer:Offers){Items.Add(Offer.ItemID);Prices.Add(Offer.ItemID,Offer.FinalPrice);}
    Selected = FMath::Clamp(Selected, 0, FMath::Max(0, Items.Num() - 1));
    auto* Inventory = PC->GetInventory();
    for(int32 Index=0;Index<Items.Num();++Index)
    {
        const FName ID = Items[Index];
        auto* Button = ShopItemRow(*this, Index, Inventory->Find(ID), LifeItem(this, ID),
            ICText::FormatText(TEXT("HouseStockCount"), Inventory->CountItem(ID)), Prices.FindRef(ID));
        if (!Button) continue;
        Button->OnChoice.AddUniqueDynamic(this, &ThisClass::ItemPicked);
        CastChecked<UScrollBoxSlot>(List->AddChild(Button))->SetPadding(EntryPadding);
    }
    List->SetScrollOffset(ItemOffset);
    auto* CartList=CastChecked<UScrollBox>(GetWidgetFromName(TEXT("ShopCart")));CartList->ClearChildren();int64 Total=0;
    for(int32 Index=0;Index<Cart.Num();++Index)
    {
        const auto& Entry=Cart[Index];int64 LineTotal=int64(Prices.FindRef(Entry.ItemID))*Entry.Count;
        if(bSelling&&!Shop->GetSellQuote(PC,Entry.ItemID,Entry.Count,LineTotal))LineTotal=0;
        Total += LineTotal;
        auto* Button = ShopItemRow(*this, 10000 + Index, Inventory->Find(Entry.ItemID), LifeItem(this, Entry.ItemID),
            FText::Format(FText::AsCultureInvariant(TEXT("×{0}")), FText::AsNumber(Entry.Count)), LineTotal);
        if (!Button) continue;
        Button->OnChoice.AddUniqueDynamic(this, &ThisClass::ItemPicked);
        CastChecked<UScrollBoxSlot>(CartList->AddChild(Button))->SetPadding(EntryPadding);
    }
    const int32 WalletBalance = PC->GetWorldState()->ExportState().Gold;
    LifeCaption(this,TEXT("TXT_ShopGold"),FText::Format(ICLocalization::Localize(NSLOCTEXT("ICShop","Gold","보유 골드 {0} G")),FText::AsNumber(WalletBalance)));
    LifeCaption(this,TEXT("TXT_ShopTotal"),FText::Format(ICLocalization::Localize(NSLOCTEXT("ICShop","Total","합계 {0} G")),FText::AsNumber(Total)));
    auto* Submit=CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Checkout")));Submit->SetIsEnabled(!Cart.IsEmpty()&&(bSelling||Total<=WalletBalance));
    if(auto* Caption=Cast<UTextBlock>(Submit->GetContent()))Caption->SetText(ICLocalization::Localize(
        bSelling?NSLOCTEXT("ICShop","CheckoutSell","판매하기"):NSLOCTEXT("ICShop","CheckoutBuy","구매하기")));
    ICUITheme::PaintWashButton(*CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_BuyTab"))), !bSelling);
    ICUITheme::PaintWashButton(*CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_SellTab"))), bSelling);
    SetKeyboardFocus();
}
void UICShopWidget::ItemPicked(int32 Index)
{
    if(bSubmitting)return;
    if(Index>=10000){const int32 Cell=Index-10000;if(Cart.IsValidIndex(Cell)&&--Cart[Cell].Count<=0)Cart.RemoveAt(Cell);Refresh();return;}
    if(!Items.IsValidIndex(Index))return;Selected=Index;const FName ID=Items[Index];auto* Entry=Cart.FindByPredicate([&](const auto& Value){return Value.ItemID==ID;});
    if(Entry&&Entry->Count>=999)return;
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(bSelling&&GetGameInstance()->GetSubsystem<UICShopSubsystem>()->GetSellableCount(PC,ID)<(Entry?Entry->Count:0)+1)return;
    if(Entry)++Entry->Count;else{FICItemAmount Line;Line.ItemID=ID;Line.Count=1;Cart.Add(Line);}Refresh();
}
bool UICShopWidget::SubmitCart()
{
    if(bSubmitting||Cart.IsEmpty())return false;TGuardValue<bool> Guard(bSubmitting,true);FText Reason;const bool Done=GetGameInstance()->GetSubsystem<UICShopSubsystem>()->Checkout(Cast<AICPlayerController>(GetOwningPlayer()),Service,Cart,bSelling,Reason);
    if(Done)Cart.Reset();Refresh();ICExpandedLifeUI::LifeCaption(this,TEXT("TXT_ShopNotice"),Done?NSLOCTEXT("ICShop","Done","거래가 완료됐습니다."):Reason);return Done;
}
void UICShopWidget::CloseShop(){if(bSubmitting)return;Cart.Reset();if(auto* UI=ICExpandedLifeUI::LifeUI(this))UI->CloseScreen(this);else RemoveFromParent();}
FReply UICShopWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    const FKey Key=UICGameUserSettings::MenuKey(Event.GetKey());
    if(Key==EKeys::Escape){if(!Event.IsRepeat())CloseShop();return FReply::Handled();}
    if(Key==EKeys::A||Key==EKeys::Left||Key==EKeys::D||Key==EKeys::Right)
    {if(!Event.IsRepeat())SelectTab(Key==EKeys::D||Key==EKeys::Right);return FReply::Handled();}
    if(Key==EKeys::W||Key==EKeys::Up||Key==EKeys::S||Key==EKeys::Down)
    {
        const bool Down=Key==EKeys::S||Key==EKeys::Down;
        auto* Checkout=GetWidgetFromName(TEXT("BTN_Checkout"));
        if(Down&&Selected>=Items.Num()-1&&Checkout&&Checkout->GetIsEnabled())
        {Checkout->SetUserFocus(GetOwningPlayer());return FReply::Handled();}
        if(!Down&&Checkout&&Checkout->HasKeyboardFocus())Selected=Items.Num();
        Selected=FMath::Clamp(Selected+(Down?1:-1),0,FMath::Max(0,Items.Num()-1));
        auto* List=CastChecked<UScrollBox>(GetWidgetFromName(TEXT("ShopItems")));
        if(List->GetChildrenCount()>Selected){List->ScrollWidgetIntoView(List->GetChildAt(Selected));List->GetChildAt(Selected)->SetUserFocus(GetOwningPlayer());}
        return FReply::Handled();
    }
    if(Key==EKeys::Enter)
    {
        if(!Event.IsRepeat())
        {
            UButton* Focused=nullptr;
            WidgetTree->ForEachWidget([&](UWidget* Widget){if(auto* Button=Cast<UButton>(Widget);Button&&Button->HasKeyboardFocus()&&Button->GetIsEnabled())Focused=Button;});
            if(Focused)Focused->OnClicked.Broadcast();else ItemPicked(Selected);
        }
        return FReply::Handled();
    }
    if(Event.GetKey()==EKeys::R||Event.GetKey()==UICGameUserSettings::GamepadFaceKey(0))
    {if(!Event.IsRepeat())SubmitCart();return FReply::Handled();}
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
