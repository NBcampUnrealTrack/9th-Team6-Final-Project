// 주민 목록과 선택한 NPC의 상세 정보를 보여 줍니다.
// 지역이나 검색 조건에 따라 표시 대상을 바꾸고 호감도·정보를 갱신합니다.

#include "UI/Codex/ICNPCDirectoryWidget.h"
#include "UI/Codex/ICNPCDirectorySubsystem.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "UI/Framework/ICText.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "../Framework/ICJournalPresentation.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/WidgetSwitcherSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

#if WITH_EDITOR
#include "WidgetBlueprint.h"
#include "Kismet2/BlueprintEditorUtils.h"
#endif

namespace
{
namespace SkillDiary = ICJournalPresentation;
FName WName(const TCHAR* Prefix, int32 Index) { return FName(*FString::Printf(TEXT("%s%d"), Prefix, Index)); }

UTextBlock* DirectoryLabel(UWidgetTree* Tree, FName Name, FText Text, int32 Size=20)
{
    auto* W=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);
    W->SetText(Text); W->SetFont(ICFrontendLayout::StoryFont(Size,Size>=24)); W->SetColorAndOpacity(SkillDiary::Ink);
    W->SetVisibility(ESlateVisibility::HitTestInvisible); W->SetAutoWrapText(true); return W;
}
void SetText(UUserWidget* Owner,const TCHAR* Name,FText Value)
{ if(auto* Text=Cast<UTextBlock>(Owner->GetWidgetFromName(Name))) Text->SetText(Value); }
void AddDirectoryRow(UVerticalBox* Parent,UWidget* Child,float Gap=8)
{ auto* Slot=Parent->AddChildToVerticalBox(Child); Slot->SetPadding(FMargin(0,0,0,Gap)); Slot->SetHorizontalAlignment(HAlign_Fill); }
void FillDirectoryOverlay(UOverlay* Parent,UWidget* Child)
{ auto* Slot=Parent->AddChildToOverlay(Child); Slot->SetHorizontalAlignment(HAlign_Fill); Slot->SetVerticalAlignment(VAlign_Fill); }
USizeBox* NPCDirectorySizeBox(UWidgetTree* T,UWidget* Child,float Width,float Height)
{ auto* Box=T->ConstructWidget<USizeBox>(); if(Width>0)Box->SetWidthOverride(Width); if(Height>0)Box->SetHeightOverride(Height); Box->SetContent(Child); return Box; }
UButton* DirectoryButton(UWidgetTree* T,FName Name,FText Caption,bool bWithCaption=true)
{
    auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),Name);
    SkillDiary::Style(*B);
    if(bWithCaption)
    {
        auto* Text=DirectoryLabel(T,FName(*(Name.ToString()+TEXT("_Text"))),Caption,18);
        Text->SetJustification(ETextJustify::Center);
        auto* Slot=CastChecked<UButtonSlot>(B->SetContent(Text));Slot->SetPadding(FMargin(8,5));
    }
    return B;
}
void Bind(UUserWidget* W,const TCHAR* Name,const FName Function)
{
    if(auto* Button=Cast<UButton>(W->GetWidgetFromName(Name)))
    {FScriptDelegate D;D.BindUFunction(W,Function);Button->OnClicked.AddUnique(D);}
}
void SetImage(UUserWidget* W,FName Name,UTexture2D* Texture)
{
    if(auto* Image=Cast<UImage>(W->GetWidgetFromName(Name)))
    { if(Texture)Image->SetBrushFromTexture(Texture,true);Image->SetVisibility(Texture?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden); }
}
FText Family(EICWeaponFamily Value)
{
    switch(Value){case EICWeaponFamily::Sword:return ICText::Get(TEXT("WeaponSlot_Sword"));
    case EICWeaponFamily::Bow:return ICText::Get(TEXT("WeaponSlot_Bow"));
    case EICWeaponFamily::Staff:return ICText::Get(TEXT("WeaponSlot_Staff"));
    case EICWeaponFamily::Wand:return ICText::Get(TEXT("WeaponSlot_Wand"));default:return ICText::Get(TEXT("SystemNone"));}
}
}

bool UICNPCDirectoryWidget::BuildLayout(UWidgetTree* T)
{
    if(!T)return false;
    auto* Root=T->ConstructWidget<UOverlay>(); T->RootWidget=Root;
    auto* Canvas=T->ConstructWidget<UCanvasPanel>(); FillDirectoryOverlay(Root,Canvas);
    const auto PlacePage=[Canvas](UWidget* Page,float Left,float Right,FMargin Inset)
    {
        auto* Slot=Canvas->AddChildToCanvas(Page);
        Slot->SetAnchors(FAnchors(Left,0,Right,1)); Slot->SetOffsets(Inset);
    };

    auto* Left=T->ConstructWidget<UOverlay>();
    PlacePage(Left,0,.62f,FMargin(49,30,28,31));
    auto* Browse=T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("BrowsePanel"));
    FillDirectoryOverlay(Left,Browse);
    auto* Title=DirectoryLabel(T,TEXT("SkillsHeading"),ICText::Get(TEXT("PartySkillsLabel")),32);
    Title->SetColorAndOpacity(FLinearColor::White); Title->SetJustification(ETextJustify::Center);
    Title->SetMinDesiredWidth(240);
    auto* TitleSlot=Browse->AddChildToVerticalBox(SkillDiary::Wash(*T,Title,FMargin(30,5),true));
    TitleSlot->SetHorizontalAlignment(HAlign_Center);TitleSlot->SetPadding(FMargin(0,0,0,12));
    auto* RegionRow=T->ConstructWidget<UHorizontalBox>();
    RegionRow->AddChildToHorizontalBox(NPCDirectorySizeBox(T,ICGameplayLayout::CreateGiftPageArrow(T,TEXT("BTN_RegionPrev"),false),44,36));
    auto* Region=T->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(),TEXT("RegionChoice"));
    auto RegionStyle=Region->GetWidgetStyle();
    RegionStyle.ComboButtonStyle.ButtonStyle.Normal=FSlateRoundedBoxBrush(SkillDiary::Cream,12.f,SkillDiary::LavenderEdge,1.f);
    RegionStyle.ComboButtonStyle.ButtonStyle.Hovered=FSlateRoundedBoxBrush(SkillDiary::Lilac,12.f,SkillDiary::Gold,1.f);
    RegionStyle.ComboButtonStyle.ButtonStyle.Pressed=RegionStyle.ComboButtonStyle.ButtonStyle.Hovered;
    RegionStyle.ComboButtonStyle.MenuBorderBrush=FSlateRoundedBoxBrush(SkillDiary::Cream,8.f,SkillDiary::LavenderEdge,1.f);
    Region->SetWidgetStyle(RegionStyle);
    Region->SetContentPadding(FMargin(12,4));
    auto* RegionSlot=RegionRow->AddChildToHorizontalBox(Region);
    RegionSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); RegionSlot->SetPadding(FMargin(8,0));
    RegionRow->AddChildToHorizontalBox(NPCDirectorySizeBox(T,ICGameplayLayout::CreateGiftPageArrow(T,TEXT("BTN_RegionNext"),true),44,36));
    AddDirectoryRow(Browse,RegionRow,12);

    auto* Cards=T->ConstructWidget<UHorizontalBox>();
    Browse->AddChildToVerticalBox(Cards)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    for(int32 Index=0;Index<3;++Index)
    {
        auto* Card=DirectoryButton(T,WName(TEXT("BTN_Card"),Index),FText::GetEmpty(),false);
        auto* Slot=Cards->AddChildToHorizontalBox(Card); Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); Slot->SetPadding(FMargin(4,0));
        auto* Column=T->ConstructWidget<UVerticalBox>();
        auto* Content=CastChecked<UButtonSlot>(Card->SetContent(Column)); Content->SetPadding(FMargin(6)); Content->SetHorizontalAlignment(HAlign_Fill); Content->SetVerticalAlignment(VAlign_Fill);
        auto* Portrait=T->ConstructWidget<UOverlay>(); Column->AddChildToVerticalBox(Portrait)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        auto* Image=T->ConstructWidget<UImage>(UImage::StaticClass(),WName(TEXT("IMG_Card"),Index));
        FillDirectoryOverlay(Portrait,SkillDiary::Fit(*T,Image));
        auto* Unknown=DirectoryLabel(T,WName(TEXT("TXT_CardUnknown"),Index),INVTEXT("?"),48);
        auto* Center=Portrait->AddChildToOverlay(Unknown); Center->SetHorizontalAlignment(HAlign_Center); Center->SetVerticalAlignment(VAlign_Center);
        auto* Name=DirectoryLabel(T,WName(TEXT("TXT_CardName"),Index),FText::GetEmpty(),18);
        Name->SetJustification(ETextJustify::Center); Name->SetAutoWrapText(false); Name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
        AddDirectoryRow(Column,Name,2);
        auto* Job=DirectoryLabel(T,WName(TEXT("TXT_CardJob"),Index),FText::GetEmpty(),14);
        Job->SetJustification(ETextJustify::Center); Job->SetColorAndOpacity(SkillDiary::Secondary); AddDirectoryRow(Column,Job,3);
    }
    auto* Paging=T->ConstructWidget<UHorizontalBox>();
    Paging->AddChildToHorizontalBox(NPCDirectorySizeBox(T,ICGameplayLayout::CreateGiftPageArrow(T,TEXT("BTN_NPCPrev"),false),54,34))->SetPadding(FMargin(48,0,0,0));
    auto* Count=DirectoryLabel(T,TEXT("TXT_Count"),FText::GetEmpty(),17); Count->SetJustification(ETextJustify::Center);
    auto* CountSlot=Paging->AddChildToHorizontalBox(Count); CountSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); CountSlot->SetVerticalAlignment(VAlign_Center);
    Paging->AddChildToHorizontalBox(NPCDirectorySizeBox(T,ICGameplayLayout::CreateGiftPageArrow(T,TEXT("BTN_NPCNext"),true),54,34))->SetPadding(FMargin(0,0,48,0));
    Browse->AddChildToVerticalBox(Paging)->SetPadding(FMargin(0,12,0,0));

    auto* Details=T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("DetailPanel"));
    PlacePage(Details,.62f,1,FMargin(24,28,40,24));
    auto* Identity=T->ConstructWidget<UHorizontalBox>();
    Details->AddChildToVerticalBox(Identity)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Portrait=T->ConstructWidget<UOverlay>(); Identity->AddChildToHorizontalBox(Portrait)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Face=T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Portrait"));
    FillDirectoryOverlay(Portrait,SkillDiary::Fit(*T,Face));
    auto* Unknown=DirectoryLabel(T,TEXT("TXT_PortraitUnknown"),INVTEXT("?"),64);
    auto* Center=Portrait->AddChildToOverlay(Unknown); Center->SetHorizontalAlignment(HAlign_Center); Center->SetVerticalAlignment(VAlign_Center);
    auto* Info=T->ConstructWidget<UVerticalBox>();
    auto* InfoSlot=Identity->AddChildToHorizontalBox(Info); InfoSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); InfoSlot->SetPadding(FMargin(6,0,0,0)); InfoSlot->SetVerticalAlignment(VAlign_Center);
    auto* NameValue=DirectoryLabel(T,TEXT("TXT_Name"),FText::GetEmpty(),27);
    NameValue->SetAutoWrapText(false);NameValue->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);AddDirectoryRow(Info,NameValue,8);
    auto* JobValue=DirectoryLabel(T,TEXT("TXT_Job"),FText::GetEmpty(),16);
    JobValue->SetAutoWrapText(false);JobValue->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);AddDirectoryRow(Info,JobValue,8);
    AddDirectoryRow(Info,DirectoryLabel(T,TEXT("TXT_Affinity"),FText::GetEmpty(),16),3);
    auto* Hearts=T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("AffinityHearts"));
    for(int32 I=0;I<5;++I)
        Hearts->AddChildToHorizontalBox(DirectoryLabel(T,WName(TEXT("TXT_Heart"),I),INVTEXT("♡"),19))->SetPadding(FMargin(1,0));
    AddDirectoryRow(Info,Hearts,4);
    auto* Gauge=T->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),TEXT("AffinityGauge"));
    FProgressBarStyle GaugeStyle;
    GaugeStyle.SetBackgroundImage(FSlateRoundedBoxBrush(FLinearColor(.66f,.57f,.74f,.42f),5));
    GaugeStyle.SetFillImage(FSlateRoundedBoxBrush(FLinearColor::White,5));
    Gauge->SetWidgetStyle(GaugeStyle); Gauge->SetFillColorAndOpacity(FLinearColor(.78f,.27f,.43f));
    AddDirectoryRow(Info,NPCDirectorySizeBox(T,Gauge,0,8),0);

    auto* Skill=DirectoryButton(T,TEXT("BTN_Skill"),FText::GetEmpty(),false);
    auto* SkillRow=T->ConstructWidget<UHorizontalBox>();
    auto* SkillSlot=CastChecked<UButtonSlot>(Skill->SetContent(SkillRow)); SkillSlot->SetPadding(FMargin(10,5)); SkillSlot->SetHorizontalAlignment(HAlign_Fill);
    SkillRow->AddChildToHorizontalBox(NPCDirectorySizeBox(T,SkillDiary::Fit(*T,T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Skill"))),54,54))->SetPadding(FMargin(0,0,9,0));
    auto* SkillLabels=T->ConstructWidget<UVerticalBox>(); auto* SkillLabelSlot=SkillRow->AddChildToHorizontalBox(SkillLabels);
    SkillLabelSlot->SetVerticalAlignment(VAlign_Center); SkillLabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    AddDirectoryRow(SkillLabels,DirectoryLabel(T,TEXT("TXT_Skill"),FText::GetEmpty(),19),3);
    AddDirectoryRow(SkillLabels,DirectoryLabel(T,TEXT("TXT_SkillState"),FText::GetEmpty(),14),0);
    AddDirectoryRow(Details,Skill,8);

    auto* GiftPanel=SkillDiary::Panel(*T,TEXT("GiftsPanel"),FMargin(10,6),FLinearColor(.995f,.947f,.90f,.79f));
    auto* GiftColumn=T->ConstructWidget<UVerticalBox>(); GiftPanel->SetContent(GiftColumn);
    AddDirectoryRow(GiftColumn,DirectoryLabel(T,TEXT("TXT_Gifts"),FText::GetEmpty(),17),5);
    auto* GiftScroll=T->ConstructWidget<UScrollBox>(); GiftScroll->SetOrientation(Orient_Horizontal);
    GiftScroll->AddChild(T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("GiftList")));
    AddDirectoryRow(GiftColumn,GiftScroll,0); AddDirectoryRow(Details,GiftPanel,0);

    auto* Transfer=T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("TransferModal"));
    Transfer->SetVisibility(ESlateVisibility::Collapsed); FillDirectoryOverlay(Left,Transfer);
    auto* TransferTitle=DirectoryLabel(T,NAME_None,ICText::Get(TEXT("JournalSkillSwap")),34); TransferTitle->SetColorAndOpacity(FLinearColor::White); TransferTitle->SetJustification(ETextJustify::Center);
    TransferTitle->SetMinDesiredWidth(240);
    auto* TransferTitleSlot=Transfer->AddChildToVerticalBox(SkillDiary::Wash(*T,TransferTitle,FMargin(30,5),true));
    TransferTitleSlot->SetHorizontalAlignment(HAlign_Center);TransferTitleSlot->SetPadding(FMargin(0,0,0,10));
    auto* Lead=DirectoryLabel(T,TEXT("TXT_TransferLead"),FText::GetEmpty(),19); Lead->SetJustification(ETextJustify::Center); AddDirectoryRow(Transfer,Lead,14);
    auto* Families=T->ConstructWidget<UHorizontalBox>();
    const TCHAR* WeaponArt[]={TEXT("SWORD"),TEXT("BOW"),TEXT("STAFF"),TEXT("WAND")};
    for(int32 I=0;I<4;++I)
    {
        auto* Frame=SkillDiary::Panel(*T,WName(TEXT("SlotFrame"),I),FMargin(6)); auto* Slot=Families->AddChildToHorizontalBox(Frame);
        Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); Slot->SetPadding(FMargin(3,0));
        auto* Contents=T->ConstructWidget<UHorizontalBox>();
        Frame->SetContent(Contents); Frame->SetHorizontalAlignment(HAlign_Center);
        const FString Path=FString::Printf(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Icons/T_IC_WC_EQP_WPN_%s_001.T_IC_WC_EQP_WPN_%s_001"),WeaponArt[I],WeaponArt[I]);
        auto* Icon=T->ConstructWidget<UImage>(); Icon->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,*Path));
        Contents->AddChildToHorizontalBox(NPCDirectorySizeBox(T,SkillDiary::Fit(*T,Icon),25,25))->SetPadding(FMargin(0,0,5,0));
        auto* Label=DirectoryLabel(T,WName(TEXT("TXT_Family"),I),FText::GetEmpty(),16);
        Label->SetJustification(ETextJustify::Center); Contents->AddChildToHorizontalBox(Label)->SetVerticalAlignment(VAlign_Center);
    }
    AddDirectoryRow(Transfer,Families,12);

    auto* Compare=SkillDiary::Panel(*T,TEXT("SkillComparison"),FMargin(12,8));
    auto* CompareRow=T->ConstructWidget<UHorizontalBox>(); Compare->SetContent(CompareRow);
    for(int32 Index=0;Index<2;++Index)
    {
        auto* SkillColumn=T->ConstructWidget<UVerticalBox>(); CompareRow->AddChildToHorizontalBox(SkillColumn)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        const bool bLearned=Index==1;
        auto* Heading=DirectoryLabel(T,NAME_None,ICText::Get(bLearned?TEXT("JournalLearnedSkill"):TEXT("JournalCurrentSkill")),18);
        Heading->SetJustification(ETextJustify::Center); AddDirectoryRow(SkillColumn,SkillDiary::Wash(*T,Heading,FMargin(6,2),false),7);
        auto* Icon=T->ConstructWidget<UImage>(UImage::StaticClass(),bLearned?TEXT("IMG_TransferSkill"):TEXT("IMG_CurrentSkill"));
        auto* IconBase=SkillDiary::Panel(*T,NAME_None,FMargin(5),FLinearColor(.82f,.76f,.93f,.54f)); IconBase->SetContent(SkillDiary::Fit(*T,Icon));
        SkillColumn->AddChildToVerticalBox(NPCDirectorySizeBox(T,IconBase,64,64))->SetHorizontalAlignment(HAlign_Center);
        auto* Name=DirectoryLabel(T,bLearned?TEXT("TXT_TransferSkill"):TEXT("TXT_CurrentSkill"),FText::GetEmpty(),19);
        Name->SetJustification(ETextJustify::Center); SkillColumn->AddChildToVerticalBox(Name)->SetPadding(FMargin(1,6,1,0));
        if(!bLearned)
        {
            auto* Arrow=DirectoryLabel(T,NAME_None,INVTEXT("→"),30); Arrow->SetColorAndOpacity(SkillDiary::Gold);
            auto* ArrowSlot=CompareRow->AddChildToHorizontalBox(Arrow); ArrowSlot->SetVerticalAlignment(VAlign_Center); ArrowSlot->SetPadding(FMargin(8,0));
        }
    }
    Transfer->AddChildToVerticalBox(Compare)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Error=DirectoryLabel(T,TEXT("TXT_TransferError"),FText::GetEmpty(),15); Error->SetColorAndOpacity(FLinearColor(.52f,.09f,.15f)); AddDirectoryRow(Transfer,Error,4);
    auto* Actions=T->ConstructWidget<UHorizontalBox>();
    for(const TCHAR* Name:{TEXT("BTN_Cancel"),TEXT("BTN_Confirm")})
    {
        const bool bConfirm=FCString::Strcmp(Name,TEXT("BTN_Confirm"))==0;
        auto* B=DirectoryButton(T,Name,ICText::Get(bConfirm?TEXT("Menu_Confirm"):TEXT("Save_Cancel")));
        auto* Slot=Actions->AddChildToHorizontalBox(NPCDirectorySizeBox(T,B,0,41)); Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); Slot->SetPadding(FMargin(4,0));
    }
    AddDirectoryRow(Transfer,Actions,0);
    return true;
}

void UICNPCDirectoryWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    Directory=GetGameInstance()?GetGameInstance()->GetSubsystem<UICNPCDirectorySubsystem>():nullptr;
    Bind(this,TEXT("BTN_RegionPrev"),TEXT("PreviousRegion")); Bind(this,TEXT("BTN_RegionNext"),TEXT("NextRegion"));
    Bind(this,TEXT("BTN_NPCPrev"),TEXT("PreviousNPC")); Bind(this,TEXT("BTN_NPCNext"),TEXT("NextNPC"));
    Bind(this,TEXT("BTN_Card0"),TEXT("Card0")); Bind(this,TEXT("BTN_Card1"),TEXT("Card1")); Bind(this,TEXT("BTN_Card2"),TEXT("Card2"));
    Bind(this,TEXT("BTN_Skill"),TEXT("OpenTransfer")); Bind(this,TEXT("BTN_Confirm"),TEXT("ConfirmTransfer")); Bind(this,TEXT("BTN_Cancel"),TEXT("CancelTransfer"));
    if(auto* Choice=Cast<UComboBoxString>(GetWidgetFromName(TEXT("RegionChoice"))))
    {
        Choice->OnGenerateWidgetEvent.BindDynamic(this,&ThisClass::RegionLabel);
        Choice->OnSelectionChanged.AddUniqueDynamic(this,&ThisClass::RegionChanged);
    }
}

void UICNPCDirectoryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if(Directory)Directory->OnChanged.AddUniqueDynamic(this,&ThisClass::Refresh);
    Refresh();
}

void UICNPCDirectoryWidget::NativeDestruct()
{
    if(Directory)Directory->OnChanged.RemoveDynamic(this,&ThisClass::Refresh);
    Super::NativeDestruct();
}

void UICNPCDirectoryWidget::Activate()
{
    bConfirmSelected=true;SetText(this,TEXT("TXT_TransferError"),FText::GetEmpty());
    if(Directory)Directory->Activate();
    Refresh();
}

bool UICNPCDirectoryWidget::IsModalOpen() const
{ return Directory && Directory->IsTransferOpen(); }
bool UICNPCDirectoryWidget::IsRegionChoiceOpen() const
{ const auto* Choice=Cast<UComboBoxString>(GetWidgetFromName(TEXT("RegionChoice")));return Choice&&Choice->IsOpen(); }

void UICNPCDirectoryWidget::Refresh()
{
    if(bRefreshing || !Directory)return;
    TGuardValue<bool> Guard(bRefreshing,true);
    const auto Regions=Directory->GetRegions();
    if(auto* Choice=Cast<UComboBoxString>(GetWidgetFromName(TEXT("RegionChoice"))))
    {
        Choice->ClearOptions();
        for(const auto& R:Regions)Choice->AddOption(R.Name.ToString());
        for(const auto& R:Regions)if(R.ID==Directory->GetRegion()){Choice->SetSelectedOption(R.Name.ToString());break;}
    }
    const int32 Count=Directory->GetNPCCount(), SelectedIndex=Directory->GetSelectedIndex();
    SetText(this,TEXT("TXT_Count"),FText::Format(FText::AsCultureInvariant(TEXT("{0} / {1}")),FText::AsNumber(Count?SelectedIndex+1:0),FText::AsNumber(Count)));
    CardIndices[0]=Count>1?(SelectedIndex+Count-1)%Count:INDEX_NONE;
    CardIndices[1]=Count?SelectedIndex:INDEX_NONE;
    CardIndices[2]=Count>2?(SelectedIndex+1)%Count:INDEX_NONE;
    for(int32 I=0;I<3;++I)
    {
        auto* Card=Cast<UButton>(GetWidgetFromName(WName(TEXT("BTN_Card"),I)));if(!Card)continue;
        const auto Entry=Directory->GetEntry(CardIndices[I]);Card->SetVisibility(Entry.bExists?ESlateVisibility::Visible:ESlateVisibility::Hidden);
        SkillDiary::Style(*Card,I==1);
        SetImage(this,WName(TEXT("IMG_Card"),I),Entry.bDiscovered?Entry.Portrait.Get():nullptr);
        if(auto* Unknown=GetWidgetFromName(WName(TEXT("TXT_CardUnknown"),I)))Unknown->SetVisibility(Entry.bDiscovered?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
        SetText(this,*WName(TEXT("TXT_CardName"),I).ToString(),Entry.Name);
        SetText(this,*WName(TEXT("TXT_CardJob"),I).ToString(),Entry.Job);
    }
    const auto Entry=Directory->GetSelectedEntry();
    SetText(this,TEXT("TXT_Name"),Entry.Name);
    SetImage(this,TEXT("IMG_Portrait"),Entry.bDiscovered?Entry.Portrait.Get():nullptr);
    if(auto* Unknown=GetWidgetFromName(TEXT("TXT_PortraitUnknown")))Unknown->SetVisibility(Entry.bExists&&!Entry.bDiscovered?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    SetText(this,TEXT("TXT_Job"),Entry.bDiscovered?ICText::FormatText(TEXT("SystemNPCJob"),Entry.Job):FText::GetEmpty());
    const float Affinity=FMath::Clamp(float(Entry.Affinity)/FMath::Max(1,Entry.MaximumAffinity),0.f,1.f);
    SetText(this,TEXT("TXT_Affinity"),Entry.bDiscovered?ICText::FormatText(TEXT("JournalAffinity"),FText::AsNumber(Entry.Affinity),FText::AsNumber(Entry.MaximumAffinity)):FText::GetEmpty());
    GetWidgetFromName(TEXT("AffinityHearts"))->SetVisibility(Entry.bDiscovered?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    auto* Gauge=CastChecked<UProgressBar>(GetWidgetFromName(TEXT("AffinityGauge")));
    Gauge->SetVisibility(Entry.bDiscovered?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    Gauge->SetPercent(Affinity);
    for(int32 I=0;I<5;++I)
    {
        auto* Heart=CastChecked<UTextBlock>(GetWidgetFromName(WName(TEXT("TXT_Heart"),I)));
        const bool bFilled=I< FMath::CeilToInt(Affinity*5);
        Heart->SetText(bFilled?INVTEXT("♥"):INVTEXT("♡"));
        Heart->SetColorAndOpacity(bFilled?FLinearColor(.75f,.25f,.40f):FLinearColor(.47f,.38f,.59f));
    }
    SetText(this,TEXT("TXT_Skill"),Entry.bDiscovered?Entry.SkillName:FText::GetEmpty());
    SetText(this,TEXT("TXT_SkillState"),Entry.SkillIcon||Entry.SkillFamily!=EICWeaponFamily::None?
        ICText::Get(Entry.bSkillEquipped?TEXT("JournalSkillEquipped"):Entry.bCanTransfer?TEXT("JournalSkillSwap"):TEXT("JournalSkillNotLearned")):FText::GetEmpty());
    SetImage(this,TEXT("IMG_Skill"),Entry.bDiscovered?Entry.SkillIcon.Get():nullptr);
    RefreshGifts();
    const bool Modal=Directory->IsTransferOpen();
    GetWidgetFromName(TEXT("BrowsePanel"))->SetVisibility(Modal?ESlateVisibility::Collapsed:ESlateVisibility::SelfHitTestInvisible);
    if(auto* Skill=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Skill"))))
    {
        Skill->SetVisibility(!Entry.bDiscovered?ESlateVisibility::Collapsed:Modal?ESlateVisibility::HitTestInvisible:ESlateVisibility::Visible);
        Skill->SetIsEnabled(Entry.bCanTransfer);
        SkillDiary::Style(*Skill,Entry.bCanTransfer&&!Modal);
    }
    if(auto* W=GetWidgetFromName(TEXT("TransferModal")))W->SetVisibility(Modal?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(Modal)
    {
        SetText(this,TEXT("TXT_TransferLead"),ICText::FormatText(TEXT("JournalSkillSwapSummary"),Family(Entry.SkillFamily)));
        SetText(this,TEXT("TXT_TransferSkill"),Entry.SkillName);
        SetImage(this,TEXT("IMG_TransferSkill"),Entry.SkillIcon.Get());
        const auto Slots=Directory->GetSkillSlots();
        for(int32 I=0;I<4;++I)if(Slots.IsValidIndex(I))
        {
            const auto& SkillSlot=Slots[I];
            SetText(this,*WName(TEXT("TXT_Family"),I).ToString(),Family(SkillSlot.Family));
            if(SkillSlot.bMatchesTransfer)
            {
                SetText(this,TEXT("TXT_CurrentSkill"),SkillSlot.CurrentSkill);
                SetImage(this,TEXT("IMG_CurrentSkill"),SkillSlot.CurrentIcon.Get());
            }
            if(auto* Frame=Cast<UBorder>(GetWidgetFromName(WName(TEXT("SlotFrame"),I))))
                Frame->SetBrush(FSlateRoundedBoxBrush(SkillSlot.bMatchesTransfer?SkillDiary::Cream:SkillDiary::Lilac,14.f,SkillSlot.bMatchesTransfer?SkillDiary::Gold:SkillDiary::LavenderEdge,SkillSlot.bMatchesTransfer?2.f:1.f));
        }
        SkillDiary::Style(*CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Confirm"))),bConfirmSelected,true);
        SkillDiary::Style(*CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Cancel"))),!bConfirmSelected);
        CastChecked<UTextBlock>(GetWidgetFromName(TEXT("BTN_Confirm_Text")))->SetColorAndOpacity(FLinearColor::White);
    }
    OnNavigationChanged.Broadcast();
}

#if WITH_EDITOR
bool UICNPCDirectoryWidget::BuildGiftCardLayout(UWidgetTree& Tree)
{
    auto* Column = Tree.ConstructWidget<UVerticalBox>();
    auto* Box = Tree.ConstructWidget<UOverlay>();
    auto* Icon = Tree.ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_GiftIcon"));
    FillDirectoryOverlay(Box, SkillDiary::Fit(Tree, Icon));
    auto* Unknown = DirectoryLabel(&Tree, TEXT("TXT_Unknown"), INVTEXT("?"), 30);
    auto* UnknownSlot = Box->AddChildToOverlay(Unknown);
    UnknownSlot->SetHorizontalAlignment(HAlign_Center);
    UnknownSlot->SetVerticalAlignment(VAlign_Center);
    AddDirectoryRow(Column, NPCDirectorySizeBox(&Tree, Box, 58, 58), 3);
    auto* Caption = DirectoryLabel(&Tree, TEXT("TXT_GiftName"), FText::GetEmpty(), 13);
    Caption->SetJustification(ETextJustify::Center);
    Caption->SetAutoWrapText(false);
    Caption->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    AddDirectoryRow(Column, Caption, 0);
    auto* Card = SkillDiary::Panel(Tree, TEXT("GiftCard"), FMargin(5, 3), SkillDiary::Cream);
    Card->SetContent(Column);
    Tree.RootWidget = NPCDirectorySizeBox(&Tree, Card, 105, 86);
    return true;
}

void UICNPCDirectoryWidget::BuildListLabel(UWidgetTree& Tree, bool bEmptyGiftList)
{
    Tree.RootWidget = DirectoryLabel(&Tree, TEXT("TXT_Label"),
        bEmptyGiftList ? ICText::Get(TEXT("SystemNone")) : FText::GetEmpty(), bEmptyGiftList ? 15 : 18);
}
#endif

void UICNPCDirectoryWidget::RefreshGifts()
{
    auto* List=Cast<UHorizontalBox>(GetWidgetFromName(TEXT("GiftList")));if(!List || !Directory)return;
    List->ClearChildren();const auto Entry=Directory->GetSelectedEntry();
    GetWidgetFromName(TEXT("GiftsPanel"))->SetVisibility(Entry.bDiscovered?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
    if(!Entry.bDiscovered)return;
    SetText(this,TEXT("TXT_Gifts"),ICText::Get(TEXT("JournalFavoriteGifts")));
    for(const auto& Gift:Entry.Gifts)
    {
        auto* Row = ICWidgetTemplates::Create(this, TEXT("WBP_IC_NPCFavoriteGift"));
        if (!Row) continue;
        // 크기와 글자 스타일은 위젯 디자이너에서 편집한다. 도감에서 알아낸 정보만 표시한다.
        auto* Icon = CastChecked<UImage>(Row->GetWidgetFromName(TEXT("IMG_GiftIcon")));
        Icon->SetBrushFromTexture(Gift.Icon, true);
        Icon->GetParent()->SetVisibility(Gift.Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        Row->GetWidgetFromName(TEXT("TXT_Unknown"))->SetVisibility(Gift.Icon
            ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
        auto* Caption = CastChecked<UTextBlock>(Row->GetWidgetFromName(TEXT("TXT_GiftName")));
        Caption->SetText(Gift.Name);
        Caption->SetVisibility(Gift.bDiscovered ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        auto* Card = CastChecked<UBorder>(Row->GetWidgetFromName(TEXT("GiftCard")));
        if (!Gift.bDiscovered)
        {
            FSlateBrush Brush = Card->Background;
            Brush.TintColor = SkillDiary::Lilac;
            Card->SetBrush(Brush);
        }
        List->AddChildToHorizontalBox(Row)->SetPadding(FMargin(0,0,6,0));
    }
    if (Entry.Gifts.IsEmpty())
        if (auto* Empty = ICWidgetTemplates::Text(this, ICText::Get(TEXT("SystemNone")), TEXT("WBP_IC_NPCNoFavorites")))
            List->AddChildToHorizontalBox(Empty);
}

UWidget* UICNPCDirectoryWidget::RegionLabel(FString Value)
{
    return ICWidgetTemplates::Text(this, FText::AsCultureInvariant(MoveTemp(Value)), TEXT("WBP_IC_NPCDirectoryRegion"));
}

void UICNPCDirectoryWidget::RegionChanged(FString Value,ESelectInfo::Type)
{if(bRefreshing||!Directory)return;for(const auto& R:Directory->GetRegions())if(R.Name.ToString()==Value){Directory->SelectRegion(R.ID);break;}}
void UICNPCDirectoryWidget::PreviousRegion(){if(Directory)Directory->MoveRegion(-1);}
void UICNPCDirectoryWidget::NextRegion(){if(Directory)Directory->MoveRegion(1);}
void UICNPCDirectoryWidget::PreviousNPC(){if(Directory)Directory->MoveNPC(-1);}
void UICNPCDirectoryWidget::NextNPC(){if(Directory)Directory->MoveNPC(1);}
void UICNPCDirectoryWidget::SelectCard(int32 Position){if(Directory&&Position>=0&&Position<3&&CardIndices[Position]!=INDEX_NONE)Directory->SelectNPC(CardIndices[Position]);}
void UICNPCDirectoryWidget::Card0(){SelectCard(0);} void UICNPCDirectoryWidget::Card1(){SelectCard(1);} void UICNPCDirectoryWidget::Card2(){SelectCard(2);}
void UICNPCDirectoryWidget::OpenTransfer(){bConfirmSelected=true;SetText(this,TEXT("TXT_TransferError"),FText::GetEmpty());if(Directory)Directory->BeginTransfer();}
void UICNPCDirectoryWidget::ConfirmTransfer()
{
    if(!Directory)return;FText Error;
    if(!Directory->ConfirmTransfer(Error))SetText(this,TEXT("TXT_TransferError"),Error.IsEmpty()?ICText::Get(TEXT("Native_f9318b541d5b")):Error);
}
void UICNPCDirectoryWidget::CancelTransfer(){if(Directory)Directory->CancelTransfer();}

bool UICNPCDirectoryWidget::HandleMenuKey(FKey Key,bool Repeat)
{
    if(!Directory)return false;
    const bool Left=Key==EKeys::A||Key==EKeys::Left||Key==EKeys::Gamepad_DPad_Left;
    const bool Right=Key==EKeys::D||Key==EKeys::Right||Key==EKeys::Gamepad_DPad_Right;
    const bool Accept=Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter||Key==EKeys::SpaceBar||UICGameUserSettings::IsGamepadAcceptKey(Key);
    const bool Back=Key==EKeys::Escape||Key==EKeys::Equals||UICGameUserSettings::IsGamepadBackKey(Key);
    if(IsModalOpen())
    {
        if((Left||Right)&&!Repeat){bConfirmSelected=Right;Refresh();}
        else if(Accept&&!Repeat){if(bConfirmSelected)ConfirmTransfer();else CancelTransfer();}
        else if(Back&&!Repeat)CancelTransfer();
        return true;
    }
    if(Left||Right){Directory->MoveNPC(Right?1:-1);return true;}
    if(Key==EKeys::Q||Key==EKeys::E||Key==EKeys::Gamepad_LeftTrigger||Key==EKeys::Gamepad_RightTrigger)
    {Directory->MoveRegion(Key==EKeys::E||Key==EKeys::Gamepad_RightTrigger?1:-1);return true;}
    if(Accept&&!Repeat){OpenTransfer();return true;}
    return false;
}

bool UICNPCDirectoryWidget::EnsureMenuTab(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);if(!BP||!BP->WidgetTree)return false;
    auto* T=BP->WidgetTree.Get();auto* Tabs=Cast<UHorizontalBox>(T->FindWidget(TEXT("MenuTabs")));
    auto* Pages=Cast<UWidgetSwitcher>(T->FindWidget(TEXT("MenuPages")));
    auto* ExistingTab=T->FindWidget(TEXT("TAB_NPC"));auto* ExistingPage=T->FindWidget(TEXT("NPCContent"));
    if(ExistingTab||ExistingPage)return ExistingTab&&ExistingPage;
    auto* CodexTab=Cast<UButton>(T->FindWidget(TEXT("TAB_Codex")));
    auto* Type=LoadClass<UICNPCDirectoryWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCDirectory.WBP_IC_NPCDirectory_C"));
    if(!Tabs||!Pages||!CodexTab||!Type||Tabs->GetChildrenCount()!=6||Pages->GetChildrenCount()!=6)return false;
    BP->Modify();T->Modify();Tabs->Modify();Pages->Modify();
    auto* Tab=T->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("TAB_NPC"));Tab->SetStyle(CodexTab->GetStyle());
    auto* TabCaption=DirectoryLabel(T,TEXT("TXT_NPCTab"),FText::AsCultureInvariant(TEXT("NPC")),18);
    TabCaption->SetColorAndOpacity(FLinearColor(.93f,.95f,.98f));Tab->SetContent(TabCaption);
    auto* TabSlot=Cast<UHorizontalBoxSlot>(Tabs->InsertChildAt(4,Tab));if(!TabSlot)return false;
    TabSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));TabSlot->SetPadding(FMargin(4,0,0,0));
    auto* Page=T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("Page_NPC"));
    auto* PageSlot=Cast<UWidgetSwitcherSlot>(Pages->InsertChildAt(4,Page));if(!PageSlot)return false;
    PageSlot->SetHorizontalAlignment(HAlign_Fill);PageSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Content=T->ConstructWidget<UICNPCDirectoryWidget>(Type,TEXT("NPCContent"));
    auto* Placement=Page->AddChildToCanvas(Content);Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(0));
    for(auto* W:{static_cast<UWidget*>(Tab),static_cast<UWidget*>(Page),static_cast<UWidget*>(Content)})
    {W->bIsVariable=true;BP->WidgetVariableNameToGuidMap.FindOrAdd(W->GetFName(),FGuid::NewGuid());}
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);return true;
#else
    return false;
#endif
}
