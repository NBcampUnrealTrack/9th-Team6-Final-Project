// 성장 작업대에서 사용할 성장책과 효과를 보여 줍니다.
// 선택한 항목과 수치를 확인한 뒤 사용 요청을 성장 시스템에 넘깁니다.

#include "UI/Life/ICGrowthDeskWidget.h"
#include "Life/Crafting/ICGrowthDesk.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "Codex/ICCodexSubsystem.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Core/Controller/ICPlayerController.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/Spacer.h"
#include "Components/WidgetSwitcher.h"
#include "Components/TextBlock.h"
#include "Components/ButtonSlot.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"

namespace ICGrowthDeskLayout
{
const FLinearColor DeskInk = FLinearColor::FromSRGBColor(FColor(49,39,77));
const FLinearColor DeskMutedInk = FLinearColor::FromSRGBColor(FColor(90,67,122));

UTextBlock* Label(UWidgetTree* T,FName Name,FText Text,int32 Size=20,bool bBold=false)
{
    auto* W=T->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);
    W->SetText(Text);W->SetFont(ICFrontendLayout::StoryFont(Size,bBold));
    W->SetAutoWrapText(true);W->SetColorAndOpacity(DeskInk);W->SetVisibility(ESlateVisibility::HitTestInvisible);return W;
}
void DeskAdd(UVerticalBox* B,UWidget* W,float Margin=16){B->AddChildToVerticalBox(W)->SetPadding(FMargin(0,0,0,Margin));}
UButton* DeskButton(UWidgetTree* T,FName Name,FText Text,bool bPrimary=false)
{
    auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),Name);
    ICUITheme::PaintWatercolorButton(*B,bPrimary);
    auto* Caption=Label(T,NAME_None,Text,20,true);
    Caption->SetJustification(ETextJustify::Center);
    auto* Slot=CastChecked<UButtonSlot>(B->SetContent(Caption));
    Slot->SetHorizontalAlignment(HAlign_Fill);
    Slot->SetPadding(FMargin(26,9));
    return B;
}
void Text(UUserWidget* UI,FName Name,FText Value){if(auto* T=Cast<UTextBlock>(UI->GetWidgetFromName(Name)))T->SetText(Value);}

void PaintPortrait(UICCodexCellWidget& Card, bool bSelected)
{
    auto* Button = CastChecked<UButton>(Card.GetWidgetFromName(TEXT("BTN_Cell")));
    auto Style = Button->GetStyle();
    const FLinearColor Edge = FLinearColor::FromSRGBColor(FColor(184,163,201));
    const FLinearColor SelectedEdge = FLinearColor::FromSRGBColor(FColor(175,133,74));
    const FLinearColor SelectedFill = FLinearColor::FromSRGBColor(FColor(218,203,238));
    Style.Normal = FSlateRoundedBoxBrush(bSelected ? SelectedFill : FLinearColor(.99f,.94f,.91f), 14.f,
        bSelected ? SelectedEdge : Edge, bSelected ? 2.f : 1.f);
    Style.Hovered = FSlateRoundedBoxBrush(FLinearColor(.84f,.73f,.94f),14.f,SelectedEdge,2.f);
    Style.Pressed = FSlateRoundedBoxBrush(FLinearColor(.72f,.60f,.87f),14.f,SelectedEdge,2.f);
    Style.Disabled = FSlateRoundedBoxBrush(FLinearColor(.68f,.63f,.70f),14.f,Edge,1.f);
    Button->SetStyle(Style);
    auto* Caption = CastChecked<UTextBlock>(Card.GetWidgetFromName(TEXT("TXT_Name")));
    Caption->SetFont(ICFrontendLayout::StoryFont(19,true));
    Caption->SetColorAndOpacity(DeskInk);
    Caption->SetJustification(ETextJustify::Center);
}
}

void UICGrowthBookChoice::Choose(){if(auto* UI=DeskUI.Get())UI->SelectBook(BookID);}
void UICGrowthBookChoice::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    // The desk handles arrow keys. Mouse focus must not override the selected book brush.
    SetIsFocusable(false);
}
void UICGrowthBookChoice::BuildLayout(UWidgetTree* T)
{
    auto* B=T->ConstructWidget<UICGrowthBookButton>(UICGrowthBookButton::StaticClass(),TEXT("BTN_Select"));T->RootWidget=B;
    auto* L=ICGrowthDeskLayout::Label(T,TEXT("TXT_Label"),FText::GetEmpty(),20,true);
    auto* Normal = LoadObject<UTexture2D>(nullptr,TEXT(
        "/Game/IsekaiClass/UI/Textures/Watercolor/Growth/T_IC_GrowthBookWash.T_IC_GrowthBookWash"));
    auto* Selected = LoadObject<UTexture2D>(nullptr,TEXT(
        "/Game/IsekaiClass/UI/Textures/Watercolor/Growth/T_IC_GrowthBookWashSelected.T_IC_GrowthBookWashSelected"));
    auto Style = B->GetStyle();
    Style.Normal = FSlateBrush();
    Style.Normal.SetResourceObject(Normal);
    Style.Normal.DrawAs = ESlateBrushDrawType::Image;
    Style.Normal.ImageSize = FVector2D(400., 70.);
    Style.Normal.SetUVRegion(FBox2f(FVector2f(0.f,.15f), FVector2f(1.f,.84f)));
    Style.Hovered = Style.Normal;
    Style.Hovered.SetResourceObject(Selected);
    Style.Pressed = Style.Hovered;
    Style.Pressed.TintColor = FLinearColor(.88f,.81f,.96f);
    Style.Disabled = Style.Normal;
    Style.Disabled.TintColor = FLinearColor(1.f,1.f,1.f,.48f);
    B->SetStyle(Style);
    auto* Slot=CastChecked<UButtonSlot>(B->SetContent(L));
    Slot->SetPadding(FMargin(20,15));
    Slot->SetHorizontalAlignment(HAlign_Fill);
}
UICGrowthDeskWidget::UICGrowthDeskWidget(const FObjectInitializer& I):Super(I){SetIsFocusable(true);}
void UICGrowthDeskWidget::BuildLayout(UWidgetTree* T)
{
    using namespace ICGrowthDeskLayout;
    auto* Root=T->ConstructWidget<UOverlay>();T->RootWidget=Root;
    auto* Shade=T->ConstructWidget<UBorder>();Shade->SetBrushColor(FLinearColor(.034f,.019f,.061f,.56f));
    auto* SS=Root->AddChildToOverlay(Shade);SS->SetHorizontalAlignment(HAlign_Fill);SS->SetVerticalAlignment(VAlign_Fill);
    auto* Fit=T->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);Fit->SetStretchDirection(EStretchDirection::DownOnly);
    auto* Slot=Root->AddChildToOverlay(Fit);Slot->SetHorizontalAlignment(HAlign_Fill);Slot->SetVerticalAlignment(VAlign_Fill);
    Slot->SetPadding(FMargin(30));
    auto* Size=T->ConstructWidget<USizeBox>();Size->SetWidthOverride(1016);Size->SetHeightOverride(660);Fit->SetContent(Size);
    auto* Frame=T->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("GrowthDeskPaper"));
    Frame->SetPadding(FMargin(72,54,68,54));Size->SetContent(Frame);
    Frame->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,TEXT(
        "/Game/IsekaiClass/UI/Textures/Watercolor/Party/T_IC_PartyMenuSheet.T_IC_PartyMenuSheet")));
    auto* Body=T->ConstructWidget<UVerticalBox>();Frame->SetContent(Body);
    DeskAdd(Body,Label(T,TEXT("TXT_DeskTitle"),ICText::Get(TEXT("GrowthDesk_Title")),35,true),9);
    auto* Step=Label(T,TEXT("TXT_DeskStep"),ICText::Get(TEXT("GrowthDesk_SelectTarget")),22,true);
    Step->SetColorAndOpacity(DeskMutedInk);DeskAdd(Body,Step,19);
    auto* Pages=T->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(),TEXT("DeskPages"));
    Body->AddChildToVerticalBox(Pages)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* TargetPage=T->ConstructWidget<UVerticalBox>();Pages->AddChild(TargetPage);
    DeskAdd(TargetPage,Label(T,NAME_None,ICText::Get(TEXT("GrowthDesk_TargetHelp"))),26);
    TargetPage->AddChildToVerticalBox(T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("DeskMembers")))
        ->SetHorizontalAlignment(HAlign_Left);
    auto* BooksPage=T->ConstructWidget<UVerticalBox>();Pages->AddChild(BooksPage);
    auto* Columns=T->ConstructWidget<UHorizontalBox>();BooksPage->AddChildToVerticalBox(Columns)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Scroll=T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("DeskBooks"));
    auto* BookSlot=Columns->AddChildToHorizontalBox(Scroll);BookSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));BookSlot->SetPadding(FMargin(0,0,24,12));
    auto* DetailPaper=T->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("GrowthBookPreview"));
    DetailPaper->SetPadding(FMargin(23,17));
    DetailPaper->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.98f,.93f,.98f,.91f),14.f,FLinearColor(.60f,.50f,.71f),1.f));
    auto* PreviewSlot = Columns->AddChildToHorizontalBox(DetailPaper);
    PreviewSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    PreviewSlot->SetVerticalAlignment(VAlign_Top);
    auto* Detail=T->ConstructWidget<UVerticalBox>();DetailPaper->SetContent(Detail);
    DeskAdd(Detail,Label(T,TEXT("TXT_DeskBook"),ICText::Get(TEXT("GrowthDesk_SelectBook")),23,true),15);
    DeskAdd(Detail,Label(T,TEXT("TXT_DeskPreview"),ICText::Get(TEXT("GrowthDesk_PreviewHelp")),20),0);
    auto* Notice=Label(T,TEXT("TXT_DeskNotice"),FText::GetEmpty(),18,true);
    Notice->SetColorAndOpacity(DeskMutedInk);
    Notice->SetVisibility(ESlateVisibility::Collapsed);
    DeskAdd(Body,Notice,6);
    auto* Footer=T->ConstructWidget<UHorizontalBox>();
    DeskAdd(Body,Footer,0);
    auto* Back=DeskButton(T,TEXT("BTN_DeskBack"),ICText::Get(TEXT("GrowthDesk_ChangeTarget")));
    auto* Apply=DeskButton(T,TEXT("BTN_ApplyBook"),ICText::Get(TEXT("GrowthDesk_Apply")),true);
    Back->SetVisibility(ESlateVisibility::Collapsed);
    Footer->AddChildToHorizontalBox(Back);
    Footer->AddChildToHorizontalBox(T->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Apply->SetVisibility(ESlateVisibility::Collapsed);
    Footer->AddChildToHorizontalBox(Apply)->SetPadding(FMargin(0,0,12,0));
    Footer->AddChildToHorizontalBox(DeskButton(T,TEXT("BTN_CloseDesk"),ICText::Get(TEXT("GrowthDesk_Close"))));
}
void UICGrowthDeskWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_CloseDesk"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::CloseDesk);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_DeskBack"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::BackToTargets);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_ApplyBook"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::ApplySelectedBook);
}
bool UICGrowthDeskWidget::OpenDesk(AICGrowthDesk* Desk)
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!Desk||!Desk->CanAccess(PC)||!PC->GetLocalPlayer())return false;
    auto* UI=PC->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>();if(!UI)return false;
    WorkDesk=Desk;bOpen=true;PC->SetMenu(TEXT("GrowthDesk"));
    if(!UI->OpenScreen(this,false,500)){bOpen=false;WorkDesk=nullptr;PC->SetMenu(TEXT(""));return false;}
    UI->SetMenuContext(PC,this,false);BackToTargets();SetKeyboardFocus();return true;
}
bool UICGrowthDeskWidget::IsOpenFor(const AICGrowthDesk* Desk) const{return bOpen&&WorkDesk==Desk;}
void UICGrowthDeskWidget::SetNotice(FText Value)
{
    auto* Notice = CastChecked<UTextBlock>(GetWidgetFromName(TEXT("TXT_DeskNotice")));
    Notice->SetVisibility(Value.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    Notice->SetText(Value);
}
void UICGrowthDeskWidget::BackToTargets()
{
    SelectedTarget=SelectedBook=NAME_None;SetNotice(FText::GetEmpty());
    auto* C=GetGameInstance()->GetSubsystem<UICCodexSubsystem>();Members=C->GetPartyMembers();
    auto* List=Cast<UHorizontalBox>(GetWidgetFromName(TEXT("DeskMembers")));if(!List)return;List->ClearChildren();
    auto* Type=LoadClass<UICCodexCellWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_CodexCell.WBP_IC_CodexCell_C"));if(!Type)return;
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    TargetIndex=FMath::Clamp(TargetIndex,0,FMath::Max(0,Members.Num()-1));
    for(int32 I=0;I<Members.Num();++I)
    {
        auto* Card=CreateWidget<UICCodexCellWidget>(PC,Type);Card->OnPicked.AddUniqueDynamic(this,&ThisClass::PickTarget);
        Card->Present(I,C->CharacterName(Members[I]),FText::GetEmpty(),C->CharacterPortrait(Members[I]),false,I==TargetIndex,176,218);
        ICGrowthDeskLayout::PaintPortrait(*Card,I==TargetIndex);
        Card->SetIsEnabled(AICGrowthDesk::IsEligibleTarget(PC->GetWorldState()->GetSnapshot(Members[I])));
        List->AddChildToHorizontalBox(Card)->SetPadding(FMargin(8));
    }
    Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("DeskPages")))->SetActiveWidgetIndex(0);
    GetWidgetFromName(TEXT("BTN_DeskBack"))->SetVisibility(ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("BTN_ApplyBook"))->SetVisibility(ESlateVisibility::Collapsed);
    ICGrowthDeskLayout::Text(this,TEXT("TXT_DeskStep"),ICText::Get(TEXT("GrowthDesk_SelectTarget")));
}
void UICGrowthDeskWidget::PickTarget(int32 Index)
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if(!PC||!Members.IsValidIndex(Index)||!AICGrowthDesk::IsEligibleTarget(PC->GetWorldState()->GetSnapshot(Members[Index])))return;
    SelectedTarget=Members[Index];TargetIndex=Index;SelectedBook=NAME_None;SetNotice(FText::GetEmpty());
    Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("DeskPages")))->SetActiveWidgetIndex(1);
    GetWidgetFromName(TEXT("BTN_DeskBack"))->SetVisibility(ESlateVisibility::Visible);
    GetWidgetFromName(TEXT("BTN_ApplyBook"))->SetVisibility(ESlateVisibility::Visible);
    ICGrowthDeskLayout::Text(this,TEXT("TXT_DeskStep"),FText::Format(ICText::Get(TEXT("GrowthDesk_TargetChosen")),GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->CharacterName(SelectedTarget)));
    RefreshBooks();RefreshPreview();SetKeyboardFocus();
}
void UICGrowthDeskWidget::RefreshBooks()
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());auto* Inv=PC?PC->GetInventory():nullptr;if(!Inv)return;
    Books.Reset();for(const auto& Item:Inv->GetSnapshot().Bag.Slots)if(!Item.IsEmpty()&&!Item.bLocked&&AICGrowthDesk::IsGrowthBook(Inv->Find(Item.ItemID)))Books.AddUnique(Item.ItemID);
    Books.Sort([&](FName A,FName B){const auto* X=Inv->Find(A);const auto* Y=Inv->Find(B);return X->GrowthStat!=Y->GrowthStat?X->GrowthStat<Y->GrowthStat:X->GrowthAmount!=Y->GrowthAmount?X->GrowthAmount<Y->GrowthAmount:A.LexicalLess(B);});
    auto* List=Cast<UScrollBox>(GetWidgetFromName(TEXT("DeskBooks")));List->ClearChildren();
    UClass* Type=BookChoiceClass?BookChoiceClass.Get():LoadClass<UICGrowthBookChoice>(nullptr,TEXT("/Game/IsekaiClass/Life/Crafting/WBP_IC_GrowthBookChoice.WBP_IC_GrowthBookChoice_C"));if(!Type)return;
    for(FName ID:Books)
    {
        auto* Choice=CreateWidget<UICGrowthBookChoice>(PC,Type);Choice->BookID=ID;Choice->DeskUI=this;
        Choice->SetCaption(FText::Format(ICText::Get(TEXT("GrowthDesk_BookCount")),AICGrowthDesk::BookName(*Inv->Find(ID)),FText::AsNumber(Inv->CountItem(ID))));
        Choice->OnClicked.AddDynamic(Choice,&UICGrowthBookChoice::Choose);
        Choice->SetSelected(ID==SelectedBook);
        CastChecked<UScrollBoxSlot>(List->AddChild(Choice))->SetPadding(FMargin(0,0,0,8));
    }
    if(!Books.Contains(SelectedBook))SelectedBook=NAME_None;
    if(Books.IsEmpty())SetNotice(ICText::Get(TEXT("GrowthDesk_NoBook")));
}
void UICGrowthDeskWidget::SelectBook(FName ID)
{
    if(SelectedTarget.IsNone()||!Books.Contains(ID))return;SelectedBook=ID;SetNotice(FText::GetEmpty());
    if(auto* List=Cast<UScrollBox>(GetWidgetFromName(TEXT("DeskBooks"))))for(auto* W:List->GetAllChildren())if(auto* Choice=Cast<UICGrowthBookChoice>(W))Choice->SetSelected(Choice->BookID==ID);
    RefreshPreview();SetKeyboardFocus();
}
void UICGrowthDeskWidget::RefreshPreview()
{
    using namespace ICGrowthDeskLayout;
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());auto* Inv=PC?PC->GetInventory():nullptr;if(!Inv)return;
    const auto* Book=Inv->Find(SelectedBook);bool Ready=false;FText PreviewText=ICText::Get(TEXT("GrowthDesk_PreviewHelp"));
    if(AICGrowthDesk::IsGrowthBook(Book))
    {
        FICDefinitionResult Lookup;const auto* Rules=Inv->GetDefinitions()->Find<FICStatSettingsRow>(TEXT("CFG_STAT_001"),Lookup);
        int32 Before=0,After=0;Ready=Rules&&AICGrowthDesk::Preview(PC->GetWorldState()->GetSnapshot(SelectedTarget),*Book,Rules->MainStatCap,Before,After);
        PreviewText=Ready?FText::Format(ICText::Get(TEXT("GrowthDesk_Preview")),AICGrowthDesk::StatName(Book->GrowthStat),FText::AsNumber(Before),FText::AsNumber(After),FText::AsNumber(After-Before)):ICText::Get(TEXT("GrowthDesk_Cap"));
        Ready&=PC->GetItemCooldown(SelectedBook)<=0&&Inv->CountItem(SelectedBook)>0;
    }
    Text(this,TEXT("TXT_DeskBook"),Book?AICGrowthDesk::BookName(*Book):ICText::Get(TEXT("GrowthDesk_SelectBook")));
    Text(this,TEXT("TXT_DeskPreview"),PreviewText);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_ApplyBook"))))B->SetIsEnabled(Ready);
}
void UICGrowthDeskWidget::ApplySelectedBook()
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!WorkDesk||SelectedTarget.IsNone()||SelectedBook.IsNone())return;
    FText Reason;WorkDesk->ApplyBook(PC,SelectedTarget,SelectedBook,Reason);RefreshBooks();RefreshPreview();SetNotice(Reason);
}
void UICGrowthDeskWidget::CloseDesk()
{
    if(!bOpen)return;bOpen=false;
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if(PC&&PC->GetLocalPlayer())if(auto* UI=PC->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>())UI->CloseScreen(this);
    if(PC&&PC->Menu==TEXT("GrowthDesk"))PC->SetMenu(TEXT(""));
    WorkDesk=nullptr;SelectedTarget=SelectedBook=NAME_None;
}
void UICGrowthDeskWidget::NativeTick(const FGeometry& G,float Delta)
{
    Super::NativeTick(G,Delta);if(!bOpen)return;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if(!IsValid(WorkDesk)||!WorkDesk->CanAccess(PC)||PC->Menu!=TEXT("GrowthDesk")){CloseDesk();return;}
    if(!SelectedTarget.IsNone()&&!AICGrowthDesk::IsEligibleTarget(PC->GetWorldState()->GetSnapshot(SelectedTarget))){BackToTargets();SetNotice(ICText::Get(TEXT("GrowthDesk_TargetUnavailable")));}
    if((RefreshAt-=Delta)<=0){RefreshAt=.25f;if(!SelectedTarget.IsNone())RefreshPreview();}
}
FReply UICGrowthDeskWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E)
{
    const auto Key=UICGameUserSettings::MenuKey(E.GetKey());
    if(Key==EKeys::Escape){if(!E.IsRepeat()){if(SelectedTarget.IsNone())CloseDesk();else BackToTargets();}return FReply::Handled();}
    const bool Previous=Key==EKeys::Left||Key==EKeys::Up||Key==EKeys::W||Key==EKeys::A;
    const bool Next=Key==EKeys::Right||Key==EKeys::Down||Key==EKeys::S||Key==EKeys::D;
    if(SelectedTarget.IsNone())
    {
        if(Previous||Next){TargetIndex=FMath::Clamp(TargetIndex+(Next?1:-1),0,FMath::Max(0,Members.Num()-1));BackToTargets();return FReply::Handled();}
        if(Key==EKeys::Enter){if(!E.IsRepeat())PickTarget(TargetIndex);return FReply::Handled();}
    }
    else
    {
        if((Previous||Next)&&!Books.IsEmpty()){SelectBook(Books[FMath::Clamp(Books.IndexOfByKey(SelectedBook)+(Next?1:-1),0,Books.Num()-1)]);return FReply::Handled();}
        if(Key==EKeys::Enter){if(!E.IsRepeat())ApplySelectedBook();return FReply::Handled();}
    }
    return Super::NativeOnPreviewKeyDown(G,E);
}
