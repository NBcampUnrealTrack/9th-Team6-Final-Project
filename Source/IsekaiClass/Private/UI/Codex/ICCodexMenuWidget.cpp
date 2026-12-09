#include "UI/Codex/ICCodexMenuWidget.h"
#include "Data/Rows/Life/ICLifeAchievementRow.h"
#include "Data/Rows/NPC/ICGiftPreferenceRow.h"
#include "Data/Rows/Character/ICCharacterRows.h"
#include "Life/Production/ICAtlasAchievementLibrary.h"
#include "Core/Controller/ICPlayerController.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Settings/ICGameUserSettings.h"
#include "Codex/ICCodexSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICLocalization.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "UI/Map/ICAtlasMapView.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"

namespace
{
const FLinearColor CodexGold(.95f,.73f,.35f), CodexButton(.09f,.17f,.13f), CodexSelected(.33f,.29f,.14f);
const TCHAR* AchievementTracks[]={TEXT("채집"),TEXT("채광"),TEXT("벌목"),TEXT("농사"),TEXT("낚시"),TEXT("요리"),
    TEXT("제작"),TEXT("무기"),TEXT("건축"),TEXT("목축"),TEXT("사육"),TEXT("전투")};
const TCHAR* AchievementTabKeys[]={TEXT("SystemTrackGather"),TEXT("SystemTrackMine"),TEXT("SystemTrackLog"),
    TEXT("SystemTrackFarm"),TEXT("SystemTrackFish"),TEXT("SystemTrackCook"),TEXT("SystemTrackCraft"),
    TEXT("SystemTrackWeapon"),TEXT("SystemTrackBuild"),TEXT("SystemTrackRanch"),TEXT("SystemTrackBreed"),TEXT("SystemTrackCombat")};
FText Txt(const TCHAR* Value){return ICLocalization::Localize(FText::FromString(Value));}
FText CellCaption(FText Value,float Width)
{
    Value=ICLocalization::Localize(Value);
    if(Value.IsEmpty()||!FSlateApplication::IsInitialized())return Value;
    const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();const auto Font=ICFrontendLayout::Font(12);
    FString Caption=Value.ToString();if(Measure->Measure(Caption,Font).X<=Width)return Value;
    while(!Caption.IsEmpty()&&Measure->Measure(Caption+TEXT("…"),Font).X>Width)Caption.LeftChopInline(1);
    return FText::FromString(Caption+TEXT("…"));
}
UTextBlock* Label(UWidgetTree* T,FName Name,FText Text,int32 Font=17)
{
    auto* W=T->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);W->SetText(Text);
    W->SetFont(ICFrontendLayout::Font(Font,Font>=24));W->SetColorAndOpacity(FLinearColor(.93f,.95f,.98f));
    W->SetVisibility(ESlateVisibility::HitTestInvisible);return W;
}
void Text(UUserWidget* W,const TCHAR* Name,FText Value)
{if(auto* L=Cast<UTextBlock>(W->GetWidgetFromName(Name)))L->SetText(Value);}
void Row(UVerticalBox* P,UWidget* W,float Gap=8)
{auto* Placement=P->AddChildToVerticalBox(W);Placement->SetPadding(FMargin(0,0,0,Gap));Placement->SetHorizontalAlignment(HAlign_Fill);}
UButton* Button(UWidgetTree* T,FName Name,FText Caption,bool WithCaption=true)
{
    auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),Name);auto Style=B->GetStyle();
    for(auto* Brush:{&Style.Normal,&Style.Hovered,&Style.Pressed})
    {Brush->DrawAs=ESlateBrushDrawType::Box;Brush->Margin=FMargin(0);Brush->TintColor=FLinearColor::White;}
    B->SetStyle(Style);B->SetBackgroundColor(CodexButton);
    if(WithCaption){auto* L=Label(T,FName(*(Name.ToString()+TEXT("_Text"))),Caption);L->SetJustification(ETextJustify::Center);CastChecked<UButtonSlot>(B->SetContent(L))->SetPadding(FMargin(10));}
    return B;
}
void Fill(UOverlay* P,UWidget* W)
{auto* Placement=P->AddChildToOverlay(W);Placement->SetHorizontalAlignment(HAlign_Fill);Placement->SetVerticalAlignment(VAlign_Fill);}
UVerticalBox* Modal(UWidgetTree* T,float Width)
{
    auto* Root=T->ConstructWidget<UOverlay>();T->RootWidget=Root;
    auto* Shade=T->ConstructWidget<UBorder>();Shade->SetBrushColor(FLinearColor(0,0,0,.88f));Fill(Root,Shade);
    auto* Frame=T->ConstructWidget<UBorder>();Frame->SetBrushColor(FLinearColor(.055f,.08f,.12f));Frame->SetPadding(FMargin(22));
    auto* S=T->ConstructWidget<USizeBox>();S->SetWidthOverride(Width);S->SetContent(Frame);
    auto* Placement=Root->AddChildToOverlay(S);Placement->SetHorizontalAlignment(HAlign_Center);Placement->SetVerticalAlignment(VAlign_Center);
    auto* Column=T->ConstructWidget<UVerticalBox>();Frame->SetContent(Column);return Column;
}
UClass* WClass(const TCHAR* Name,UClass* Fallback)
{auto* C=LoadClass<UUserWidget>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/UI/Widget/%s.%s_C"),Name,Name));return C;}
bool Up(FKey K){return K==EKeys::W||K==EKeys::Up||K==EKeys::Gamepad_DPad_Up;}
bool Down(FKey K){return K==EKeys::S||K==EKeys::Down||K==EKeys::Gamepad_DPad_Down;}
bool Left(FKey K){return K==EKeys::A||K==EKeys::Left||K==EKeys::Gamepad_DPad_Left;}
bool Right(FKey K){return K==EKeys::D||K==EKeys::Right||K==EKeys::Gamepad_DPad_Right;}
bool Accept(FKey K){return (K==EKeys::G||K==EKeys::F||K==EKeys::Enter)||K==EKeys::SpaceBar||UICGameUserSettings::IsGamepadAcceptKey(K);}
bool BackKey(FKey K){return K==EKeys::Escape||K==EKeys::Equals||UICGameUserSettings::IsGamepadBackKey(K);}
const TCHAR* Categories[]={TEXT("스킬"),TEXT("펫"),TEXT("생산물"),TEXT("아이템 제작법"),TEXT("NPC"),TEXT("요리 제작법"),TEXT("보물상자"),TEXT("세계지도"),TEXT("업적")};
const UDataTable* AchievementTable()
{
    return LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_LifeAchievement.DT_IC_LifeAchievement"));
}

const FICLifeAchievementRow* Achievement(FName ID)
{
    const auto* Table = AchievementTable();
    return Table ? Table->FindRow<FICLifeAchievementRow>(ID,TEXT("Life achievement"),false) : nullptr;
}

FName AchievementClaimKey(FName ID)
{
    return FName(*(TEXT("Achievement.") + ID.ToString()));
}

FIntPoint AchievementProgress(const FICLifeAchievementRow& Row,const FICWorldState& State)
{
    if(!Row.ConditionJSON.IsEmpty())return UICAtlasAchievementLibrary::Progress(Row,State);
    int32 Current=0;
    if (!Row.Track.IsNone() && Row.TargetActions > 0)
    {
        const FName Key(*(TEXT("Life.Actions.") + Row.Track.ToString()));
        Current = FMath::Min(Row.TargetActions,State.ProgressionStages.FindRef(Key));
    }
    for (FName ID:Row.NeededItems) Current += State.Codex.AcquiredItemIDs.Contains(ID) ? 1 : 0;
    for (FName ID:Row.NeededRecipes) Current += State.UnlockedRecipeIDs.Contains(ID) ? 1 : 0;
    return FIntPoint(Current,Row.TargetActions+Row.NeededItems.Num()+Row.NeededRecipes.Num());
}
const TCHAR* Products[]={TEXT("채집"),TEXT("농사"),TEXT("낚시"),TEXT("채광"),TEXT("목축")};

FText TreasureProgress(const FICWorldState& State, FName RegionID, const TArray<FName>& IDs)
{
    int32 Count = 0;
    for (FName ID : IDs) Count += State.Codex.OpenedTreasureIDs.Contains(ID);
    const FText Found = FText::AsNumber(Count);
    return FText::Format(NSLOCTEXT("ICTreasure", "Progress", "{0}/{1}"), Found, FText::AsNumber(IDs.Num()));
}
}

bool UICCodexCellWidget::BuildLayout(UWidgetTree* T)
{
    auto* S=T->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("CellSize"));T->RootWidget=S;S->SetClipping(EWidgetClipping::ClipToBounds);
    auto* B=Button(T,TEXT("BTN_Cell"),FText::GetEmpty(),false);S->SetContent(B);
    auto* Column=T->ConstructWidget<UVerticalBox>();auto* Placement=CastChecked<UButtonSlot>(B->SetContent(Column));Placement->SetPadding(FMargin(4));Placement->SetHorizontalAlignment(HAlign_Fill);Placement->SetVerticalAlignment(VAlign_Fill);
    auto* IconBox=T->ConstructWidget<UOverlay>();Column->AddChildToVerticalBox(IconBox)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Icon=T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Icon"));Fill(IconBox,Icon);Icon->SetVisibility(ESlateVisibility::Hidden);
    auto* Unknown=Label(T,TEXT("TXT_Unknown"),Txt(TEXT("?")),30);auto* Center=IconBox->AddChildToOverlay(Unknown);Center->SetHorizontalAlignment(HAlign_Center);Center->SetVerticalAlignment(VAlign_Center);
    auto* Name=Label(T,TEXT("TXT_Name"),FText::GetEmpty(),12);Name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    auto* NameBounds=T->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("NameBounds"));NameBounds->SetContent(Name);NameBounds->SetClipping(EWidgetClipping::ClipToBounds);Row(Column,NameBounds,1);
    auto* Progress=Label(T,TEXT("TXT_Progress"),FText::GetEmpty(),12);Progress->SetJustification(ETextJustify::Center);Progress->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    auto* ProgressBounds=T->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("ProgressBounds"));ProgressBounds->SetContent(Progress);ProgressBounds->SetClipping(EWidgetClipping::ClipToBounds);Row(Column,ProgressBounds,0);return true;
}
void UICCodexCellWidget::NativeOnInitialized()
{Super::NativeOnInitialized();CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Cell")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Pick);}
void UICCodexCellWidget::Present(int32 Index,FText Name,FText Progress,UTexture2D* Icon,bool Unknown,bool Selected,float Width,float Height,int32 RewardState,bool bAchievement)
{
    CellIndex=Index;bUnknown=Unknown;auto* S=CastChecked<USizeBox>(GetWidgetFromName(TEXT("CellSize")));S->SetWidthOverride(Width);S->SetHeightOverride(Height);
    Text(this,TEXT("TXT_Name"),Unknown?FText::GetEmpty():CellCaption(Name,Width-20));Text(this,TEXT("TXT_Progress"),CellCaption(Progress,Width-20));
    auto* NameBounds=CastChecked<USizeBox>(GetWidgetFromName(TEXT("NameBounds")));NameBounds->SetWidthOverride(Width-20);NameBounds->SetVisibility(Unknown||Name.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
    auto* ProgressBounds=CastChecked<USizeBox>(GetWidgetFromName(TEXT("ProgressBounds")));ProgressBounds->SetWidthOverride(Width-20);ProgressBounds->SetVisibility(Progress.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
    GetWidgetFromName(TEXT("TXT_Unknown"))->SetVisibility(Unknown?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    auto* Image=CastChecked<UImage>(GetWidgetFromName(TEXT("IMG_Icon")));Image->SetBrushFromTexture(Unknown?nullptr:Icon);Image->SetVisibility(!Unknown&&Icon?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
    auto* Cell=CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Cell")));
    auto Style=Cell->GetStyle();
    const FLinearColor Outline=Selected||RewardState==1?CodexGold:bAchievement?FLinearColor(.65f,.64f,.77f):FLinearColor(.16f,.28f,.21f);
    const FLinearColor FillColor=bAchievement?(RewardState==1?FLinearColor(.98f,.90f,.75f):RewardState==2?FLinearColor(.76f,.84f,.79f):FLinearColor(.90f,.88f,.92f)):
        RewardState==1?FLinearColor(.31f,.23f,.08f):RewardState==2?FLinearColor(.10f,.23f,.15f):Selected?FLinearColor(.19f,.17f,.075f):FLinearColor(.045f,.095f,.067f);
    Style.Normal=FSlateRoundedBoxBrush(FillColor,7.f,Outline,1.f);
    Style.Hovered=FSlateRoundedBoxBrush(bAchievement?FLinearColor(.99f,.94f,.85f):FLinearColor(.083f,.16f,.11f),7.f,CodexGold,1.f);
    Style.Pressed=FSlateRoundedBoxBrush(bAchievement?FLinearColor(.94f,.87f,.75f):FLinearColor(.15f,.14f,.075f),7.f,CodexGold,1.f);
    for(const TCHAR* LabelName:{TEXT("TXT_Name"),TEXT("TXT_Progress"),TEXT("TXT_Unknown")})
        if(auto* Caption=Cast<UTextBlock>(GetWidgetFromName(LabelName)))
        {Caption->SetColorAndOpacity(bAchievement?FLinearColor(.16f,.20f,.35f):FLinearColor(.93f,.95f,.98f));Caption->SetFont(ICFrontendLayout::Font(bAchievement?15:FCString::Strcmp(LabelName,TEXT("TXT_Unknown"))==0?30:12));}
    Cell->SetStyle(Style);
    Cell->SetBackgroundColor(FLinearColor::White);
}
void UICCodexCellWidget::Pick(){OnPicked.Broadcast(CellIndex);}

bool UICCodexPopupWidget::BuildLayout(UWidgetTree* T)
{
    auto* Column=Modal(T,590);auto* Header=T->ConstructWidget<UHorizontalBox>();Row(Column,Header,14);
    auto* Image=T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Icon"));auto* S=T->ConstructWidget<USizeBox>();S->SetWidthOverride(74);S->SetHeightOverride(74);S->SetContent(Image);Header->AddChildToHorizontalBox(S)->SetPadding(FMargin(0,0,16,0));
    auto* Name=Label(T,TEXT("TXT_Title"),FText::GetEmpty(),25);Name->SetAutoWrapText(true);auto* TitlePlacement=Header->AddChildToHorizontalBox(Name);TitlePlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));TitlePlacement->SetVerticalAlignment(VAlign_Center);
    auto* Scroll=T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("DescriptionScroll"));auto* Limit=T->ConstructWidget<USizeBox>();Limit->SetMaxDesiredHeight(205);Limit->SetContent(Scroll);Row(Column,Limit,16);
    auto* Description=Label(T,TEXT("TXT_Description"),FText::GetEmpty());Description->SetAutoWrapText(true);Scroll->AddChild(Description);
    auto* SkillRow=T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("NPCSkillRow"));
    auto* SkillFrame=T->ConstructWidget<USizeBox>();SkillFrame->SetWidthOverride(40);SkillFrame->SetHeightOverride(40);
    SkillFrame->SetContent(T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_NPCSkill")));
    SkillRow->AddChildToHorizontalBox(SkillFrame)->SetPadding(FMargin(0,0,10,0));
    SkillRow->AddChildToHorizontalBox(Label(T,TEXT("TXT_NPCSkill"),FText::GetEmpty(),17))->SetVerticalAlignment(VAlign_Center);
    SkillRow->SetVisibility(ESlateVisibility::Collapsed);Row(Column,SkillRow,12);
    auto* Actions=T->ConstructWidget<UHorizontalBox>();Row(Column,Actions,0);
    for(const TCHAR* NameKey:{TEXT("BTN_Primary"),TEXT("BTN_Back")}){auto* Placement=Actions->AddChildToHorizontalBox(Button(T,NameKey,FText::GetEmpty()));Placement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Placement->SetPadding(FMargin(4,0));}return true;
}
void UICCodexPopupWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Primary")))->OnClicked.AddUniqueDynamic(this,&ThisClass::PrimaryAction);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Back")))->OnClicked.AddUniqueDynamic(this,&ThisClass::BackAction);
}
void UICCodexPopupWidget::Present(FText Title,FText Description,UTexture2D* Icon,FText Primary,FText Back,bool HasPrimary,bool HasBack,int32 DefaultChoice)
{
    Text(this,TEXT("TXT_Title"),Title);Text(this,TEXT("TXT_Description"),Description);Text(this,TEXT("BTN_Primary_Text"),Primary);Text(this,TEXT("BTN_Back_Text"),Back);
    PresentNPCSkill(FText::GetEmpty(),nullptr);
    auto* Image=CastChecked<UImage>(GetWidgetFromName(TEXT("IMG_Icon")));Image->SetBrushFromTexture(Icon);Image->GetParent()->SetVisibility(Icon?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("BTN_Primary"))->SetVisibility(HasPrimary?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("BTN_Back"))->SetVisibility(HasBack?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    Choice=HasPrimary?(HasBack?DefaultChoice:0):1;RefreshChoice();CastChecked<UScrollBox>(GetWidgetFromName(TEXT("DescriptionScroll")))->SetScrollOffset(0);
}
void UICCodexPopupWidget::PresentNPCSkill(FText Name,UTexture2D* Icon)
{
    if(auto* Row=GetWidgetFromName(TEXT("NPCSkillRow")))
    {
        Row->SetVisibility(Name.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
        Text(this,TEXT("TXT_NPCSkill"),Name);
        auto* Image=CastChecked<UImage>(GetWidgetFromName(TEXT("IMG_NPCSkill")));
        Image->SetBrushFromTexture(Icon);
        Image->GetParent()->SetVisibility(Icon?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    }
}
void UICCodexPopupWidget::RefreshChoice()
{for(int32 I=0;I<2;++I)CastChecked<UButton>(GetWidgetFromName(I==0?TEXT("BTN_Primary"):TEXT("BTN_Back")))->SetBackgroundColor(I==Choice?FLinearColor(.51f,.39f,.17f):CodexButton);}
bool UICCodexPopupWidget::HandleKey(FKey K,bool Repeat)
{
    if(BackKey(K)){if(!Repeat){if(GetWidgetFromName(TEXT("BTN_Back"))->IsVisible())BackAction();else PrimaryAction();}return true;}
    if(Left(K)||Right(K)){if(GetWidgetFromName(TEXT("BTN_Primary"))->IsVisible()&&GetWidgetFromName(TEXT("BTN_Back"))->IsVisible())Choice=1-Choice;RefreshChoice();return true;}
    if(Up(K)||Down(K)){auto* Scroll=CastChecked<UScrollBox>(GetWidgetFromName(TEXT("DescriptionScroll")));Scroll->SetScrollOffset(FMath::Clamp(Scroll->GetScrollOffset()+(Down(K)?60:-60),0.f,Scroll->GetScrollOffsetOfEnd()));return true;}
    if(Accept(K)){if(!Repeat){if(Choice==0)PrimaryAction();else BackAction();}return true;}return false;
}
void UICCodexPopupWidget::PrimaryAction(){OnPrimary.Broadcast();}
void UICCodexPopupWidget::BackAction(){OnBack.Broadcast();}

bool UICCodexTargetsWidget::BuildLayout(UWidgetTree* T)
{
    auto* Column=Modal(T,540);Row(Column,Label(T,TEXT("TargetsTitle"),Txt(TEXT("펫을 설정할 캐릭터")),24),16);
    Row(Column,T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("MemberCards")),16);
    Row(Column,Button(T,TEXT("BTN_Back"),Txt(TEXT("뒤로가기"))),0);return true;
}
void UICCodexTargetsWidget::NativeOnInitialized()
{Super::NativeOnInitialized();CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Back")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Back);}
void UICCodexTargetsWidget::Present(UICCodexSubsystem* C)
{
    Members=C?C->GetPartyMembers():TArray<FName>();SelectedIndex=FMath::Clamp(SelectedIndex,0,Members.Num());
    auto* List=CastChecked<UHorizontalBox>(GetWidgetFromName(TEXT("MemberCards")));
    if(List->GetChildrenCount()!=Members.Num()){List->ClearChildren();for(int32 I=0;I<Members.Num();++I){auto* W=WidgetTree->ConstructWidget<UICCodexCellWidget>(WClass(TEXT("WBP_IC_CodexCell"),UICCodexCellWidget::StaticClass()));W->OnPicked.AddUniqueDynamic(this,&ThisClass::Pick);List->AddChildToHorizontalBox(W)->SetPadding(FMargin(4));}}
    for(int32 I=0;I<Members.Num();++I)CastChecked<UICCodexCellWidget>(List->GetChildAt(I))->Present(I,C->CharacterName(Members[I]),FText::GetEmpty(),C->CharacterPortrait(Members[I]),false,I==SelectedIndex,105,130);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Back")))->SetBackgroundColor(SelectedIndex==Members.Num()?FLinearColor(.51f,.39f,.17f):CodexButton);
}
bool UICCodexTargetsWidget::HandleKey(FKey K,bool Repeat)
{
    if(BackKey(K)){if(!Repeat)Back();return true;}
    if(Up(K)||Down(K)||Left(K)||Right(K)){SelectedIndex=FMath::Clamp(SelectedIndex+((Down(K)||Right(K))?1:-1),0,Members.Num());Present(GetGameInstance()->GetSubsystem<UICCodexSubsystem>());return true;}
    if(Accept(K)){if(!Repeat){if(Members.IsValidIndex(SelectedIndex))Pick(SelectedIndex);else Back();}return true;}return false;
}
void UICCodexTargetsWidget::Pick(int32 Index){if(Members.IsValidIndex(Index)){SelectedIndex=Index;OnPicked.Broadcast(Index);}}
void UICCodexTargetsWidget::Back(){OnBack.Broadcast();}

bool UICCodexMenuWidget::BuildLayout(UWidgetTree* T)
{
    auto* Root=T->ConstructWidget<UOverlay>();T->RootWidget=Root;
    auto* Backdrop=T->ConstructWidget<UBorder>();
    Backdrop->SetBrushColor(FLinearColor(.028f,.056f,.039f));
    Fill(Root,Backdrop);
    auto* AchievementBackdrop=T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("AchievementWatercolorBackdrop"));
    if(auto* Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorAchievements.T_IC_WatercolorAchievements")))AchievementBackdrop->SetBrushFromTexture(Texture);
    AchievementBackdrop->SetVisibility(ESlateVisibility::Collapsed);Fill(Root,AchievementBackdrop);
    auto* Body=T->ConstructWidget<UHorizontalBox>();Fill(Root,Body);
    auto* Column=T->ConstructWidget<UVerticalBox>();
    auto* ContentPlacement=Body->AddChildToHorizontalBox(Column);
    ContentPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    ContentPlacement->SetPadding(FMargin(18,14,14,12));
    auto* Heading=Label(T,TEXT("TXT_Heading"),Txt(TEXT("도감")),26);
    Heading->SetColorAndOpacity(CodexGold);
    Row(Column,Heading,10);
    Row(Column,Label(T,TEXT("TXT_Home"),Txt(TEXT("오른쪽에서 분류를 선택하세요."))),0);
    auto* Equipment=T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("EquippedSkills"));Row(Column,Equipment,8);
    for(int32 I=0;I<4;++I){auto* W=T->ConstructWidget<UICCodexCellWidget>(WClass(TEXT("WBP_IC_CodexCell"),UICCodexCellWidget::StaticClass()),FName(*FString::Printf(TEXT("Equipped%d"),I)));Equipment->AddChildToHorizontalBox(W)->SetPadding(FMargin(2));}
    auto* Tabs=T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("SubTabs"));Row(Column,Tabs,10);
    for(int32 I=0;I<UE_ARRAY_COUNT(Products)+1;++I){auto* Placement=Tabs->AddChildToHorizontalBox(Button(T,FName(*FString::Printf(TEXT("BTN_Tab%d"),I)),FText::GetEmpty()));Placement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Placement->SetPadding(FMargin(2,0));}
    auto* AchievementTabs=T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("AchievementTabs"));
    AchievementTabs->SetVisibility(ESlateVisibility::Collapsed);Row(Column,AchievementTabs,10);
    for(int32 TrackRow=0;TrackRow<2;++TrackRow)
    {
        auto* TrackButtons=T->ConstructWidget<UHorizontalBox>();Row(AchievementTabs,TrackButtons,4);
        for(int32 ColumnIndex=0;ColumnIndex<6;++ColumnIndex)
        {
            const int32 Index=TrackRow*6+ColumnIndex;
            auto* Placement=TrackButtons->AddChildToHorizontalBox(Button(T,FName(*FString::Printf(TEXT("BTN_Achievement%d"),Index)),ICText::Get(AchievementTabKeys[Index])));
            Placement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Placement->SetPadding(FMargin(2,0));
        }
    }
    auto* Families=T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("SkillFamilies"));Row(Column,Families,4);
    for(const TCHAR* Name:{TEXT("검"),TEXT("활"),TEXT("지팡이"),TEXT("완드")}){auto* L=Label(T,NAME_None,Txt(Name),14);L->SetJustification(ETextJustify::Center);Families->AddChildToHorizontalBox(L)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));}
    Row(Column,Label(T,TEXT("TXT_Empty"),Txt(TEXT("등록된 항목이 없습니다."))),0);
    auto* Scroll=T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("GridScroll"));Column->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Grid=T->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(),TEXT("CellsGrid"));Grid->SetSlotPadding(FMargin(3));Scroll->AddChild(Grid);
    Row(Column,Label(T,TEXT("AtlasCaption"),ICText::Get(TEXT("AtlasCodexMapPrompt")),16),6);
    auto* TreasureLink=Button(T,TEXT("BTN_AtlasTreasure"),FText::GetEmpty());
    TreasureLink->SetVisibility(ESlateVisibility::Collapsed);
    Row(Column,TreasureLink,6);
    auto* AtlasHost=T->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("AtlasHost"));
    AtlasHost->SetClipping(EWidgetClipping::ClipToBoundsAlways);
    Column->AddChildToVerticalBox(AtlasHost)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* CategoriesColumn=T->ConstructWidget<UVerticalBox>();auto* RightSize=T->ConstructWidget<USizeBox>();RightSize->SetWidthOverride(154);
    auto* CategoryScroll=T->ConstructWidget<UScrollBox>();CategoryScroll->AddChild(CategoriesColumn);RightSize->SetContent(CategoryScroll);
    Body->AddChildToHorizontalBox(RightSize)->SetPadding(FMargin(0,14,12,12));
    for(int32 I=0;I<UE_ARRAY_COUNT(Categories);++I){auto* S=T->ConstructWidget<USizeBox>();S->SetHeightOverride(49);S->SetContent(Button(T,FName(*FString::Printf(TEXT("BTN_Category%d"),I)),Txt(Categories[I])));Row(CategoriesColumn,S,6);}
    auto* Detail=T->ConstructWidget<UICCodexPopupWidget>(WClass(TEXT("WBP_IC_CodexPopup"),UICCodexPopupWidget::StaticClass()),TEXT("DetailPopup"));Fill(Root,Detail);Detail->SetVisibility(ESlateVisibility::Collapsed);
    auto* Targets=T->ConstructWidget<UICCodexTargetsWidget>(WClass(TEXT("WBP_IC_CodexTargets"),UICCodexTargetsWidget::StaticClass()),TEXT("TargetPopup"));Fill(Root,Targets);Targets->SetVisibility(ESlateVisibility::Collapsed);
    for(const TCHAR* Name:{TEXT("ConfirmPopup"),TEXT("NoticePopup")}){auto* W=T->ConstructWidget<UICCodexPopupWidget>(WClass(TEXT("WBP_IC_CodexPopup"),UICCodexPopupWidget::StaticClass()),Name);Fill(Root,W);W->SetVisibility(ESlateVisibility::Collapsed);}return true;
}
UICCodexSubsystem* UICCodexMenuWidget::Codex() const{return GetGameInstance()?GetGameInstance()->GetSubsystem<UICCodexSubsystem>():nullptr;}
void UICCodexMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    const FName Actions[]={TEXT("Category0"),TEXT("Category1"),TEXT("Category2"),TEXT("Category3")};
    for(int32 I=0;I<4;++I){FScriptDelegate D;D.BindUFunction(this,Actions[I]);CastChecked<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Category%d"),I))))->OnClicked.AddUnique(D);CastChecked<UICCodexCellWidget>(GetWidgetFromName(FName(*FString::Printf(TEXT("Equipped%d"),I))))->OnPicked.AddUniqueDynamic(this,&ThisClass::CellPicked);}
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Category4")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Category4);
    if(auto* Button=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Category5"))))Button->OnClicked.AddUniqueDynamic(this,&ThisClass::Category5);
    if(auto* Button=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Category6"))))Button->OnClicked.AddUniqueDynamic(this,&ThisClass::Category6);
    if(auto* Button=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Category7"))))Button->OnClicked.AddUniqueDynamic(this,&ThisClass::Category7);
    if(auto* Button=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Category8"))))Button->OnClicked.AddUniqueDynamic(this,&ThisClass::Category8);
    const FName TabActions[]={TEXT("Tab0"),TEXT("Tab1"),TEXT("Tab2"),TEXT("Tab3"),TEXT("Tab4"),TEXT("Tab5"),
        TEXT("Tab6"),TEXT("Tab7"),TEXT("Tab8"),TEXT("Tab9"),TEXT("Tab10"),TEXT("Tab11")};
    for(int32 I=0;I<ProductTabCount();++I){FScriptDelegate D;D.BindUFunction(this,TabActions[I]);CastChecked<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Tab%d"),I))))->OnClicked.AddUnique(D);}
    for(int32 I=0;I<UE_ARRAY_COUNT(AchievementTracks);++I)
        if(auto* B=Cast<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Achievement%d"),I)))))
        {FScriptDelegate D;D.BindUFunction(this,TabActions[I]);B->OnClicked.AddUnique(D);}
    if(auto* Link=Cast<UButton>(GetWidgetFromName(TEXT("BTN_AtlasTreasure"))))
        Link->OnClicked.AddUniqueDynamic(this,&ThisClass::OpenAtlasTreasure);
    auto* Detail=CastChecked<UICCodexPopupWidget>(GetWidgetFromName(TEXT("DetailPopup")));Detail->OnPrimary.AddUniqueDynamic(this,&ThisClass::DetailAction);Detail->OnBack.AddUniqueDynamic(this,&ThisClass::ClosePopup);
    auto* Targets=CastChecked<UICCodexTargetsWidget>(GetWidgetFromName(TEXT("TargetPopup")));Targets->OnPicked.AddUniqueDynamic(this,&ThisClass::MemberPicked);Targets->OnBack.AddUniqueDynamic(this,&ThisClass::ClosePopup);
    auto* Confirm=CastChecked<UICCodexPopupWidget>(GetWidgetFromName(TEXT("ConfirmPopup")));Confirm->OnPrimary.AddUniqueDynamic(this,&ThisClass::ConfirmPet);Confirm->OnBack.AddUniqueDynamic(this,&ThisClass::CancelPet);
    CastChecked<UICCodexPopupWidget>(GetWidgetFromName(TEXT("NoticePopup")))->OnPrimary.AddUniqueDynamic(this,&ThisClass::DismissNotice);RefreshCodex();
}
void UICCodexMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();BoundState=GetGameInstance()?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    if(BoundState){BoundState->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::RefreshCodex);BoundState->OnInventoryChanged.AddUniqueDynamic(this,&ThisClass::RefreshCodex);BoundState->OnCharacterChanged.AddUniqueDynamic(this,&ThisClass::CharacterChanged);}RefreshCodex();
}
void UICCodexMenuWidget::NativeDestruct()
{
    if(BoundState){BoundState->OnWorldRestored.RemoveDynamic(this,&ThisClass::RefreshCodex);BoundState->OnInventoryChanged.RemoveDynamic(this,&ThisClass::RefreshCodex);BoundState->OnCharacterChanged.RemoveDynamic(this,&ThisClass::CharacterChanged);BoundState=nullptr;}Super::NativeDestruct();
}
void UICCodexMenuWidget::CharacterChanged(FName){RefreshCodex();if(Category==4&&Popup==1)RefreshDetail();}
void UICCodexMenuWidget::Activate(){Popup=0;bNoticeOpen=false;NavigationArea=0;RefreshCodex();}
void UICCodexMenuWidget::SelectCategory(int32 Index)
{if(IsModalOpen()||Index<0||Index>=UE_ARRAY_COUNT(Categories))return;Category=CategoryFocus=Index;SubTab=0;SelectedCell=0;NavigationArea=Category==0||Category==2||Category==8?1:2;RefreshCodex();CastChecked<UScrollBox>(GetWidgetFromName(TEXT("GridScroll")))->SetScrollOffset(0);NotifyNavigation();}
void UICCodexMenuWidget::SelectSubTab(int32 Index)
{if(IsModalOpen()||(Category!=2&&Category!=8)||Index<0||Index>=(Category==8?UE_ARRAY_COUNT(AchievementTracks):ProductTabCount()))return;SubTab=Index;SelectedCell=0;NavigationArea=1;RefreshCodex();CastChecked<UScrollBox>(GetWidgetFromName(TEXT("GridScroll")))->SetScrollOffset(0);NotifyNavigation();}

int32 UICCodexMenuWidget::ProductTabCount() const
{
    return UE_ARRAY_COUNT(Products)+(GetWidgetFromName(TEXT("BTN_Tab5"))?1:0);
}

void UICCodexMenuWidget::RefreshAtlasTreasureLink()
{
    auto* Link=GetWidgetFromName(TEXT("BTN_AtlasTreasure"));
    if(!Link) return;
    const FName RegionID=Category==7&&AtlasView?AtlasView->SelectedRegion():NAME_None;
    const auto* Region=ICAtlas::Region(RegionID);
    auto* State=GetGameInstance()?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    if(!Region||!State)
    {
        Link->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    Link->SetVisibility(ESlateVisibility::Visible);
    Text(this,TEXT("BTN_AtlasTreasure_Text"),ICText::FormatText(TEXT("AtlasCodexRegionTreasure"),
        Region->GetDisplayName(),TreasureProgress(State->ExportState(),RegionID,ICAtlas::ChestIDs(RegionID))));
}

void UICCodexMenuWidget::OpenAtlasTreasure()
{
    if(Category!=7||!AtlasView||IsModalOpen()) return;
    const FName RegionID=AtlasView->SelectedRegion();
    if(RegionID.IsNone()) return;
    SelectCategory(6);
    OpenCell(Cells.IndexOfByKey(RegionID));
}
int32 UICCodexMenuWidget::Columns() const{return Category==8?3:Category==6?3:Category==0?6:Category==1||Category==3||Category==4||Category==5?5:7;}
void UICCodexMenuWidget::RefreshCodex()
{
    if(bRefreshing)return;TGuardValue<bool> Guard(bRefreshing,true);auto* C=Codex();if(!C)return;
    if(auto* Background=GetWidgetFromName(TEXT("AchievementWatercolorBackdrop")))Background->SetVisibility(Category==8?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    for(int32 I=0;I<UE_ARRAY_COUNT(Categories);++I)if(auto* Button=Cast<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Category%d"),I)))))Button->SetBackgroundColor((NavigationArea==0?CategoryFocus:Category)==I?CodexSelected:CodexButton);
    Text(this,TEXT("TXT_Heading"),Txt(Category>=0?Categories[Category]:TEXT("도감")));
    if(auto* Heading=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_Heading"))))Heading->SetColorAndOpacity(Category==8?FLinearColor(.18f,.22f,.38f):CodexGold);
    if(auto* Empty=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_Empty"))))Empty->SetColorAndOpacity(Category==8?FLinearColor(.18f,.22f,.38f):FLinearColor(.93f,.95f,.98f));
    GetWidgetFromName(TEXT("TXT_Home"))->SetVisibility(Category<0?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("EquippedSkills"))->SetVisibility(Category==0?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("SkillFamilies"))->SetVisibility(ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("SubTabs"))->SetVisibility(Category==2?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(auto* Tabs=GetWidgetFromName(TEXT("AchievementTabs")))Tabs->SetVisibility(Category==8?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("GridScroll"))->SetVisibility(Category==7?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
    if(auto* Caption=GetWidgetFromName(TEXT("AtlasCaption")))Caption->SetVisibility(Category==7?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    if(auto* Host=Cast<USizeBox>(GetWidgetFromName(TEXT("AtlasHost"))))
    {
        Host->SetVisibility(Category==7?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
        if(Category==7)
        {
            if(!AtlasView && GetOwningPlayer())
            {
                AtlasView=UICAtlasMapView::Create(GetOwningPlayer());
                if(AtlasView)
                {
                    Host->SetContent(AtlasView);
                    AtlasView->OnRegionChanged.BindUObject(this,&ThisClass::RefreshAtlasTreasureLink);
                    AtlasView->Configure();
                }
            }
            if(AtlasView)AtlasView->RefreshDiscovery();
        }
    }
    RefreshAtlasTreasureLink();
    if(Category==0)
    {
        const auto Equipped=C->EquippedSkills();auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
        for(int32 I=0;I<4;++I){const auto* S=D->Find<FICSkillRow>(Equipped[I],R);CastChecked<UICCodexCellWidget>(GetWidgetFromName(FName(*FString::Printf(TEXT("Equipped%d"),I))))->Present(1000+I,FText::Format(Txt(TEXT("스킬 {0}")),FText::AsNumber(I+1)),S?C->DefinitionText(S->NameKey,S->ID):Txt(TEXT("미설정")),S?S->Presentation.Icon.LoadSynchronous():nullptr,false,NavigationArea==1&&EquippedIndex==I,165,64);}
    }
    if(Category==2)for(int32 I=0;I<ProductTabCount();++I)
    {
        auto* B=CastChecked<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Tab%d"),I))));
        B->SetVisibility(ESlateVisibility::Visible);
        Text(this,*FString::Printf(TEXT("BTN_Tab%d_Text"),I),I<UE_ARRAY_COUNT(Products)?Txt(Products[I]):ICText::Get(TEXT("AtlasCodexTimber")));
        B->SetBackgroundColor(I==SubTab?CodexSelected:CodexButton);
    }
    Cells=Category==0?C->SkillCells():Category==1?C->GetPetIDs():Category==2?C->ProductItems(SubTab):Category==3?C->Recipes(0):Category==4?C->GetNPCIDs():Category==5?C->Recipes(1):Category==6?ICAtlas::RegionIDs():TArray<FName>();
    if (Category==8)
    {
        for(int32 I=0;I<UE_ARRAY_COUNT(AchievementTracks);++I)
            if(auto* B=Cast<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Achievement%d"),I)))))
                B->SetBackgroundColor(I==SubTab?FLinearColor(.52f,.45f,.37f):FLinearColor(.31f,.35f,.52f));
        if (const auto* Table = AchievementTable())
        {
            for(const auto& Pair:Table->GetRowMap())
                if(reinterpret_cast<const FICLifeAchievementRow*>(Pair.Value)->Track==AchievementTracks[SubTab])Cells.Add(Pair.Key);
            Cells.Sort(FNameLexicalLess());
        }
    }
    SelectedCell=FMath::Clamp(SelectedCell,0,FMath::Max(0,Cells.Num()-1));RefreshGrid();
    GetWidgetFromName(TEXT("TXT_Empty"))->SetVisibility(Category>=0&&Category!=7&&Cells.IsEmpty()?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("DetailPopup"))->SetVisibility(Popup>0?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("TargetPopup"))->SetVisibility(Popup>=2?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("ConfirmPopup"))->SetVisibility(Popup==3?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("NoticePopup"))->SetVisibility(bNoticeOpen?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(Popup==2)CastChecked<UICCodexTargetsWidget>(GetWidgetFromName(TEXT("TargetPopup")))->Present(C);
}
void UICCodexMenuWidget::RefreshGrid()
{
    auto* C=Codex();auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();auto* Grid=CastChecked<UUniformGridPanel>(GetWidgetFromName(TEXT("CellsGrid")));
    // Category changes can keep the same item count but require different column positions.
    if(Grid->GetChildrenCount()!=Cells.Num()||GridColumns!=Columns())
    {Grid->ClearChildren();GridColumns=Columns();for(int32 I=0;I<Cells.Num();++I){auto* W=WidgetTree->ConstructWidget<UICCodexCellWidget>(WClass(TEXT("WBP_IC_CodexCell"),UICCodexCellWidget::StaticClass()));W->OnPicked.AddUniqueDynamic(this,&ThisClass::CellPicked);Grid->AddChildToUniformGrid(W,I/Columns(),I%Columns());}}
    FICDefinitionResult R;const auto World=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
    const auto Pets=Category==1?C->PetSpecies():TArray<const FICMonsterRow*>();
    UTexture2D* RecipeFallback = nullptr;
    for(int32 I=0;I<Cells.Num();++I)
    {
        FText Name,Progress;UTexture2D* Icon=nullptr;bool Unknown=false;int32 RewardState=0;
        if(Category==0){const auto* Player=World.Characters.Find(UICWorldStateSubsystem::PlayerId());Unknown=Cells[I].IsNone()||!Player||!Player->UnlockedSkillIDs.Contains(Cells[I]);if(!Unknown)if(const auto* S=D->Find<FICSkillRow>(Cells[I],R)){Name=C->DefinitionText(S->NameKey,S->ID);Icon=S->Presentation.Icon.LoadSynchronous();}}
        else if(Category==1){const auto* M=Pets[I];const int32 Count=C->GetPetEssence(M->PetCodexIndex);const bool Bred=M->PetCodexIndex>=1000;Unknown=!C->IsPetUnlocked(M->PetCodexIndex);Progress=ICText::Get(Unknown?TEXT("PetRosterUndiscovered"):TEXT("PetRosterDiscovered"));const auto Used=C->PetUsageText(M->PetCodexIndex);if(!Used.IsEmpty())Progress=Used;Name=C->PetName(M->PetCodexIndex);Icon=M->Portrait.LoadSynchronous();}
        else if(Category==2){Unknown=!World.Codex.AcquiredItemIDs.Contains(Cells[I]);if(!Unknown){Name=C->ItemName(Cells[I]);if(const auto* Item=D->Find<FICItemRow>(Cells[I],R))Icon=Item->Icon.LoadSynchronous();}}
        else if(Category==8)
        {
            if (const auto* Entry=Achievement(Cells[I]))
            {
                Name=Entry->Title;
                const auto Counts=AchievementProgress(*Entry,World);
                RewardState=World.ProgressionStages.Contains(AchievementClaimKey(Cells[I]))?2:Counts.Y>0&&Counts.X>=Counts.Y?1:0;
                Progress=RewardState==2?NSLOCTEXT("ICAchievements","Claimed","수령 완료"):RewardState==1
                    ? ICText::Get(TEXT("SystemAchievementReady"))
                    : FText::Format(NSLOCTEXT("ICAchievements","Progress","{0}/{1}"),FText::AsNumber(Counts.X),FText::AsNumber(Counts.Y));
            }
        }
        else if(Category==4)
        {
            Unknown=!World.Codex.TalkedNPCs.Contains(Cells[I]);
            if(!Unknown)
            {
                Name=C->CharacterName(Cells[I]);Icon=C->CharacterPortrait(Cells[I]);
                Progress=FText::Format(NSLOCTEXT("ICCodex","NPCGridAffinity","호감도 {0}"),FText::AsNumber(C->NPCAffinity(Cells[I])));
            }
        }
        else if(Category==6){if(const auto* Region=ICAtlas::Region(Cells[I]))Name=Region->GetDisplayName();Progress=TreasureProgress(World,Cells[I],ICAtlas::ChestIDs(Cells[I]));}
        else{if(const auto* Recipe=D->Find<FICRecipeRow>(Cells[I],R)){Unknown=false;{Name=C->DefinitionText(Recipe->NameKey,Recipe->ID);auto Results=Recipe->Results;if(Results.IsEmpty())if(const auto* P=D->Find<FICProductionRow>(Recipe->ProductionID,R))Results=P->Results;if(!Results.IsEmpty())if(const auto* Item=D->Find<FICItemRow>(Results[0].ItemID,R))Icon=Item->Icon.LoadSynchronous();}}}
        if((Category==3||Category==5)&&!Unknown&&!Icon)
        {
            if(!RecipeFallback)RecipeFallback=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/SampleUI/MorpheusGUI/textures/Icons/64/t_Scroll_64.t_Scroll_64"));
            Icon=RecipeFallback;
        }
        const int32 Width=Category==8?260:Category==6?195:Category==3||Category==5?140:Category==0?105:Category==1||Category==4?125:91;
        CastChecked<UICCodexCellWidget>(Grid->GetChildAt(I))->Present(I,Name,Progress,Icon,Unknown,NavigationArea==2&&I==SelectedCell,Width,Category==8?82:Category==6?68:Category==0?78:Category==1||Category==4?114:98,RewardState,Category==8);
    }
}
bool UICCodexMenuWidget::OpenCell(int32 Index)
{
    if(IsModalOpen()||!Codex())return false;auto* C=Codex();DetailID=NAME_None;DetailPet=INDEX_NONE;
    if(Index>=1000&&Index<1004&&Category==0){const auto Equipped=C->EquippedSkills();DetailID=Equipped[Index-1000];if(DetailID.IsNone())return false;EquippedIndex=Index-1000;}
    else{if(!Cells.IsValidIndex(Index))return false;SelectedCell=Index;NavigationArea=2;
        if(Category==1){const auto Pets=C->PetSpecies();if(!Pets.IsValidIndex(Index)||Pets[Index]->ID!=Cells[Index])return false;const int32 Pet=Pets[Index]->PetCodexIndex;if(Pet<1000&&!C->IsPetUnlocked(Pet))return false;DetailPet=Pet;}
        else
        {
            DetailID=Cells[Index];
            const auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
            if(DetailID.IsNone()||(Category==0&&!C->IsSkillUnlocked(DetailID))||(Category==2&&!C->HasAcquiredItem(DetailID))
                ||(Category==4&&!State->ExportState().Codex.TalkedNPCs.Contains(DetailID)))return false;
        }}
    Popup=1;RefreshDetail();RefreshCodex();NotifyNavigation();return true;
}
void UICCodexMenuWidget::RefreshDetail()
{
    auto* C=Codex();auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
    FText Name,Description,Action,SkillLabel;UTexture2D* Icon=nullptr;UTexture2D* SkillIcon=nullptr;
    if(Category==0){if(const auto* S=D->Find<FICSkillRow>(DetailID,R)){Name=C->DefinitionText(S->NameKey,S->ID);Description=C->SkillDescription(DetailID);Icon=S->Presentation.Icon.LoadSynchronous();Action=Txt(C->IsPlayerSkillEquipped(DetailID)?TEXT("스킬 해제하기"):TEXT("스킬 설정하기"));}}
    else if(Category==1){Name=C->PetName(DetailPet);Description=DetailPet>=1000?C->PetBuffText(DetailPet):FText::Format(NSLOCTEXT("ICCodex","PetDetailProgress","{0}\n\n정수 {1}/100\n{2}"),C->PetBuffText(DetailPet),FText::AsNumber(C->GetPetEssence(DetailPet)),C->PetUsageText(DetailPet));if(const auto* M=C->FindPet(DetailPet))Icon=M->Portrait.LoadSynchronous();}
    else if(Category==2)
    {
        Name=C->ItemName(DetailID);
        if(const auto* Item=D->Find<FICItemRow>(DetailID,R))
        {
            Description=C->DefinitionText(Item->DescriptionKey);
            if(Item->bCanSell&&Item->SellPrice>0)
            {
                const FText Sale=ICText::FormatText(TEXT("AtlasCodexSale"),FText::AsNumber(Item->SellPrice));
                Description=Description.IsEmpty()?Sale:FText::Format(FText::FromString(TEXT("{0}\n\n{1}")),Description,Sale);
            }
            if(SubTab==2)
            {
                const FText Waters=C->FishingProductDescription(DetailID);
                if(!Waters.IsEmpty())
                    Description=Description.IsEmpty()?Waters:FText::Format(FText::FromString(TEXT("{0}\n\n{1}")),Description,Waters);
            }
            Icon=Item->Icon.LoadSynchronous();
        }
    }
    else if(Category==4)
    {
        Name=C->CharacterName(DetailID);Icon=C->CharacterPortrait(DetailID);
        const auto World=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
        const auto* Found=World.Codex.PreferredGifts.Find(DetailID);
        TArray<FText> Info{C->NPCDescription(DetailID)};
        if(const auto* NPC=D->Find<FICNPCRow>(DetailID,R))
        {
            const auto* Job=D->Find<FICClassRow>(NPC->ClassID,R);
            const FText Occupation=Job?C->DefinitionText(Job->NameKey,Job->ID):
                ICText::Get(DetailID==TEXT("NPC_R01_004")?TEXT("SystemNPCMayor"):TEXT("SystemNPCResident"));
            Info.Add(ICText::FormatText(TEXT("SystemNPCJob"),Occupation));
            const auto* Combat=D->Find<FICRecruitCombatRow>(NPC->RecruitCombatID,R);
            if(const auto* Skill=Combat?D->Find<FICSkillRow>(Combat->UniqueSkillID,R):nullptr)
            {
                SkillLabel=ICText::FormatText(TEXT("SystemNPCSkill"),C->DefinitionText(Skill->NameKey,Skill->ID));
                SkillIcon=Skill->Presentation.Icon.LoadSynchronous();
            }
            else SkillLabel=ICText::Get(TEXT("SystemNPCNoSkill"));
            int32 Revealed=0;
            TArray<FText> Gifts;TSet<FName> Seen;
            if(const auto* Preferences=D->Find<FICGiftPreferenceRow>(NPC->GiftPreferenceID,R))
                for(const auto& Gift:Preferences->Items)
                    if(Gift.Preference==EICGiftPreference::Preferred&&!Gift.ItemID.IsNone()&&!Seen.Contains(Gift.ItemID))
                    {
                        Seen.Add(Gift.ItemID);
                        const bool bKnown=Found&&Found->Items.Contains(Gift.ItemID);
                        Revealed+=bKnown?1:0;
                        Gifts.Add(bKnown?C->ItemName(Gift.ItemID):FText::AsCultureInvariant(TEXT("??")));
                    }
            Info.Add(ICText::FormatText(TEXT("SystemNPCGifts"),Revealed,Gifts.Num(),
                Gifts.IsEmpty()?ICText::Get(TEXT("SystemNone")):FText::Join(FText::AsCultureInvariant(TEXT(", ")),Gifts)));
        }
        Description=FText::Join(FText::AsCultureInvariant(TEXT("\n\n")),Info);
    }
    else if (Category==8)
    {
        if (const auto* Entry=Achievement(DetailID))
        {
            Name=Entry->Title;
            const auto World=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
            const auto Counts=AchievementProgress(*Entry,World);
            TArray<FText> Info{Entry->Description,ICText::FormatText(TEXT("SystemAchievementProgress"),Counts.X,Counts.Y)};
            if(Entry->Gold>0)Info.Add(ICText::FormatText(TEXT("SystemAchievementGold"),Entry->Gold));
            for(const auto& Reward:Entry->Rewards)
                Info.Add(FText::Format(FText::AsCultureInvariant(TEXT("{0} × {1}")),C->ItemName(Reward.ItemID),FText::AsNumber(Reward.Count)));
            Description=FText::Join(FText::AsCultureInvariant(TEXT("\n")),Info);
            if (Counts.Y > 0 && Counts.X >= Counts.Y && !World.ProgressionStages.Contains(AchievementClaimKey(DetailID)))
                Action = NSLOCTEXT("ICAchievements","Claim","보상 받기");
        }
    }
    else if(Category==6)
    {
        const auto* Region=ICAtlas::Region(DetailID);
        const auto World=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
        const auto IDs=ICAtlas::ChestIDs(DetailID);
        if(Region)Name=FText::Format(NSLOCTEXT("ICTreasure","RegionTitle","{0} · {1}"),Region->GetDisplayName(),TreasureProgress(World,DetailID,IDs));
        TArray<FText> Entries;
        int32 Totals[4]={};
        int32 OpenedTotals[4]={};
        for(FName ID:IDs)
        {
            const auto* Chest=ICAtlas::Chest(ID);
            if(!Chest) continue;
            const bool Opened=World.Codex.OpenedTreasureIDs.Contains(ID);
            ++Totals[int32(Chest->Type)];
            OpenedTotals[int32(Chest->Type)]+=Opened;
            Entries.Add(ICText::FormatText(TEXT("TreasureCodexEntry"), Chest->DisplayOrder,
                ICAtlas::ChestTypeName(Chest->Type), ICText::Get(Opened ? TEXT("TreasureFound") : TEXT("TreasureUnopened"))));
            if(!Opened)continue;
            if(const auto* Reward=ICAtlas::ChestReward(Chest->RewardID))
            {
                for(const auto& Item:Reward->Items)
                    Entries.Add(FText::Format(FText::FromString(TEXT("       {0} × {1}")),
                        C->ItemName(Item.ItemID),FText::AsNumber(Item.Count)));
                for(FName RecipeID:Reward->UnlockRecipeIDs)if(const auto* Recipe=D->Find<FICRecipeRow>(RecipeID,R);
                    Recipe&&!FICHouseBuildState::IsRetiredConstructionRecipe(*Recipe))
                    Entries.Add(FText::Format(FText::FromString(TEXT("       {0}")),
                        ICText::FormatText(TEXT("AtlasCodexTreasureRecipe"),C->DefinitionText(Recipe->NameKey,RecipeID))));
            }
        }
        Entries.Insert(ICText::FormatText(TEXT("TreasureCodexTotals"),
            OpenedTotals[1],Totals[1],OpenedTotals[0],Totals[0],OpenedTotals[3],Totals[3]),0);
        Icon=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/SampleUI/FantasyIconPack/Textures/Treasure_Chest.Treasure_Chest"));
        Description=FText::Join(FText::FromString(TEXT("\n")),Entries);
    }
    else{if(const auto* Recipe=D->Find<FICRecipeRow>(DetailID,R))Name=C->DefinitionText(Recipe->NameKey,Recipe->ID);Description=C->RecipeDescription(DetailID);}
    auto* Detail=CastChecked<UICCodexPopupWidget>(GetWidgetFromName(TEXT("DetailPopup")));
    Detail->Present(Name,Description,Icon,Action,Txt(TEXT("뒤로가기")),Category==0||(Category==8&&!Action.IsEmpty()),true);
    if(Category==4)Detail->PresentNPCSkill(SkillLabel,SkillIcon);
}
void UICCodexMenuWidget::ClosePopup()
{if(bNoticeOpen){DismissNotice();return;}if(Popup==3){CancelPet();return;}Popup=Popup==2?1:0;RefreshCodex();NotifyNavigation();}
void UICCodexMenuWidget::ShowNotice(FText Value)
{bNoticeOpen=true;CastChecked<UICCodexPopupWidget>(GetWidgetFromName(TEXT("NoticePopup")))->Present(Txt(TEXT("알림")),Value,nullptr,Txt(TEXT("확인")),FText::GetEmpty(),true,false);RefreshCodex();NotifyNavigation();}
void UICCodexMenuWidget::DismissNotice(){bNoticeOpen=false;RefreshCodex();NotifyNavigation();}
void UICCodexMenuWidget::DetailAction()
{
    if(Popup!=1||bNoticeOpen)return;
    if(Category==0){const bool Removing=Codex()->IsPlayerSkillEquipped(DetailID);FText Error;const bool Done=Removing?Codex()->UnsetPlayerSkill(DetailID):Codex()->SetPlayerSkill(DetailID,Error);if(!Done)ShowNotice(Error.IsEmpty()?Txt(TEXT("스킬을 설정할 수 없습니다.")):Error);else{RefreshDetail();RefreshCodex();ShowNotice(Txt(Removing?TEXT("스킬을 해제했습니다."):TEXT("스킬을 설정했습니다.")));}}
    else if (Category==8)
    {
        const auto* Entry=Achievement(DetailID);
        auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
        auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
        auto* Inventory=PC?PC->GetInventory():nullptr;
        if (!Entry || !Inventory || !State || !State->FlushParticipants()) return;
        auto Next=State->ExportState();
        const auto Counts=AchievementProgress(*Entry,Next);
        const auto ClaimKey=AchievementClaimKey(DetailID);
        if (Counts.Y<=0 || Counts.X<Counts.Y || Next.ProgressionStages.Contains(ClaimKey)
            || Entry->Gold<0 || int64(Next.Gold)+Entry->Gold>MAX_int32) return;
        auto* Staging=NewObject<UICInventoryComponent>();
        Staging->BeginStaging(Inventory->GetDefinitions(),Next.Job);
        if (!Staging->ApplySnapshot(Next.Inventory)) return;
        for (const auto& Item:Entry->Rewards)
            if (Item.Count<=0 || !Staging->AddItem(Item.ItemID,Item.Count,false))
            {
                ShowNotice(NSLOCTEXT("ICAchievements","BagFull","가방에 빈 공간이 필요합니다."));
                return;
            }
        Next.Inventory=Staging->GetSnapshot();
        Next.Gold+=Entry->Gold;
        Next.ProgressionStages.Add(ClaimKey,1);
        if (!State->CommitGameplayTransaction(Next,FGuid::NewGuid())) return;
        State->OnItemsReceived.Broadcast(Entry->Rewards);
        RefreshDetail();
        RefreshCodex();
        ShowNotice(NSLOCTEXT("ICAchievements","RewardClaimed","업적 보상을 받았습니다."));
    }
}
void UICCodexMenuWidget::MemberPicked(int32 Index)
{
    if(Popup!=2||bNoticeOpen)return;auto* Targets=CastChecked<UICCodexTargetsWidget>(GetWidgetFromName(TEXT("TargetPopup")));auto* C=Codex();
    if(!Targets->Members.IsValidIndex(Index)||!C->GetPartyMembers().Contains(Targets->Members[Index]))return;
    PendingCharacter=Targets->Members[Index];PendingPet=DetailPet;PendingPreviousPet=C->GetEquippedPet(PendingCharacter);
    const FText Name=PendingCharacter==UICWorldStateSubsystem::PlayerId()?Txt(TEXT("플레이어")):C->CharacterName(PendingCharacter);
    const auto Question=PendingPreviousPet==INDEX_NONE?FText::Format(Txt(TEXT("{0} 펫으로 설정하겠습니까?")),Name):FText::Format(Txt(TEXT("{0}에게는 {1} 펫이 설정되어있습니다. 해제하고 {2} 펫으로 설정하겠습니까?")),Name,C->PetName(PendingPreviousPet),C->PetName(PendingPet));
    Popup=3;CastChecked<UICCodexPopupWidget>(GetWidgetFromName(TEXT("ConfirmPopup")))->Present(Txt(TEXT("펫 설정")),Question,nullptr,Txt(TEXT("확인")),Txt(TEXT("취소")),true,true,1);RefreshCodex();NotifyNavigation();
}
void UICCodexMenuWidget::ResolvePet(bool AcceptChange)
{
    if(Popup!=3||bNoticeOpen)return;
    if(!AcceptChange){Popup=2;RefreshCodex();NotifyNavigation();return;}
    auto* C=Codex();const bool Valid=C->GetPartyMembers().Contains(PendingCharacter)&&C->IsPetUnlocked(PendingPet)&&C->GetEquippedPet(PendingCharacter)==PendingPreviousPet;
    if(Valid&&C->EquipPet(PendingPet,PendingCharacter)){Popup=1;RefreshDetail();RefreshCodex();NotifyNavigation();}
    else{Popup=2;ShowNotice(Txt(TEXT("파티 또는 펫 설정이 변경되었습니다. 다시 선택해주세요.")));}
}
void UICCodexMenuWidget::ConfirmPet(){ResolvePet(true);}
void UICCodexMenuWidget::CancelPet(){ResolvePet(false);}
void UICCodexMenuWidget::CellPicked(int32 Index){OpenCell(Index);RefreshCodex();NotifyNavigation();}
void UICCodexMenuWidget::NotifyNavigation(){OnNavigationChanged.Broadcast();}
void UICCodexMenuWidget::Category0(){SelectCategory(0);}void UICCodexMenuWidget::Category1(){SelectCategory(1);}void UICCodexMenuWidget::Category2(){SelectCategory(2);}void UICCodexMenuWidget::Category3(){SelectCategory(3);}
void UICCodexMenuWidget::Category4(){SelectCategory(4);}
void UICCodexMenuWidget::Category5(){SelectCategory(5);}
void UICCodexMenuWidget::Category6(){SelectCategory(6);}
void UICCodexMenuWidget::Category7(){SelectCategory(7);}
void UICCodexMenuWidget::Category8(){SelectCategory(8);}
void UICCodexMenuWidget::Tab0(){SelectSubTab(0);}void UICCodexMenuWidget::Tab1(){SelectSubTab(1);}void UICCodexMenuWidget::Tab2(){SelectSubTab(2);}void UICCodexMenuWidget::Tab3(){SelectSubTab(3);}void UICCodexMenuWidget::Tab4(){SelectSubTab(4);}
void UICCodexMenuWidget::Tab5(){SelectSubTab(5);}
void UICCodexMenuWidget::Tab6(){SelectSubTab(6);}
void UICCodexMenuWidget::Tab7(){SelectSubTab(7);}
void UICCodexMenuWidget::Tab8(){SelectSubTab(8);}
void UICCodexMenuWidget::Tab9(){SelectSubTab(9);}
void UICCodexMenuWidget::Tab10(){SelectSubTab(10);}
void UICCodexMenuWidget::Tab11(){SelectSubTab(11);}
FText UICCodexMenuWidget::NavigationHint(bool Gamepad) const
{
    if(Gamepad)
    {
        if(IsModalOpen())return NSLOCTEXT("ICCodex","PadModalHint","방향키 / LS 선택   ·   ↑ / ↓ 설명 스크롤   ·   {Accept} 확인   ·   {Back} 뒤로");
        return NavigationArea==0?NSLOCTEXT("ICCodex","PadCategoriesHint","↑ / ↓ 분류 선택   ·   {Accept} / ← 열기   ·   LB / RB 탭 이동   ·   {Back} 닫기")
            :NSLOCTEXT("ICCodex","PadCellsHint","방향키 / LS 이동   ·   {Accept} 상세 보기   ·   LB / RB 탭 이동   ·   {Back} 닫기");
    }
    if(IsModalOpen())return Txt(Popup==2&&!bNoticeOpen?TEXT("W A S D  캐릭터 선택     G/F  선택     ESC  뒤로가기"):TEXT("A / D  버튼 선택     W / S  설명 스크롤     G/F  선택     ESC  뒤로가기"));
    return Txt(NavigationArea==0?TEXT("W / S  분류 선택     A / Enter  열기     D  상단 탭     ESC  닫기"):TEXT("W A S D  이동     G / F  상세 보기     A / W  상단 탭     ESC  닫기"));
}
bool UICCodexMenuWidget::HandleMenuKey(FKey K,bool Repeat)
{
    if(bNoticeOpen)return CastChecked<UICCodexPopupWidget>(GetWidgetFromName(TEXT("NoticePopup")))->HandleKey(K,Repeat);
    if(Popup==3)return CastChecked<UICCodexPopupWidget>(GetWidgetFromName(TEXT("ConfirmPopup")))->HandleKey(K,Repeat);
    if(Popup==2)return CastChecked<UICCodexTargetsWidget>(GetWidgetFromName(TEXT("TargetPopup")))->HandleKey(K,Repeat);
    if(Popup==1)return CastChecked<UICCodexPopupWidget>(GetWidgetFromName(TEXT("DetailPopup")))->HandleKey(K,Repeat);
    if(Category==7&&NavigationArea==2&&AtlasView)
    {
        if(Accept(K)&&!AtlasView->SelectedRegion().IsNone())
        {
            if(!Repeat) OpenAtlasTreasure();
            return true;
        }
        if(AtlasView->HandleNavigation(K,Repeat))return true;
    }
    if(!Up(K)&&!Down(K)&&!Left(K)&&!Right(K)&&!Accept(K))return false;
    if(NavigationArea==0)
    {
        if(Right(K)||(Up(K)&&CategoryFocus==0))return false;
        if(Up(K)||Down(K))CategoryFocus=FMath::Clamp(CategoryFocus+(Down(K)?1:-1),0,UE_ARRAY_COUNT(Categories)-1);
        else if((Left(K)||Accept(K))&&!Repeat)SelectCategory(CategoryFocus);
    }
    else if(NavigationArea==1)
    {
        if(Up(K))return false;
        if(Category==0){if(Left(K)||Right(K))EquippedIndex=FMath::Clamp(EquippedIndex+(Right(K)?1:-1),0,3);else if(Accept(K)&&!Repeat)OpenCell(1000+EquippedIndex);}
        else if((Category==2||Category==8)&&(Left(K)||Right(K)))
        {
            const int32 Count=Category==8?UE_ARRAY_COUNT(AchievementTracks):ProductTabCount();
            SelectSubTab((SubTab+(Right(K)?1:Count-1))%Count);
        }
        if(Down(K))NavigationArea=Cells.IsEmpty()?0:2;
    }
    else
    {
        const int32 Col=SelectedCell%Columns();
        if(Left(K)&&Col==0)return false;
        if(Right(K)&&Col==Columns()-1){NavigationArea=0;CategoryFocus=FMath::Max(0,Category);}
        else if(Up(K)&&SelectedCell<Columns()){NavigationArea=Category==0||Category==2||Category==8?1:0;CategoryFocus=FMath::Max(0,Category);}
        else if(Up(K)||Down(K)||Left(K)||Right(K)){SelectedCell=FMath::Clamp(SelectedCell+(Down(K)?Columns():Up(K)?-Columns():Right(K)?1:-1),0,FMath::Max(0,Cells.Num()-1));}
        else if(Accept(K)&&!Repeat)OpenCell(SelectedCell);
    }
    RefreshCodex();if(NavigationArea==2){auto* Grid=CastChecked<UUniformGridPanel>(GetWidgetFromName(TEXT("CellsGrid")));if(SelectedCell<Grid->GetChildrenCount())CastChecked<UScrollBox>(GetWidgetFromName(TEXT("GridScroll")))->ScrollWidgetIntoView(Grid->GetChildAt(SelectedCell),true,EDescendantScrollDestination::IntoView);}NotifyNavigation();return true;
}
