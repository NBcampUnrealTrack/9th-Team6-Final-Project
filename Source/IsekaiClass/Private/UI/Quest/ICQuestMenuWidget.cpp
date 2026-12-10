#include "UI/Quest/ICQuestMenuWidget.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "Settings/ICGameUserSettings.h"
#include "UI/Quest/ICQuestDisplay.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "../Framework/ICJournalPresentation.h"
#include "Quest/ICQuestSubsystem.h"
#include "Quest/ICQuestGuideComponent.h"
#include "GameFramework/Pawn.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICTextLibrary.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/WidgetSwitcherSlot.h"
#include "Engine/GameInstance.h"
#include "Internationalization/StringTable.h"

namespace
{
namespace QuestDiary = ICJournalPresentation;
UTextBlock* QuestMenuLabel(UWidgetTree* T,FName Name,FText Value,int32 Font=17,bool Wrap=false)
{
    auto* W=T->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);W->SetText(Value);W->SetAutoWrapText(Wrap);
    W->SetFont(ICFrontendLayout::StoryFont(Font,Font>=20));W->SetColorAndOpacity(QuestDiary::Ink);
    W->SetVisibility(ESlateVisibility::HitTestInvisible);return W;
}
void QuestMenuRow(UVerticalBox* P,UWidget* W,float Gap=10){P->AddChildToVerticalBox(W)->SetPadding(FMargin(0,0,0,Gap));}
UButton* QuestMenuButton(UWidgetTree* T,FName Name,FText Text,bool Caption=true)
{
    auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),Name);
    QuestDiary::Style(*B);
    if(Caption)
    {
        auto* TextWidget=QuestMenuLabel(T,FName(*(Name.ToString()+TEXT("_Text"))),Text,18);TextWidget->SetJustification(ETextJustify::Center);
        auto* S=CastChecked<UButtonSlot>(B->SetContent(TextWidget));S->SetPadding(FMargin(10,6));
    }
    return B;
}
FText QuestText(const FString& Key,FText Fallback=FText::GetEmpty())
{
    const auto Text=UICTextLibrary::ResolveQuestText(Key);return Text.bSuccess?Text.Text:Fallback;
}
FText DefinitionName(const FString& Key,FName ID)
{
    auto* Strings=LoadObject<UStringTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"));
    const auto Text=UICTextLibrary::ResolveText(Strings,Key);return Text.bSuccess?Text.Text:ID.IsNone()?FText::GetEmpty():FText::FromName(ID);
}
void QuestMenuSetText(UUserWidget* W,const TCHAR* Name,FText Text)
{if(auto* T=Cast<UTextBlock>(W->GetWidgetFromName(Name)))T->SetText(Text);}
void SetMessage(UICQuestDetailWidget* W,FText Text)
{
    if (!W) return;
    if (UWidget* Message = W->GetWidgetFromName(TEXT("TXT_Message")))
    {
        QuestMenuSetText(W, TEXT("TXT_Message"), Text);
        Message->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }
}
UClass* QuestMenuWidgetClass(const TCHAR* Asset)
{
    const auto Path=FString::Printf(TEXT("/Game/IsekaiClass/UI/Widget/%s.%s_C"),Asset,Asset);
    return LoadClass<UUserWidget>(nullptr,*Path);
}
void PresentRewards(UICQuestDetailWidget* Widget,const FICQuestRow& Quest,UICDefinitionSubsystem* Definitions)
{
    auto* Entries=Cast<UVerticalBox>(Widget->GetWidgetFromName(TEXT("RewardEntries")));
    if(Entries)Entries->ClearChildren();
    TArray<FText> Summary;
    auto AddReward=[&](FText Label,FText Tooltip,TSoftObjectPtr<UTexture2D> Icon,FText Badge,FLinearColor Color)
    {
        Summary.Add(Label);
        if(!Entries)return;
        auto* Card=ICWidgetTemplates::Create(Widget,TEXT("WBP_IC_QuestReward"));if(!Card)return;
        Card->SetToolTipText(Tooltip.IsEmpty()?Label:Tooltip);
        auto* Image=CastChecked<UImage>(Card->GetWidgetFromName(TEXT("IMG_Icon")));auto* Texture=Icon.LoadSynchronous();
        Image->SetBrushFromTexture(Texture);Image->SetVisibility(Texture?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
        auto* BadgeText=CastChecked<UTextBlock>(Card->GetWidgetFromName(TEXT("TXT_Badge")));BadgeText->SetText(Badge);BadgeText->SetColorAndOpacity(Color);BadgeText->SetVisibility(Texture?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
        if(auto* Frame=Cast<UBorder>(Card->GetRootWidget()))Frame->SetBrush(FSlateRoundedBoxBrush(QuestDiary::Cream,10.f,QuestDiary::LavenderEdge,1.f));
        auto* LabelText=CastChecked<UTextBlock>(Card->GetWidgetFromName(TEXT("TXT_Label")));LabelText->SetText(Label);LabelText->SetColorAndOpacity(QuestDiary::Ink);
        QuestMenuRow(Entries,Card,6);
    };
    const FLinearColor Normal=QuestDiary::Secondary;
    FICRewardRow Reward;
    if(!Quest.RewardID.IsNone()&&(!Definitions||!Definitions->GetReward(Quest.RewardID,Reward).bSuccess))
        AddReward(NSLOCTEXT("ICQuestMenu","RewardsUnavailable","보상 정보를 불러올 수 없습니다."),FText::GetEmpty(),{},FText::FromString(TEXT("?")),Normal);
    else
    {
        if(Reward.Gold>0)
            AddReward(FText::Format(NSLOCTEXT("ICQuestMenu","GoldReward","{0} 골드"),FText::AsNumber(Reward.Gold)),FText::GetEmpty(),
                TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/IsekaiClass/UI/SampleUI/FantasyIconPack/Textures/Coin.Coin"))),FText::FromString(TEXT("G")),QuestDiary::Gold);
        for(const auto& Item:Reward.Items)
        {
            FICItemRow Definition;const bool Found=Definitions&&Definitions->GetItem(Item.ItemID,Definition).bSuccess;
            const auto Name=Found&&!Definition.DisplayName.IsEmpty()?Definition.DisplayName:DefinitionName(Found?Definition.NameKey:FString(),Item.ItemID);
            const auto Label=FText::Format(NSLOCTEXT("ICQuestMenu","ItemReward","{0} × {1}"),Name,FText::AsNumber(Item.Count));
            const auto Description=Found?DefinitionName(Definition.DescriptionKey,NAME_None):FText::GetEmpty();
            AddReward(Label,Description.IsEmpty()?Label:FText::Format(NSLOCTEXT("ICQuestMenu","RewardItemTooltip","{0}\n{1}"),Label,Description),
                Definition.Icon,NSLOCTEXT("ICQuestMenu","ItemBadge","물품"),Normal);
        }
        FICDefinitionResult Result;
        for(const auto& Affinity:Reward.Affinity)
        {
            const auto* NPC=Definitions?Definitions->Find<FICNPCRow>(Affinity.NPCID,Result):nullptr;
            const auto Amount=Affinity.Amount>0?FText::Format(NSLOCTEXT("ICQuestMenu","PositiveAffinity","+{0}"),FText::AsNumber(Affinity.Amount)):FText::AsNumber(Affinity.Amount);
            AddReward(FText::Format(NSLOCTEXT("ICQuestMenu","AffinityRewardPreview","{0} 호감도 {1}"),DefinitionName(NPC?NPC->NameKey:FString(),Affinity.NPCID),Amount),
                FText::GetEmpty(),{},NSLOCTEXT("ICQuestMenu","AffinityBadge","호감"),FLinearColor(.62f,.23f,.39f));
        }
        for(FName ID:Reward.UnlockRecipeIDs)
        {
            FICRecipeRow Recipe;if(Definitions)Definitions->GetRecipe(ID,Recipe);
            AddReward(FText::Format(NSLOCTEXT("ICQuestMenu","RecipeRewardPreview","{0} 제작법 해금"),DefinitionName(Recipe.NameKey,ID)),
                FText::GetEmpty(),{},NSLOCTEXT("ICQuestMenu","RecipeBadge","제작"),FLinearColor(.20f,.29f,.53f));
        }
    }
    if(Summary.IsEmpty())AddReward(NSLOCTEXT("ICQuestMenu","NoRewards","없음"),FText::GetEmpty(),{},FText::GetEmpty(),Normal);
    // Preserve the text summary for older layouts and accessibility/integration consumers.
    QuestMenuSetText(Widget,TEXT("TXT_Rewards"),FText::Join(FText::FromString(TEXT("\n")),Summary));
    if(auto* Text=Widget->GetWidgetFromName(TEXT("TXT_Rewards")))Text->SetVisibility(Entries?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
}
}

bool UICQuestMenuEntryWidget::BuildLayout(UWidgetTree* T)
{
    auto* Glow=T->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("SelectionGlow"));Glow->SetBrushColor(FLinearColor::Transparent);T->RootWidget=Glow;
    auto* B=QuestMenuButton(T,TEXT("BTN_Quest"),FText::GetEmpty(),false);Glow->SetContent(B);
    auto* Row=T->ConstructWidget<UHorizontalBox>();auto* BS=CastChecked<UButtonSlot>(B->SetContent(Row));BS->SetPadding(FMargin(11,8));BS->SetHorizontalAlignment(HAlign_Fill);
    auto* Mark=QuestMenuLabel(T,TEXT("QuestMark"),INVTEXT("◇"),24); Mark->SetColorAndOpacity(QuestDiary::Gold);
    auto* MarkSlot=Row->AddChildToHorizontalBox(Mark);MarkSlot->SetPadding(FMargin(3,0,12,0));MarkSlot->SetVerticalAlignment(VAlign_Center);
    auto* Column=T->ConstructWidget<UVerticalBox>();Row->AddChildToHorizontalBox(Column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Title=QuestMenuLabel(T,TEXT("TXT_Title"),FText::GetEmpty(),19);Title->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);QuestMenuRow(Column,Title,2);
    auto* Summary=QuestMenuLabel(T,TEXT("TXT_Summary"),FText::GetEmpty(),14);Summary->SetColorAndOpacity(QuestDiary::Secondary);Summary->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);QuestMenuRow(Column,Summary,0);
    return true;
}
void UICQuestMenuEntryWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Quest")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Pick);
}
void UICQuestMenuEntryWidget::Present(FName ID,FText Title,FText Summary,bool Selected)
{
    QuestID=ID;bSelected=Selected;QuestMenuSetText(this,TEXT("TXT_Title"),Title);QuestMenuSetText(this,TEXT("TXT_Summary"),Summary);
    QuestDiary::Style(*CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Quest"))),Selected);
}
void UICQuestMenuEntryWidget::Pick(){OnPicked.Broadcast(QuestID);}

bool UICQuestDetailWidget::BuildLayout(UWidgetTree* T)
{
    auto* Column=T->ConstructWidget<UVerticalBox>();T->RootWidget=Column;
    auto* Status=QuestMenuLabel(T,TEXT("TXT_Status"),FText::GetEmpty(),16);Status->SetColorAndOpacity(QuestDiary::Secondary);
    Column->AddChildToVerticalBox(QuestDiary::Wash(*T,Status,FMargin(18,3),false))->SetHorizontalAlignment(HAlign_Left);
    QuestMenuRow(Column,QuestMenuLabel(T,TEXT("TXT_Name"),FText::GetEmpty(),28,true),10);
    auto* Scroll=T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("DetailScroll"));
    Column->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Content=T->ConstructWidget<UVerticalBox>();Scroll->AddChild(Content);
    QuestMenuRow(Content,QuestMenuLabel(T,TEXT("TXT_Description"),FText::GetEmpty(),18,true),12);
    Content->AddChildToVerticalBox(QuestDiary::Wash(*T,QuestMenuLabel(T,TEXT("ObjectivesHeading"),NSLOCTEXT("ICQuestMenu","Objectives","목표"),19),FMargin(20,3),false))
        ->SetHorizontalAlignment(HAlign_Left);
    auto* ObjectivesText=QuestMenuLabel(T,TEXT("TXT_Objectives"),FText::GetEmpty(),17,true);
    ObjectivesText->SetVisibility(ESlateVisibility::Collapsed); QuestMenuRow(Content,ObjectivesText,0);
    QuestMenuRow(Content,T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("ObjectiveRows")),10);
    Content->AddChildToVerticalBox(QuestDiary::Wash(*T,QuestMenuLabel(T,TEXT("RewardsHeading"),NSLOCTEXT("ICQuestMenu","Rewards","보상"),19),FMargin(20,3),false))
        ->SetHorizontalAlignment(HAlign_Left);
    QuestMenuRow(Content,T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("RewardEntries")),12);
    auto* Summary=QuestMenuLabel(T,TEXT("TXT_Rewards"),FText::GetEmpty(),17,true);Summary->SetVisibility(ESlateVisibility::Collapsed);QuestMenuRow(Content,Summary,0);
    QuestMenuRow(Column,QuestMenuLabel(T,TEXT("TXT_Message"),FText::GetEmpty(),15,true),8);
    T->FindWidget(TEXT("TXT_Message"))->SetVisibility(ESlateVisibility::Collapsed);
    auto* Warning=QuestMenuLabel(T,TEXT("SwitchNotice"),NSLOCTEXT("ICQuestMenu","SwitchNotice","다른 퀘스트를 시작하면 이전 퀘스트의 진행도가 초기화됩니다."),14,true);
    Warning->SetColorAndOpacity(QuestDiary::Secondary);QuestMenuRow(Column,Warning,5);
    auto* Actions=T->ConstructWidget<UHorizontalBox>();QuestMenuRow(Column,Actions,6);
    auto* Abandon=Actions->AddChildToHorizontalBox(QuestMenuButton(T,TEXT("BTN_Abandon"),NSLOCTEXT("ICQuestMenu","Abandon","포기")));Abandon->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Abandon->SetPadding(FMargin(0,0,8,0));
    Actions->AddChildToHorizontalBox(QuestMenuButton(T,TEXT("BTN_Start"),NSLOCTEXT("ICQuestMenu","Start","시작하기")))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* More=T->ConstructWidget<UHorizontalBox>();QuestMenuRow(Column,More,0);
    auto* Guide=More->AddChildToHorizontalBox(QuestMenuButton(T,TEXT("BTN_ToggleGuide"),NSLOCTEXT("ICQuestMenu","StopGuide","경로 안내 중지")));
    Guide->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Guide->SetPadding(FMargin(0,0,8,0));
    More->AddChildToHorizontalBox(QuestMenuButton(T,TEXT("BTN_Back"),NSLOCTEXT("ICQuestMenu","Back","뒤로가기")))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    return true;
}
void UICQuestDetailWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_ToggleGuide"))))
        Button->OnClicked.AddUniqueDynamic(this,&ThisClass::ToggleGuide);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Start")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Start);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Abandon")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Abandon);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Back")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Back);
}
void UICQuestDetailWidget::Present(FName ID)
{
    auto* GI=GetGameInstance();auto* D=GI?GI->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    auto* State=GI?GI->GetSubsystem<UICWorldStateSubsystem>():nullptr;auto* Q=GI?GI->GetSubsystem<UICQuestSubsystem>():nullptr;
    FICQuestRow Definition;if(!D||!State||!D->GetQuest(ID,Definition).bSuccess)return;
    if(QuestID!=ID){QuestID=ID;Scroll(-1000000);SetMessage(this,FText::GetEmpty());}
    const auto World=State->ExportState();const auto Quest=World.Quests.FindRef(ID);
    QuestMenuSetText(this,TEXT("TXT_Name"),QuestText(Definition.NameKey,FText::FromName(ID)));
    QuestMenuSetText(this,TEXT("TXT_Description"),QuestText(Definition.DescriptionKey));
    QuestMenuSetText(this,TEXT("TXT_Status"),Quest.bStarted?NSLOCTEXT("ICQuestMenu","Running","진행 중"):Quest.bAccepted?NSLOCTEXT("ICQuestMenu","Waiting","대기 중"):NSLOCTEXT("ICQuestMenu","Available","수락 가능"));
    TArray<FText> Lines;
    for(const auto& Group:Definition.ObjectiveGroups)
    {
        if(Group.Policy==EICConditionPolicy::Any)Lines.Add(NSLOCTEXT("ICQuestMenu","AnyObjective","다음 중 하나 달성"));
        for(const auto& Objective:Group.Objectives)
        {const auto Text=QuestText(Objective.DescriptionKey,FText::FromName(Objective.ObjectiveID));Lines.Add(FICQuestDisplay::FormatObjective(Text,Objective,Quest,World,Q));}
    }
    QuestMenuSetText(this,TEXT("ObjectivesHeading"),Definition.ObjectiveGroupPolicy==EICConditionPolicy::Any?NSLOCTEXT("ICQuestMenu","AnyGroup","목표 (그룹 중 하나 달성)"):NSLOCTEXT("ICQuestMenu","Objectives","목표"));
    QuestMenuSetText(this,TEXT("TXT_Objectives"),FText::Join(FText::FromString(TEXT("\n")),Lines));
    if(auto* Rows=Cast<UVerticalBox>(GetWidgetFromName(TEXT("ObjectiveRows"))))
    {
        Rows->ClearChildren();
        for(const FText& Line:Lines)
        {
            auto* Card=QuestDiary::Panel(*WidgetTree,NAME_None,FMargin(10,5));
            Card->SetContent(QuestMenuLabel(WidgetTree,NAME_None,FText::Format(INVTEXT("◇  {0}"),Line),17,true));
            QuestMenuRow(Rows,Card,4);
        }
    }
    PresentRewards(this,Definition,D);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_ToggleGuide"))))
    {
        const auto* Pawn = GetOwningPlayerPawn();
        const auto* Guide = Pawn ? Pawn->FindComponentByClass<UICQuestGuideComponent>() : nullptr;
        const bool bEnabled = Guide && Guide->IsQuestGuideEnabled(ID);
        Button->SetIsEnabled(Guide && Quest.bAccepted && Quest.bStarted && !Quest.bCompleted && !Quest.bAbandoned);
        if (auto* Caption = Cast<UTextBlock>(Button->GetContent()))
            Caption->SetText(bEnabled ? NSLOCTEXT("ICQuestMenu","StopGuide","경로 안내 중지")
                                     : NSLOCTEXT("ICQuestMenu","StartGuide","경로 안내 시작"));
    }
    const bool bCanStart=Quest.bAccepted&&!Quest.bStarted&&!Quest.bCompleted;
    GetWidgetFromName(TEXT("BTN_Start"))->SetIsEnabled(bCanStart);
    GetWidgetFromName(TEXT("SwitchNotice"))->SetVisibility(bCanStart?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("BTN_Abandon"))->SetIsEnabled(Quest.bAccepted&&!Quest.bCompleted&&Definition.bAllowAbandon);
}
void UICQuestDetailWidget::HighlightAction(int32 Index)
{
    const TCHAR* Names[]={TEXT("BTN_Abandon"),TEXT("BTN_Start"),TEXT("BTN_ToggleGuide"),TEXT("BTN_Back")};
    for(int32 I=0;I<4;++I)if(auto* Button=Cast<UButton>(GetWidgetFromName(Names[I])))QuestDiary::Style(*Button,I==Index);
}
void UICQuestDetailWidget::Scroll(float Delta)
{auto* W=CastChecked<UScrollBox>(GetWidgetFromName(TEXT("DetailScroll")));W->SetScrollOffset(FMath::Clamp(W->GetScrollOffset()+Delta,0.f,W->GetScrollOffsetOfEnd()));}
void UICQuestDetailWidget::ToggleGuide()
{
    auto* Pawn = GetOwningPlayerPawn();
    auto* Guide = Pawn ? Pawn->FindComponentByClass<UICQuestGuideComponent>() : nullptr;
    const auto* Button = GetWidgetFromName(TEXT("BTN_ToggleGuide"));
    if (!Guide || !Button || !Button->GetIsEnabled()) return;
    Guide->SetQuestGuideEnabled(QuestID,!Guide->IsQuestGuideEnabled(QuestID));
    Present(QuestID);
}
void UICQuestDetailWidget::Start(){OnStart.Broadcast();}
void UICQuestDetailWidget::Abandon(){OnAbandon.Broadcast();}
void UICQuestDetailWidget::Back(){OnBack.Broadcast();}

bool UICQuestMenuWidget::BuildLayout(UWidgetTree* T)
{
    auto* Root=T->ConstructWidget<UOverlay>();T->RootWidget=Root;
    auto* Canvas=T->ConstructWidget<UCanvasPanel>();QuestDiary::Fill(*Root,Canvas);
    auto* Pages=T->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(),TEXT("QuestPages"));
    auto* EmptyPage=T->ConstructWidget<UBorder>();EmptyPage->SetBrushColor(FLinearColor::Transparent);Pages->AddChild(EmptyPage);
    auto* DetailSlot=Canvas->AddChildToCanvas(Pages); DetailSlot->SetAnchors(FAnchors(.38f,0,1,1));DetailSlot->SetOffsets(FMargin(30,27,51,29));
    auto* List=T->ConstructWidget<UVerticalBox>();
    auto* ListSlot=Canvas->AddChildToCanvas(List); ListSlot->SetAnchors(FAnchors(0,0,.38f,1));ListSlot->SetOffsets(FMargin(34,34,25,30));
    auto* Title=QuestMenuLabel(T,TEXT("ListHeading"),ICText::Get(TEXT("JournalQuestTitle")),28); Title->SetColorAndOpacity(FLinearColor::White);Title->SetJustification(ETextJustify::Center);
    QuestMenuRow(List,QuestDiary::Wash(*T,Title,FMargin(15,6),true),13);
    QuestMenuRow(List,QuestMenuLabel(T,TEXT("TXT_Empty"),NSLOCTEXT("ICQuestMenu","Empty","수락한 퀘스트가 없습니다."),18),0);
    auto* Scroll=T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("QuestScroll"));
    List->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Scroll->AddChild(T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("QuestEntries")));
    auto* Detail=T->ConstructWidget<UICQuestDetailWidget>(QuestMenuWidgetClass(TEXT("WBP_IC_QuestDetail")),TEXT("QuestDetail"));Pages->AddChild(Detail);
    for(int32 I=0;I<Pages->GetNumWidgets();++I){auto* S=CastChecked<UWidgetSwitcherSlot>(Pages->GetWidgetAtIndex(I)->Slot);S->SetHorizontalAlignment(HAlign_Fill);S->SetVerticalAlignment(VAlign_Fill);}
    return true;
}
void UICQuestMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetIsFocusable(true);
    auto* Detail=CastChecked<UICQuestDetailWidget>(GetWidgetFromName(TEXT("QuestDetail")));
    Detail->OnStart.AddUniqueDynamic(this,&ThisClass::StartAction);Detail->OnAbandon.AddUniqueDynamic(this,&ThisClass::AbandonAction);Detail->OnBack.AddUniqueDynamic(this,&ThisClass::BackToList);
    RefreshQuests();
}
void UICQuestMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();BoundState=GetGameInstance()?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    if(BoundState){BoundState->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::RefreshQuests);BoundState->OnInventoryChanged.AddUniqueDynamic(this,&ThisClass::RefreshQuests);BoundState->OnCharacterChanged.AddUniqueDynamic(this,&ThisClass::CharacterChanged);}
    RefreshQuests();
}
void UICQuestMenuWidget::NativeDestruct()
{
    if(BoundState){BoundState->OnWorldRestored.RemoveDynamic(this,&ThisClass::RefreshQuests);BoundState->OnInventoryChanged.RemoveDynamic(this,&ThisClass::RefreshQuests);BoundState->OnCharacterChanged.RemoveDynamic(this,&ThisClass::CharacterChanged);BoundState=nullptr;}
    Super::NativeDestruct();
}
void UICQuestMenuWidget::CharacterChanged(FName){RefreshQuests();}
void UICQuestMenuWidget::Activate(){bShowingDetails=false;bReadingDetails=false;RefreshQuests();}
void UICQuestMenuWidget::RefreshQuests()
{
    if(bRefreshing)return;TGuardValue<bool> Guard(bRefreshing,true);
    auto* GI=GetGameInstance();auto* State=GI?GI->GetSubsystem<UICWorldStateSubsystem>():nullptr;auto* D=GI?GI->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    const auto World=State?State->ExportState():FICWorldState();QuestIDs.Reset();
    for(const auto& Pair:World.Quests)if(Pair.Value.bAccepted&&!Pair.Value.bCompleted&&!Pair.Value.bAbandoned){FICQuestRow Definition;if(D&&D->GetQuest(Pair.Key,Definition).bSuccess)QuestIDs.Add(Pair.Key);}
    QuestIDs.Sort(FNameLexicalLess());const int32 Previous=QuestIDs.IndexOfByKey(SelectedQuest);
    if(Previous==INDEX_NONE)bShowingDetails=false;
    SelectedIndex=Previous!=INDEX_NONE?Previous:FMath::Clamp(SelectedIndex,0,FMath::Max(0,QuestIDs.Num()-1));SelectedQuest=QuestIDs.IsValidIndex(SelectedIndex)?QuestIDs[SelectedIndex]:NAME_None;
    auto* Entries=CastChecked<UVerticalBox>(GetWidgetFromName(TEXT("QuestEntries")));
    if(Entries->GetChildrenCount()!=QuestIDs.Num())
    {
        Entries->ClearChildren();auto* C=QuestMenuWidgetClass(TEXT("WBP_IC_QuestMenuEntry"));
        for(int32 I=0;I<QuestIDs.Num();++I){auto* Entry=WidgetTree->ConstructWidget<UICQuestMenuEntryWidget>(C);Entry->OnPicked.AddUniqueDynamic(this,&ThisClass::QuestPicked);QuestMenuRow(Entries,Entry,12);}
    }
    for(int32 I=0;I<QuestIDs.Num();++I)
    {
        FICQuestRow Definition;D->GetQuest(QuestIDs[I],Definition);FString Summary;int32 Count=0;
        for(const auto& Group:Definition.ObjectiveGroups)for(const auto& Objective:Group.Objectives)
        {if(Count++==0)Summary=QuestText(Objective.DescriptionKey,FText::FromName(Objective.ObjectiveID)).ToString();}
        Summary.ReplaceInline(TEXT("\r"),TEXT(" "));Summary.ReplaceInline(TEXT("\n"),TEXT(" "));
        if(Count>1)Summary+=FString::Printf(TEXT("  외 %d개"),Count-1);
        auto Title=QuestText(Definition.NameKey,FText::FromName(Definition.ID));
        if(World.Quests.FindRef(QuestIDs[I]).bStarted)Title=FText::Format(NSLOCTEXT("ICQuestMenu","RunningTitle","{0} (진행중)"),Title);
        CastChecked<UICQuestMenuEntryWidget>(Entries->GetChildAt(I))->Present(QuestIDs[I],Title,FText::FromString(Summary),I==SelectedIndex);
    }
    GetWidgetFromName(TEXT("TXT_Empty"))->SetVisibility(QuestIDs.IsEmpty()?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    const bool bHasSelection=!SelectedQuest.IsNone();
    CastChecked<UWidgetSwitcher>(GetWidgetFromName(TEXT("QuestPages")))->SetActiveWidgetIndex(bHasSelection?1:0);
    auto* Detail=CastChecked<UICQuestDetailWidget>(GetWidgetFromName(TEXT("QuestDetail")));
    Detail->GetWidgetFromName(TEXT("BTN_Back"))->SetVisibility(bShowingDetails?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(bHasSelection)Detail->Present(SelectedQuest);
    RefreshSelection();
}
void UICQuestMenuWidget::RefreshSelection()
{
    CastChecked<UICQuestDetailWidget>(GetWidgetFromName(TEXT("QuestDetail")))->HighlightAction(!bShowingDetails||bReadingDetails?INDEX_NONE:ActionIndex);
}
bool UICQuestMenuWidget::SelectQuest(int32 Index)
{
    if(!QuestIDs.IsValidIndex(Index))return false;SelectedIndex=Index;SelectedQuest=QuestIDs[Index];RefreshQuests();
    auto* Entries=CastChecked<UVerticalBox>(GetWidgetFromName(TEXT("QuestEntries")));
    CastChecked<UScrollBox>(GetWidgetFromName(TEXT("QuestScroll")))->ScrollWidgetIntoView(Entries->GetChildAt(Index),true,EDescendantScrollDestination::IntoView);return true;
}
bool UICQuestMenuWidget::OpenQuest(FName ID)
{
    const int32 Index=QuestIDs.IndexOfByKey(ID);if(Index==INDEX_NONE)return false;
    SelectedQuest=ID;SelectedIndex=Index;bShowingDetails=true;bReadingDetails=false;ActionIndex=1;RefreshQuests();return true;
}
void UICQuestMenuWidget::QuestPicked(FName ID){OpenQuest(ID);}
void UICQuestMenuWidget::BackToList(){bShowingDetails=false;bReadingDetails=false;RefreshQuests();if(GetOwningPlayer())SetUserFocus(GetOwningPlayer());}
bool UICQuestMenuWidget::StartSelectedQuest()
{
    auto* Q=GetGameInstance()?GetGameInstance()->GetSubsystem<UICQuestSubsystem>():nullptr;
    if (Q && !Q->GetActiveTradeQuest().IsNone() && Q->GetActiveTradeQuest() != SelectedQuest)
    {
        SetMessage(CastChecked<UICQuestDetailWidget>(GetWidgetFromName(TEXT("QuestDetail"))),
            ICText::Get(TEXT("Trade_TrackingLocked")));
        return false;
    }
    const bool Done=Q&&Q->StartQuest(SelectedQuest);RefreshQuests();
    if(!SelectedQuest.IsNone())SetMessage(CastChecked<UICQuestDetailWidget>(GetWidgetFromName(TEXT("QuestDetail"))),Done?FText::GetEmpty():NSLOCTEXT("ICQuestMenu","StartFailed","이 퀘스트를 시작할 수 없습니다."));return Done;
}
bool UICQuestMenuWidget::AbandonSelectedQuest()
{
    auto* Q=GetGameInstance()?GetGameInstance()->GetSubsystem<UICQuestSubsystem>():nullptr;const bool Done=Q&&Q->AbandonQuest(SelectedQuest);
    if(Done)BackToList();else SetMessage(CastChecked<UICQuestDetailWidget>(GetWidgetFromName(TEXT("QuestDetail"))),NSLOCTEXT("ICQuestMenu","AbandonFailed","이 퀘스트는 포기할 수 없습니다."));return Done;
}
void UICQuestMenuWidget::StartAction(){StartSelectedQuest();}
void UICQuestMenuWidget::AbandonAction(){AbandonSelectedQuest();}
FText UICQuestMenuWidget::NavigationHint(bool Gamepad) const
{
    if(Gamepad)
    {
        if(!bShowingDetails)return NSLOCTEXT("ICQuestMenu","PadListHint","↑ / ↓ 퀘스트 선택   ·   {Accept} / → 상세 보기   ·   LB / RB 탭 이동   ·   {Back} 닫기");
        if(bReadingDetails)return NSLOCTEXT("ICQuestMenu","PadReadHint","↑ / ↓ 설명 스크롤   ·   → / {Accept} 버튼 이동   ·   ← / {Back} 목록으로");
        return NSLOCTEXT("ICQuestMenu","PadDetailHint","방향키 / LS 작업 선택   ·   {Accept} 실행   ·   {Back} 목록으로");
    }
    if(!bShowingDetails)return NSLOCTEXT("ICQuestMenu","ListHint","W / S  퀘스트 선택     Enter / D  상세 보기     A  상단 탭     ESC  닫기");
    if(bReadingDetails)return NSLOCTEXT("ICQuestMenu","ReadHint","W / S  설명 스크롤     D / Enter  버튼 이동     A / ESC  목록으로");
    return NSLOCTEXT("ICQuestMenu","DetailHint","A / D  포기 / 시작하기     W / S  경로 안내 / 뒤로가기     Enter  실행     ESC  목록으로");
}
bool UICQuestMenuWidget::HandleMenuKey(FKey Key,bool Repeat)
{
    const bool Up=Key==EKeys::W||Key==EKeys::Up||Key==EKeys::Gamepad_DPad_Up,Down=Key==EKeys::S||Key==EKeys::Down||Key==EKeys::Gamepad_DPad_Down;
    const bool Left=Key==EKeys::A||Key==EKeys::Left||Key==EKeys::Gamepad_DPad_Left,Right=Key==EKeys::D||Key==EKeys::Right||Key==EKeys::Gamepad_DPad_Right;
    const bool Accept=(Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)||Key==EKeys::SpaceBar||UICGameUserSettings::IsGamepadAcceptKey(Key);
    const bool Back=Key==EKeys::Escape||Key==EKeys::Equals||UICGameUserSettings::IsGamepadBackKey(Key);
    if(!bShowingDetails)
    {
        if(Left||(Up&&SelectedIndex==0))return false;
        if(Up||Down)SelectQuest(FMath::Clamp(SelectedIndex+(Down?1:-1),0,FMath::Max(0,QuestIDs.Num()-1)));
        else if((Accept||Right)&&!Repeat)OpenQuest(SelectedQuest);else if(!Accept&&!Right)return false;
        return true;
    }
    auto* Detail=CastChecked<UICQuestDetailWidget>(GetWidgetFromName(TEXT("QuestDetail")));
    if(Back){if(!Repeat)BackToList();return true;}
    if(bReadingDetails)
    {if(Up||Down)Detail->Scroll(Down?72:-72);else if(Right||Accept)bReadingDetails=false;else if(Left)BackToList();else return false;}
    else if(Up){if(ActionIndex>=2)--ActionIndex;else bReadingDetails=true;}
    else if(Down)ActionIndex=FMath::Min(3,FMath::Max(2,ActionIndex+1));
    else if(Left||Right){if(ActionIndex<2)ActionIndex=Right?1:0;}
    else if(Accept&&!Repeat)
    {
        const TCHAR* Names[]={TEXT("BTN_Abandon"),TEXT("BTN_Start"),TEXT("BTN_ToggleGuide"),TEXT("BTN_Back")};auto* B=CastChecked<UButton>(Detail->GetWidgetFromName(Names[ActionIndex]));if(B->GetIsEnabled())B->OnClicked.Broadcast();
    }
    else if(!Accept)return false;
    RefreshSelection();return true;
}
