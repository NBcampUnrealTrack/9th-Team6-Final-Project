// 강화 화면에서 대상 장비, 재료와 결과 정보를 보여 줍니다.
// 선택한 항목을 실제 강화 시스템에 요청하고 돌아온 상태를 표시합니다.

#include "UI/Life/ICEnhancementWidget.h"
#include "UI/Life/ICCraftingStationWidget.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "UI/Framework/ICUITheme.h"
#include "Core/Controller/ICPlayerController.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/WidgetSwitcher.h"
#include "Components/TextBlock.h"
#include "Components/ButtonSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/WrapBox.h"
#include "UI/Gameplay/ICQuickSlotsWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/DataTable.h"
namespace ICEnhanceLayout
{
UTextBlock* Label(UWidgetTree* T,FName N,FText Text,int32 Size=18){auto* W=T->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),N);W->SetFont(ICFrontendLayout::StoryFont(Size,Size>=23));W->SetColorAndOpacity(FLinearColor(.058f,.036f,.118f));W->SetText(Text);W->SetAutoWrapText(true);return W;}
void Set(UUserWidget* W,FName N,FText Text){if(auto* T=Cast<UTextBlock>(W->GetWidgetFromName(N)))T->SetText(Text);}
void Add(UVerticalBox* P,UWidget* W,bool Fill=false){auto* S=P->AddChildToVerticalBox(W);S->SetPadding(FMargin(0,0,0,8));if(Fill)S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));}
FText Name(UICInventoryComponent* I,FName ID){const auto* D=I?I->Find(ID):nullptr;return D?D->DisplayName:FText::FromName(ID);}
UButton* Button(UWidgetTree* T,FName N,FText Text){auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),N);ICUITheme::PaintWashButton(*B,N==TEXT("BTN_AttemptEnhance"));CastChecked<UButtonSlot>(B->SetContent(Label(T,NAME_None,Text)))->SetPadding(FMargin(12,8));return B;}
void InventoryGrid(UWidgetTree* T,UVerticalBox* Parent,FName ScrollName,FName GridName)
{
    auto* Scroll=T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),ScrollName);
    auto* Grid=T->ConstructWidget<UWrapBox>(UWrapBox::StaticClass(),GridName);
    Grid->SetInnerSlotPadding({8,8});
    Scroll->AddChild(Grid);
    Add(Parent,Scroll,true);
}
}
void UICEnhancementChoiceButton::Choose(){if(Screen.IsValid()){if(WeaponID.IsValid())Screen->SelectWeapon(WeaponID);else Screen->SelectOre(OreID);}}
void UICEnhancementChoiceButton::BuildLayout(UWidgetTree* T)
{
    using namespace ICEnhanceLayout;
    auto* Size=T->ConstructWidget<USizeBox>();Size->SetWidthOverride(110);Size->SetHeightOverride(104);T->RootWidget=Size;
    auto* Card=T->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("BTN_Select"));Size->SetContent(Card);
    FButtonStyle Style;
    Style.SetNormal(FSlateRoundedBoxBrush(FLinearColor(.97f,.92f,.96f),12.f,FLinearColor(.63f,.52f,.77f),1.f));
    Style.SetHovered(FSlateRoundedBoxBrush(FLinearColor(.87f,.77f,.97f),12.f,FLinearColor(.46f,.33f,.68f),1.f));
    Style.SetPressed(FSlateRoundedBoxBrush(FLinearColor(.76f,.64f,.90f),12.f,FLinearColor(.46f,.33f,.68f),2.f));
    Card->SetStyle(Style);
    auto* Content=T->ConstructWidget<UVerticalBox>();
    auto* Slot=CastChecked<UButtonSlot>(Card->SetContent(Content));Slot->SetHorizontalAlignment(HAlign_Fill);Slot->SetVerticalAlignment(VAlign_Fill);Slot->SetPadding(FMargin(6));
    auto* Art=T->ConstructWidget<UOverlay>();Content->AddChildToVerticalBox(Art)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* IconSize=T->ConstructWidget<USizeBox>();IconSize->SetWidthOverride(54);IconSize->SetHeightOverride(54);
    auto* Icon=T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("EnhanceItemIcon"));IconSize->SetContent(Icon);
    auto* IconSlot=Art->AddChildToOverlay(IconSize);IconSlot->SetHorizontalAlignment(HAlign_Center);IconSlot->SetVerticalAlignment(VAlign_Center);
    auto* Count=Label(T,TEXT("EnhanceItemCount"),FText::GetEmpty(),14);
    auto* CountSlot=Art->AddChildToOverlay(Count);CountSlot->SetHorizontalAlignment(HAlign_Right);CountSlot->SetVerticalAlignment(VAlign_Bottom);
    auto* Caption=Label(T,TEXT("TXT_Label"),FText::GetEmpty(),14);
    Caption->SetAutoWrapText(false);Caption->SetJustification(ETextJustify::Center);Caption->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    Content->AddChildToVerticalBox(Caption);
}

void UICEnhancementChoiceButton::SetItem(UICInventoryComponent* Inventory,FName ItemID,const FText& Caption,int32 Count)
{
    SetCaption(Caption);
    if (auto* Icon=Cast<UImage>(GetWidgetFromName(TEXT("EnhanceItemIcon"))))
        Icon->SetBrushFromTexture(UICQuickSlotsWidget::ResolveHUDIcon(Inventory->Find(ItemID)));
    ICEnhanceLayout::Set(this,TEXT("EnhanceItemCount"),Count>1?FText::AsNumber(Count):FText::GetEmpty());
}

void UICEnhancementWidget::BuildLayout(UWidgetTree* T)
{
    auto* Pages=T->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(),TEXT("EnhancePages"));T->RootWidget=Pages;
    auto* List=T->ConstructWidget<UVerticalBox>();Pages->AddChild(List);ICEnhanceLayout::Add(List,ICEnhanceLayout::Label(T,NAME_None,ICText::Get(TEXT("AtlasEnhancePickBag"))));
    ICEnhanceLayout::InventoryGrid(T,List,TEXT("EnhanceWeapons"),TEXT("EnhanceWeaponGrid"));
    auto* Detail=T->ConstructWidget<UVerticalBox>();Pages->AddChild(Detail);
    ICEnhanceLayout::Add(Detail,ICEnhanceLayout::Label(T,TEXT("EnhanceWeaponName"),FText::GetEmpty(),23));ICEnhanceLayout::Add(Detail,ICEnhanceLayout::Label(T,TEXT("EnhanceOffer"),FText::GetEmpty()));
    ICEnhanceLayout::Add(Detail,ICEnhanceLayout::Label(T,NAME_None,NSLOCTEXT("ICEnhance","PickOre","보유한 광석을 선택하세요. 실패해도 표시된 비용은 소모됩니다."),16));
    ICEnhanceLayout::InventoryGrid(T,Detail,TEXT("EnhanceOres"),TEXT("EnhanceOreGrid"));
    ICEnhanceLayout::Add(Detail,ICEnhanceLayout::Button(T,TEXT("BTN_AttemptEnhance"),NSLOCTEXT("ICEnhance","Attempt","강화")));
    ICEnhanceLayout::Add(Detail,ICEnhanceLayout::Button(T,TEXT("BTN_CancelEnhance"),NSLOCTEXT("ICEnhance","Cancel","취소 · 무기 목록")));
}
void UICEnhancementWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_AttemptEnhance"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::Attempt);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_CancelEnhance"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::Cancel);
}
void UICEnhancementWidget::Activate(){bDetails=false;SelectedWeapon.Invalidate();SelectedOre=NAME_None;RefreshWeapons();CastChecked<UWidgetSwitcher>(GetWidgetFromName(TEXT("EnhancePages")))->SetActiveWidgetIndex(0);}
void UICEnhancementWidget::RefreshWeapons()
{
    using namespace ICEnhanceLayout;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());auto* I=PC?PC->GetInventory():nullptr;if(!I)return;
    Weapons=I->GetEnhancementTargets();auto* Grid=CastChecked<UWrapBox>(GetWidgetFromName(TEXT("EnhanceWeaponGrid")));Grid->ClearChildren();WeaponIndex=FMath::Clamp(WeaponIndex,0,FMath::Max(0,Weapons.Num()-1));
    for(int32 N=0;N<Weapons.Num();++N)
    {
        const auto& W=Weapons[N];auto* B=ICWidgetTemplates::Create<UICEnhancementChoiceButton>(this,TEXT("WBP_IC_EnhancementChoice"));B->WeaponID=W.Item.InstanceID;B->Screen=this;B->OnClicked.AddDynamic(B,&UICEnhancementChoiceButton::Choose);
        B->SetItem(I,W.Item.ItemID,FText::Format(INVTEXT("{0} +{1}"),Name(I,W.Item.ItemID),W.Item.Upgrade),1);
        B->SetSelected(N==WeaponIndex);Grid->AddChildToWrapBox(B);
    }
    if(Weapons.IsEmpty())Grid->AddChildToWrapBox(ICWidgetTemplates::Text(this,NSLOCTEXT("ICEnhance","NoWeapons","강화할 무기가 없습니다.")));
}
void UICEnhancementWidget::SelectWeapon(FGuid ID)
{
    const int32 N=Weapons.IndexOfByPredicate([ID](const auto& W){return W.Item.InstanceID==ID;});if(N==INDEX_NONE)return;
    WeaponIndex=N;SelectedWeapon=ID;SelectedOre=NAME_None;bDetails=true;CastChecked<UWidgetSwitcher>(GetWidgetFromName(TEXT("EnhancePages")))->SetActiveWidgetIndex(1);RefreshDetails();
}
void UICEnhancementWidget::SelectOre(FName ID){if(!Ores.Contains(ID))return;SelectedOre=ID;OreIndex=Ores.IndexOfByKey(ID);RefreshDetails();}
void UICEnhancementWidget::RefreshDetails()
{
    using namespace ICEnhanceLayout;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());auto* I=PC?PC->GetInventory():nullptr;if(!I)return;
    Weapons=I->GetEnhancementTargets();const auto* W=Weapons.FindByPredicate([&](const auto& X){return X.Item.InstanceID==SelectedWeapon;});if(!W){Cancel();return;}
    Set(this,TEXT("EnhanceWeaponName"),FText::Format(NSLOCTEXT("ICEnhance","Selected","{0} +{1}"),Name(I,W->Item.ItemID),W->Item.Upgrade));
    Ores.Reset();auto* Grid=CastChecked<UWrapBox>(GetWidgetFromName(TEXT("EnhanceOreGrid")));Grid->ClearChildren();
    auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Equipment/DT_IC_EnhancementOre.DT_IC_EnhancementOre"));
    if(Table)for(const auto& Row:Table->GetRowNames())if(const auto* R=Table->FindRow<FICEnhancementOreRow>(Row,TEXT("Enhance"),false);R&&I->CountItem(R->ItemID)>0)
    {
        Ores.Add(R->ItemID);auto* B=ICWidgetTemplates::Create<UICEnhancementChoiceButton>(this,TEXT("WBP_IC_EnhancementChoice"));B->OreID=R->ItemID;B->Screen=this;B->OnClicked.AddDynamic(B,&UICEnhancementChoiceButton::Choose);
        B->SetItem(I,R->ItemID,Name(I,R->ItemID),I->CountItem(R->ItemID));B->SetSelected(SelectedOre==R->ItemID);Grid->AddChildToWrapBox(B);
    }
    double P=0;int32 Cost=0,Count=0;FText Reason;const bool Ready=I->GetEnhancementOffer(SelectedWeapon,SelectedOre,P,Cost,Count,Reason);
    Set(this,TEXT("EnhanceOffer"),Reason);
    GetWidgetFromName(TEXT("BTN_AttemptEnhance"))->SetIsEnabled(Ready&&!SelectedOre.IsNone()&&PC->Gold>=Cost);
    if(Ores.IsEmpty())Grid->AddChildToWrapBox(ICWidgetTemplates::Text(this,NSLOCTEXT("ICEnhance","NoOres","가방에 강화용 광석이 없습니다.")));
}
void UICEnhancementWidget::Attempt()
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!bDetails||!PC||PC->Menu!=TEXT("Station")||PC->IsDead()||PC->bInCombat)return;
    bool Success=false;FText Message;
    const bool bStarted=PC->GetInventory()->TryEnhanceWeapon(SelectedWeapon,SelectedOre,Success,Message);
    if (StationScreen.IsValid())
    {
        if (bStarted) { StationScreen->OpenGemcraft(); return; }
        StationScreen->ShowError(Message);
    }
    RefreshDetails();
}
void UICEnhancementWidget::Cancel(){Activate();}
bool UICEnhancementWidget::HandleKey(FKey Key)
{
    if(Key==EKeys::Escape){if(bDetails){Cancel();return true;}return false;}
    if(Key==EKeys::Up||Key==EKeys::W||Key==EKeys::Down||Key==EKeys::S)
    {
        const int32 D=(Key==EKeys::Up||Key==EKeys::W)?-1:1;
        if(!bDetails){WeaponIndex=FMath::Clamp(WeaponIndex+D,0,FMath::Max(0,Weapons.Num()-1));RefreshWeapons();if(auto* S=Cast<UScrollBox>(GetWidgetFromName(TEXT("EnhanceWeapons")));S&&Weapons.IsValidIndex(WeaponIndex))S->ScrollWidgetIntoView(CastChecked<UWrapBox>(GetWidgetFromName(TEXT("EnhanceWeaponGrid")))->GetChildAt(WeaponIndex),true);}
        else if(!Ores.IsEmpty()){OreIndex=SelectedOre.IsNone()?0:FMath::Clamp(OreIndex+D,0,Ores.Num()-1);SelectOre(Ores[OreIndex]);}return true;
    }
    if((Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)||Key==EKeys::SpaceBar){if(bDetails)Attempt();else if(Weapons.IsValidIndex(WeaponIndex))SelectWeapon(Weapons[WeaponIndex].Item.InstanceID);return true;}return false;
}
