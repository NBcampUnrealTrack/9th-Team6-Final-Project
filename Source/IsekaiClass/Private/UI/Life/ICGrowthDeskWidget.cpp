#include "UI/Life/ICGrowthDeskWidget.h"
#include "Life/Crafting/ICGrowthDesk.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "Codex/ICCodexSubsystem.h"
#include "Settings/ICGameUserSettings.h"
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
#include "Components/ScrollBox.h"
#include "Components/WidgetSwitcher.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/ButtonSlot.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"

namespace ICGrowthDeskLayout
{
UTextBlock* Label(UWidgetTree* T,FName Name,FText Text,int32 Size=20)
{
    auto* W=T->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);W->SetText(Text);W->SetFont(ICFrontendLayout::Font(Size));
    W->SetAutoWrapText(true);W->SetColorAndOpacity(FLinearColor(.92f,.91f,.84f));return W;
}
void DeskAdd(UVerticalBox* B,UWidget* W,float Margin=16){B->AddChildToVerticalBox(W)->SetPadding(FMargin(0,0,0,Margin));}
UButton* Button(UWidgetTree* T,FName Name,FText Text)
{
    auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),Name);
    Cast<UButtonSlot>(B->SetContent(Label(T,NAME_None,Text)))->SetPadding(FMargin(18,12));
    B->SetBackgroundColor(FLinearColor(.16f,.29f,.28f));return B;
}
void Text(UUserWidget* UI,FName Name,FText Value){if(auto* T=Cast<UTextBlock>(UI->GetWidgetFromName(Name)))T->SetText(Value);}
}

void UICGrowthBookChoice::Choose(){if(auto* UI=DeskUI.Get())UI->SelectBook(BookID);}
void UICGrowthBookChoice::BuildLayout(UWidgetTree* T)
{
    auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("BTN_Select"));T->RootWidget=B;
    auto* L=ICGrowthDeskLayout::Label(T,TEXT("TXT_Label"),FText::GetEmpty(),20);
    Cast<UButtonSlot>(B->SetContent(L))->SetPadding(FMargin(16,16));B->SetBackgroundColor(FLinearColor(.12f,.2f,.21f));
}
UICGrowthDeskWidget::UICGrowthDeskWidget(const FObjectInitializer& I):Super(I){SetIsFocusable(true);}
void UICGrowthDeskWidget::BuildLayout(UWidgetTree* T)
{
    using namespace ICGrowthDeskLayout;
    auto* Root=T->ConstructWidget<UOverlay>();T->RootWidget=Root;
    auto* Shade=T->ConstructWidget<UBorder>();Shade->SetBrushColor(FLinearColor(0,0,0,.72f));
    auto* SS=Root->AddChildToOverlay(Shade);SS->SetHorizontalAlignment(HAlign_Fill);SS->SetVerticalAlignment(VAlign_Fill);
    auto* Size=T->ConstructWidget<USizeBox>();Size->SetWidthOverride(960);Size->SetHeightOverride(680);
    auto* Slot=Root->AddChildToOverlay(Size);Slot->SetHorizontalAlignment(HAlign_Center);Slot->SetVerticalAlignment(VAlign_Center);
    auto* Frame=T->ConstructWidget<UBorder>();Frame->SetPadding(FMargin(32));Frame->SetBrushColor(FLinearColor(.04f,.065f,.065f,.99f));Size->SetContent(Frame);
    auto* Body=T->ConstructWidget<UVerticalBox>();Frame->SetContent(Body);
    DeskAdd(Body,Label(T,TEXT("TXT_DeskTitle"),ICText::Get(TEXT("GrowthDesk_Title")),30),10);
    DeskAdd(Body,Label(T,TEXT("TXT_DeskStep"),ICText::Get(TEXT("GrowthDesk_SelectTarget")),20),22);
    auto* Pages=T->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(),TEXT("DeskPages"));
    Body->AddChildToVerticalBox(Pages)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* TargetPage=T->ConstructWidget<UVerticalBox>();Pages->AddChild(TargetPage);
    DeskAdd(TargetPage,Label(T,NAME_None,ICText::Get(TEXT("GrowthDesk_TargetHelp"))),26);
    DeskAdd(TargetPage,T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("DeskMembers")));
    auto* BooksPage=T->ConstructWidget<UVerticalBox>();Pages->AddChild(BooksPage);
    auto* Columns=T->ConstructWidget<UHorizontalBox>();BooksPage->AddChildToVerticalBox(Columns)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Scroll=T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("DeskBooks"));Scroll->SetAlwaysShowScrollbar(true);
    auto* BookSlot=Columns->AddChildToHorizontalBox(Scroll);BookSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));BookSlot->SetPadding(FMargin(0,0,24,12));
    auto* Detail=T->ConstructWidget<UVerticalBox>();Columns->AddChildToHorizontalBox(Detail)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* IconSize=T->ConstructWidget<USizeBox>();IconSize->SetWidthOverride(96);IconSize->SetHeightOverride(96);
    auto* Icon=T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_GrowthBook"));IconSize->SetContent(Icon);DeskAdd(Detail,IconSize,20);
    DeskAdd(Detail,Label(T,TEXT("TXT_DeskBook"),ICText::Get(TEXT("GrowthDesk_SelectBook")),24));
    DeskAdd(Detail,Label(T,TEXT("TXT_DeskPreview"),ICText::Get(TEXT("GrowthDesk_PreviewHelp")),22));
    DeskAdd(Detail,Label(T,TEXT("TXT_DeskRule"),ICText::Get(TEXT("GrowthDesk_OneBook")),17));
    DeskAdd(Detail,Button(T,TEXT("BTN_ApplyBook"),ICText::Get(TEXT("GrowthDesk_Apply"))));
    DeskAdd(BooksPage,Button(T,TEXT("BTN_DeskBack"),ICText::Get(TEXT("GrowthDesk_ChangeTarget"))),8);
    DeskAdd(Body,Label(T,TEXT("TXT_DeskNotice"),FText::GetEmpty(),18),8);
    DeskAdd(Body,Label(T,NAME_None,ICText::Get(TEXT("GrowthDesk_Keys")),15),8);
    DeskAdd(Body,Button(T,TEXT("BTN_CloseDesk"),ICText::Get(TEXT("GrowthDesk_Close"))),0);
}
void UICGrowthDeskWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_CloseDesk"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::CloseDesk);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_DeskBack"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::BackToTargets);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_ApplyBook"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::ApplySelectedBook);
    if(auto* I=Cast<UImage>(GetWidgetFromName(TEXT("IMG_GrowthBook"))))I->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/SampleUI/FantasyIconPack/Textures/Scroll_Level_Up.Scroll_Level_Up")));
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
void UICGrowthDeskWidget::SetNotice(FText Value){ICGrowthDeskLayout::Text(this,TEXT("TXT_DeskNotice"),Value);}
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
        Card->Present(I,C->CharacterName(Members[I]),FText::GetEmpty(),C->CharacterPortrait(Members[I]),false,I==TargetIndex,180,220);
        Card->SetIsEnabled(AICGrowthDesk::IsEligibleTarget(PC->GetWorldState()->GetSnapshot(Members[I])));
        List->AddChildToHorizontalBox(Card)->SetPadding(FMargin(8));
    }
    Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("DeskPages")))->SetActiveWidgetIndex(0);
    ICGrowthDeskLayout::Text(this,TEXT("TXT_DeskStep"),ICText::Get(TEXT("GrowthDesk_SelectTarget")));
}
void UICGrowthDeskWidget::PickTarget(int32 Index)
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if(!PC||!Members.IsValidIndex(Index)||!AICGrowthDesk::IsEligibleTarget(PC->GetWorldState()->GetSnapshot(Members[Index])))return;
    SelectedTarget=Members[Index];TargetIndex=Index;SelectedBook=NAME_None;SetNotice(FText::GetEmpty());
    Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("DeskPages")))->SetActiveWidgetIndex(1);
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
        Choice->OnClicked.AddDynamic(Choice,&UICGrowthBookChoice::Choose);Choice->SetSelected(ID==SelectedBook);List->AddChild(Choice);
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
