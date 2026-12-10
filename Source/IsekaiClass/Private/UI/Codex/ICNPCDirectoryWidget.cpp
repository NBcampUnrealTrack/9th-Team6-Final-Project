#include "UI/Codex/ICNPCDirectoryWidget.h"
#include "UI/Codex/ICNPCDirectorySubsystem.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "Settings/ICGameUserSettings.h"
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
const FLinearColor DirectoryInk(.10f,.12f,.25f), DirectorySelected(1.f,.75f,.35f), DirectoryDefault(.80f,.81f,.94f);
FName WName(const TCHAR* Prefix, int32 Index) { return FName(*FString::Printf(TEXT("%s%d"), Prefix, Index)); }

UTextBlock* DirectoryLabel(UWidgetTree* Tree, FName Name, FText Text, int32 Size=20)
{
    auto* W=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);
    W->SetText(Text); W->SetFont(ICFrontendLayout::Font(Size,Size>=24)); W->SetColorAndOpacity(DirectoryInk);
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
UButton* DirectoryButton(UWidgetTree* T,FName Name,FText Caption)
{
    auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),Name);
    auto Style=B->GetStyle();
    if(auto* Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorButton.T_IC_WatercolorButton")))
    {
        FSlateBrush Brush; Brush.SetResourceObject(Texture); Brush.DrawAs=ESlateBrushDrawType::Image;
        Style.Normal=Style.Hovered=Style.Pressed=Style.Disabled=Brush;
        Style.Hovered.TintColor=FLinearColor(1.f,.88f,.7f,1.f);
        Style.Pressed.TintColor=FLinearColor(.85f,.77f,.94f,1.f);
        Style.Disabled.TintColor=FLinearColor(.6f,.6f,.6f,.5f);
        B->SetStyle(Style);
    }
    auto* Text=DirectoryLabel(T,FName(*(Name.ToString()+TEXT("_Text"))),Caption,18);
    Text->SetJustification(ETextJustify::Center);
    auto* Slot=CastChecked<UButtonSlot>(B->SetContent(Text)); Slot->SetPadding(FMargin(8));
    return B;
}
UBorder* Paper(UWidgetTree* T,FName Name,FMargin Padding)
{
    auto* B=T->ConstructWidget<UBorder>(UBorder::StaticClass(),Name);
    if(auto* Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorPanel.T_IC_WatercolorPanel")))
    {FSlateBrush Brush;Brush.SetResourceObject(Texture);Brush.DrawAs=ESlateBrushDrawType::Image;B->SetBrush(Brush);B->SetBrushColor(FLinearColor::White);}
    else B->SetBrushColor(FLinearColor(.91f,.89f,.96f));
    B->SetPadding(Padding);return B;
}
void Bind(UUserWidget* W,const TCHAR* Name,const FName Function)
{
    if(auto* Button=Cast<UButton>(W->GetWidgetFromName(Name)))
    {FScriptDelegate D;D.BindUFunction(W,Function);Button->OnClicked.AddUnique(D);}
}
void SetImage(UUserWidget* W,FName Name,UTexture2D* Texture)
{
    if(auto* Image=Cast<UImage>(W->GetWidgetFromName(Name)))
    { if(Texture)Image->SetBrushFromTexture(Texture);Image->SetVisibility(Texture?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden); }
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
    auto* Root=T->ConstructWidget<UOverlay>();T->RootWidget=Root;
    auto* Column=T->ConstructWidget<UVerticalBox>();FillDirectoryOverlay(Root,Column);
    auto* Header=T->ConstructWidget<UHorizontalBox>();
    Header->AddChildToHorizontalBox(NPCDirectorySizeBox(T,DirectoryButton(T,TEXT("BTN_RegionPrev"),FText::AsCultureInvariant(TEXT("‹"))),64,54));
    auto* Region=T->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(),TEXT("RegionChoice"));
    auto* RegionSlot=Header->AddChildToHorizontalBox(Region);RegionSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));RegionSlot->SetPadding(FMargin(10,0));
    Header->AddChildToHorizontalBox(NPCDirectorySizeBox(T,DirectoryButton(T,TEXT("BTN_RegionNext"),FText::AsCultureInvariant(TEXT("›"))),64,54));
    Header->AddChildToHorizontalBox(NPCDirectorySizeBox(T,DirectoryLabel(T,TEXT("TXT_Count"),FText::GetEmpty(),20),110,54))->SetPadding(FMargin(14,10,0,0));
    AddDirectoryRow(Column,Header,12);

    auto* Body=T->ConstructWidget<UHorizontalBox>();Column->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Browse=Paper(T,TEXT("BrowsePanel"),FMargin(36,40));
    auto* BrowseSlot=Body->AddChildToHorizontalBox(Browse);BrowseSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));BrowseSlot->SetPadding(FMargin(0,0,10,0));
    auto* BrowseColumn=T->ConstructWidget<UVerticalBox>();Browse->SetContent(BrowseColumn);
    auto* Cards=T->ConstructWidget<UHorizontalBox>();BrowseColumn->AddChildToVerticalBox(Cards)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    for(int32 I=0;I<3;++I)
    {
        auto* Card=T->ConstructWidget<UButton>(UButton::StaticClass(),WName(TEXT("BTN_Card"),I));
        auto* CardSlot=Cards->AddChildToHorizontalBox(Card);CardSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));CardSlot->SetPadding(FMargin(5));
        auto* Inner=T->ConstructWidget<UVerticalBox>();auto* ButtonSlot=CastChecked<UButtonSlot>(Card->SetContent(Inner));ButtonSlot->SetPadding(FMargin(4));
        auto* Portrait=T->ConstructWidget<UOverlay>();Inner->AddChildToVerticalBox(Portrait)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        FillDirectoryOverlay(Portrait,T->ConstructWidget<UImage>(UImage::StaticClass(),WName(TEXT("IMG_Card"),I)));
        auto* Unknown=DirectoryLabel(T,WName(TEXT("TXT_CardUnknown"),I),FText::AsCultureInvariant(TEXT("?")),52);
        auto* UnknownSlot=Portrait->AddChildToOverlay(Unknown);UnknownSlot->SetHorizontalAlignment(HAlign_Center);UnknownSlot->SetVerticalAlignment(VAlign_Center);
        auto* Name=DirectoryLabel(T,WName(TEXT("TXT_CardName"),I),FText::GetEmpty(),18);Name->SetJustification(ETextJustify::Center);AddDirectoryRow(Inner,Name,0);
    }
    auto* Arrows=T->ConstructWidget<UHorizontalBox>();
    Arrows->AddChildToHorizontalBox(DirectoryButton(T,TEXT("BTN_NPCPrev"),FText::AsCultureInvariant(TEXT("‹"))))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Arrows->AddChildToHorizontalBox(DirectoryButton(T,TEXT("BTN_NPCNext"),FText::AsCultureInvariant(TEXT("›"))))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    AddDirectoryRow(BrowseColumn,Arrows,0);

    auto* Detail=Paper(T,TEXT("DetailPanel"),FMargin(45,40));auto* DetailSlot=Body->AddChildToHorizontalBox(Detail);DetailSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Details=T->ConstructWidget<UVerticalBox>();Detail->SetContent(Details);
    auto* DetailTop=T->ConstructWidget<UHorizontalBox>();
    auto* Portrait=T->ConstructWidget<UOverlay>();FillDirectoryOverlay(Portrait,T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Portrait")));
    auto* Unknown=DirectoryLabel(T,TEXT("TXT_PortraitUnknown"),FText::AsCultureInvariant(TEXT("?")),68);
    auto* UnknownSlot=Portrait->AddChildToOverlay(Unknown);UnknownSlot->SetHorizontalAlignment(HAlign_Center);UnknownSlot->SetVerticalAlignment(VAlign_Center);
    DetailTop->AddChildToHorizontalBox(NPCDirectorySizeBox(T,Portrait,210,230))->SetPadding(FMargin(0,0,18,0));
    auto* Info=T->ConstructWidget<UVerticalBox>();DetailTop->AddChildToHorizontalBox(Info)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    AddDirectoryRow(Info,DirectoryLabel(T,TEXT("TXT_Name"),FText::GetEmpty(),28));AddDirectoryRow(Info,DirectoryLabel(T,TEXT("TXT_Job"),FText::GetEmpty(),19));
    AddDirectoryRow(Info,DirectoryLabel(T,TEXT("TXT_Affinity"),FText::GetEmpty(),19),0);AddDirectoryRow(Details,DetailTop,20);
    auto* Skill=T->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("BTN_Skill"));
    auto* SkillContent=T->ConstructWidget<UHorizontalBox>();auto* SkillButtonSlot=CastChecked<UButtonSlot>(Skill->SetContent(SkillContent));SkillButtonSlot->SetPadding(FMargin(8));
    SkillContent->AddChildToHorizontalBox(NPCDirectorySizeBox(T,T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Skill")),56,56))->SetPadding(FMargin(0,0,12,0));
    SkillContent->AddChildToHorizontalBox(DirectoryLabel(T,TEXT("TXT_Skill"),FText::GetEmpty(),19))->SetVerticalAlignment(VAlign_Center);AddDirectoryRow(Details,Skill,18);
    AddDirectoryRow(Details,DirectoryLabel(T,TEXT("TXT_Gifts"),FText::GetEmpty(),18),8);
    auto* Gifts=T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("GiftList"));AddDirectoryRow(Details,Gifts,0);

    auto* Modal=T->ConstructWidget<UOverlay>(UOverlay::StaticClass(),TEXT("TransferModal"));FillDirectoryOverlay(Root,Modal);Modal->SetVisibility(ESlateVisibility::Collapsed);
    auto* Shade=T->ConstructWidget<UBorder>();Shade->SetBrushColor(FLinearColor(0,0,0,.72f));FillDirectoryOverlay(Modal,Shade);
    auto* Popup=Paper(T,TEXT("TransferPanel"),FMargin(90,65));auto* PopupSize=NPCDirectorySizeBox(T,Popup,900,480);
    auto* PopupSlot=Modal->AddChildToOverlay(PopupSize);PopupSlot->SetHorizontalAlignment(HAlign_Center);PopupSlot->SetVerticalAlignment(VAlign_Center);
    auto* PopupColumn=T->ConstructWidget<UVerticalBox>();Popup->SetContent(PopupColumn);
    auto* TransferHeading=T->ConstructWidget<UHorizontalBox>();
    TransferHeading->AddChildToHorizontalBox(NPCDirectorySizeBox(T,T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_TransferSkill")),56,56))->SetPadding(FMargin(0,0,12,0));
    auto* NewSkill=DirectoryLabel(T,TEXT("TXT_TransferSkill"),FText::GetEmpty(),26);
    TransferHeading->AddChildToHorizontalBox(NewSkill)->SetVerticalAlignment(VAlign_Center);
    AddDirectoryRow(PopupColumn,TransferHeading,15);
    auto* Slots=T->ConstructWidget<UHorizontalBox>();
    for(int32 I=0;I<4;++I)
    {
        auto* Frame=T->ConstructWidget<UBorder>(UBorder::StaticClass(),WName(TEXT("SlotFrame"),I));Frame->SetPadding(FMargin(8));
        auto* FramePlacement=Slots->AddChildToHorizontalBox(Frame);FramePlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));FramePlacement->SetPadding(FMargin(3));
        auto* SlotColumn=T->ConstructWidget<UVerticalBox>();Frame->SetContent(SlotColumn);
        AddDirectoryRow(SlotColumn,DirectoryLabel(T,WName(TEXT("TXT_Family"),I),FText::GetEmpty(),16),5);
        AddDirectoryRow(SlotColumn,NPCDirectorySizeBox(T,T->ConstructWidget<UImage>(UImage::StaticClass(),WName(TEXT("IMG_Slot"),I)),52,52),5);
        AddDirectoryRow(SlotColumn,DirectoryLabel(T,WName(TEXT("TXT_Slot"),I),FText::GetEmpty(),16),0);
    }
    AddDirectoryRow(PopupColumn,Slots,12);
    auto* Error=DirectoryLabel(T,TEXT("TXT_TransferError"),FText::GetEmpty(),16);Error->SetColorAndOpacity(FLinearColor(.6f,.08f,.12f));AddDirectoryRow(PopupColumn,Error,8);
    auto* Actions=T->ConstructWidget<UHorizontalBox>();
    Actions->AddChildToHorizontalBox(DirectoryButton(T,TEXT("BTN_Cancel"),ICText::Get(TEXT("Save_Cancel"))))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Actions->AddChildToHorizontalBox(DirectoryButton(T,TEXT("BTN_Confirm"),ICText::Get(TEXT("Menu_Confirm"))))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));AddDirectoryRow(PopupColumn,Actions,0);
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
        Choice->OnSelectionChanged.AddUniqueDynamic(this,&ThisClass::RegionChanged);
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
        Card->SetBackgroundColor(I==1?DirectorySelected:DirectoryDefault);
        SetImage(this,WName(TEXT("IMG_Card"),I),Entry.bDiscovered?Entry.Portrait.Get():nullptr);
        if(auto* Unknown=GetWidgetFromName(WName(TEXT("TXT_CardUnknown"),I)))Unknown->SetVisibility(Entry.bDiscovered?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
        SetText(this,*WName(TEXT("TXT_CardName"),I).ToString(),Entry.Name);
    }
    const auto Entry=Directory->GetSelectedEntry();
    bSkillReady=Entry.bCanTransfer;
    SetText(this,TEXT("TXT_Name"),Entry.Name);
    SetImage(this,TEXT("IMG_Portrait"),Entry.bDiscovered?Entry.Portrait.Get():nullptr);
    if(auto* Unknown=GetWidgetFromName(TEXT("TXT_PortraitUnknown")))Unknown->SetVisibility(Entry.bExists&&!Entry.bDiscovered?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    SetText(this,TEXT("TXT_Job"),Entry.bDiscovered?ICText::FormatText(TEXT("SystemNPCJob"),Entry.Job):FText::GetEmpty());
    SetText(this,TEXT("TXT_Affinity"),Entry.bDiscovered?FText::Format(FText::AsCultureInvariant(TEXT("♥ {0} / {1}")),FText::AsNumber(Entry.Affinity),FText::AsNumber(Entry.MaximumAffinity)):FText::GetEmpty());
    SetText(this,TEXT("TXT_Skill"),Entry.bDiscovered?ICText::FormatText(TEXT("SystemNPCSkill"),Entry.SkillName):FText::GetEmpty());
    SetImage(this,TEXT("IMG_Skill"),Entry.bDiscovered?Entry.SkillIcon.Get():nullptr);
    if(auto* Skill=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Skill"))))Skill->SetIsEnabled(Entry.bCanTransfer);
    RefreshGifts();
    const bool Modal=Directory->IsTransferOpen();
    if(auto* W=GetWidgetFromName(TEXT("TransferModal")))W->SetVisibility(Modal?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(Modal)
    {
        SetText(this,TEXT("TXT_TransferSkill"),ICText::FormatText(TEXT("SystemNPCSkill"),Entry.SkillName));
        SetImage(this,TEXT("IMG_TransferSkill"),Entry.SkillIcon.Get());
        const auto Slots=Directory->GetSkillSlots();
        for(int32 I=0;I<4;++I)if(Slots.IsValidIndex(I))
        {
            const auto& SkillSlot=Slots[I];
            SetText(this,*WName(TEXT("TXT_Family"),I).ToString(),Family(SkillSlot.Family));
            SetText(this,*WName(TEXT("TXT_Slot"),I).ToString(),SkillSlot.CurrentSkill);
            SetImage(this,WName(TEXT("IMG_Slot"),I),SkillSlot.CurrentIcon.Get());
            if(auto* Frame=Cast<UBorder>(GetWidgetFromName(WName(TEXT("SlotFrame"),I))))Frame->SetBrushColor(SkillSlot.bMatchesTransfer?FLinearColor(1.f,.78f,.38f,.85f):FLinearColor(.70f,.72f,.83f,.55f));
        }
        if(auto* Confirm=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Confirm"))))Confirm->SetBackgroundColor(bConfirmSelected?DirectorySelected:FLinearColor::White);
        if(auto* Cancel=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Cancel"))))Cancel->SetBackgroundColor(!bConfirmSelected?DirectorySelected:FLinearColor::White);
    }
    OnNavigationChanged.Broadcast();
}

void UICNPCDirectoryWidget::RefreshGifts()
{
    auto* List=Cast<UHorizontalBox>(GetWidgetFromName(TEXT("GiftList")));if(!List || !WidgetTree || !Directory)return;
    List->ClearChildren();const auto Entry=Directory->GetSelectedEntry();
    if(!Entry.bDiscovered){SetText(this,TEXT("TXT_Gifts"),FText::GetEmpty());return;}
    TArray<FText> Names;int32 Count=0;
    for(const auto& Gift:Entry.Gifts)
    {
        Names.Add(Gift.Name);Count+=Gift.bDiscovered?1:0;
        auto* Column=WidgetTree->ConstructWidget<UVerticalBox>();
        auto* Box=WidgetTree->ConstructWidget<UOverlay>();
        if(Gift.Icon){auto* Icon=WidgetTree->ConstructWidget<UImage>();Icon->SetBrushFromTexture(Gift.Icon);FillDirectoryOverlay(Box,Icon);}
        else {auto* Unknown=DirectoryLabel(WidgetTree,NAME_None,FText::AsCultureInvariant(TEXT("?")),30);auto* UnknownPlacement=Box->AddChildToOverlay(Unknown);UnknownPlacement->SetHorizontalAlignment(HAlign_Center);UnknownPlacement->SetVerticalAlignment(VAlign_Center);}
        AddDirectoryRow(Column,NPCDirectorySizeBox(WidgetTree,Box,70,70),3);AddDirectoryRow(Column,DirectoryLabel(WidgetTree,NAME_None,Gift.Name,15),0);
        List->AddChildToHorizontalBox(NPCDirectorySizeBox(WidgetTree,Column,100,110))->SetPadding(FMargin(0,0,10,0));
    }
    const FText Joined=Names.IsEmpty()?ICText::Get(TEXT("SystemNone")):FText::Join(FText::AsCultureInvariant(TEXT(", ")),Names);
    SetText(this,TEXT("TXT_Gifts"),ICText::FormatText(TEXT("SystemNPCGifts"),Count,Entry.Gifts.Num(),Joined));
}

void UICNPCDirectoryWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    if(auto* Skill=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Skill")));Skill&&Directory)
    {
        const bool Ready=bSkillReady && !IsModalOpen();
        const double Time=GetWorld()?GetWorld()->GetRealTimeSeconds():0.0;
        const float Pulse=.5f+.5f*FMath::Sin(float(Time*4.0));
        Skill->SetBackgroundColor(Ready?FLinearColor(1.f,.72f+.18f*Pulse,.30f+.2f*Pulse,1.f):FLinearColor::White);
    }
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
