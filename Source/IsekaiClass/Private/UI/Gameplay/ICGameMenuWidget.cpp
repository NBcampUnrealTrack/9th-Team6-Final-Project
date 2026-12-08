#include "UI/Gameplay/ICGameMenuWidget.h"
#include "Settings/ICGameUserSettings.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICInputPresentation.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "Core/Controller/ICPlayerController.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Gameplay/ICPartyMenuWidget.h"
#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Quest/ICQuestMenuWidget.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "UI/Codex/ICNPCDirectoryWidget.h"
#include "UI/Framework/ICText.h"
#include "Components/Border.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Engine/GameInstance.h"

const TArray<FName>& UICGameMenuWidget::Tabs()
{
    static const TArray<FName> Names = {TEXT("Party"), TEXT("Inventory"), TEXT("Quest"), TEXT("Codex"), TEXT("NPC"), TEXT("Mastery"), TEXT("Settings")};
    return Names;
}

void UICGameMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);
    for (int32 Index = 0; Index < Tabs().Num(); ++Index)
        if (auto* Button = Cast<UButton>(GetWidgetFromName(FName(*(TEXT("TAB_") + Tabs()[Index].ToString())))))
        {
            FScriptDelegate Click;
            Click.BindUFunction(this, Tabs()[Index]);
            Button->OnClicked.AddUnique(Click);
        }
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Resume")))) Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Resume);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Save")))) Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Save);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Load")))) Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Load);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_GameSettings")))) Button->OnClicked.AddUniqueDynamic(this, &ThisClass::GameSettings);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_ReturnToTitle")))) Button->OnClicked.AddUniqueDynamic(this, &ThisClass::ReturnToTitle);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Quit")))) Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Quit);
    if(auto* Content=Cast<UICCodexMenuWidget>(GetWidgetFromName(TEXT("CodexContent"))))Content->OnNavigationChanged.AddUniqueDynamic(this,&ThisClass::CodexNavigationChanged);
    if(auto* Content=Cast<UICNPCDirectoryWidget>(GetWidgetFromName(TEXT("NPCContent"))))Content->OnNavigationChanged.AddUniqueDynamic(this,&ThisClass::NPCNavigationChanged);
    if(auto* Content=Cast<UICInventoryMenuWidget>(GetWidgetFromName(TEXT("InventoryContent"))))Content->OnNavigationChanged.AddUniqueDynamic(this,&ThisClass::InventoryNavigationChanged);
    SelectTab(SelectedTab);
}

bool UICGameMenuWidget::SelectTab(FName Tab)
{
    if(auto* Inventory=Cast<UICInventoryMenuWidget>(GetWidgetFromName(TEXT("InventoryContent")));Inventory&&Inventory->IsBusy())return false;
    if(auto* Content=Cast<UICCodexMenuWidget>(GetWidgetFromName(TEXT("CodexContent")));Content&&Content->IsModalOpen())return false;
    if(auto* Content=Cast<UICNPCDirectoryWidget>(GetWidgetFromName(TEXT("NPCContent")));Content&&Content->IsModalOpen())return false;
    if (!Tabs().Contains(Tab)) return false;
    auto* Pages = Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("MenuPages")));
    auto* Page = GetWidgetFromName(FName(*(TEXT("Page_") + Tab.ToString())));
    const int32 Index = Pages && Page ? Pages->GetChildIndex(Page) : INDEX_NONE;
    if (Index == INDEX_NONE || !Pages || Index >= Pages->GetNumWidgets()) return false;
    SelectedTab = Tab;
    NavigationArea=1;SettingsActionIndex=0;
    Pages->SetActiveWidgetIndex(Index);
    for (const FName Name : Tabs())
        if (auto* Button = Cast<UButton>(GetWidgetFromName(FName(*(TEXT("TAB_") + Name.ToString())))))
            ICUITheme::SetSelected(Button,Name==Tab);
    if(auto* Party=Cast<UICPartyMenuWidget>(GetWidgetFromName(TEXT("PartyContent"))))Party->RefreshParty();
    if(Tab==TEXT("Inventory"))if(auto* Inventory=Cast<UICInventoryMenuWidget>(GetWidgetFromName(TEXT("InventoryContent"))))Inventory->Activate();
    if(Tab==TEXT("Quest"))if(auto* Quests=Cast<UICQuestMenuWidget>(GetWidgetFromName(TEXT("QuestContent"))))Quests->Activate();
    if(Tab==TEXT("Codex"))if(auto* Content=Cast<UICCodexMenuWidget>(GetWidgetFromName(TEXT("CodexContent"))))Content->Activate();
    if(Tab==TEXT("NPC"))if(auto* Content=Cast<UICNPCDirectoryWidget>(GetWidgetFromName(TEXT("NPCContent"))))Content->Activate();
    if(Tab==TEXT("Mastery"))RefreshMastery();
    RefreshNavigation();
    if(GetOwningPlayer()&&(HasAnyUserFocus()||HasFocusedDescendants()))SetUserFocus(GetOwningPlayer());
    return true;
}

void UICGameMenuWidget::SetSessionPresentation(const FString& Menu, const FText& Message)
{
    // Keep the selected tab and action while the separate options screen is open.
    if(Menu==TEXT("Settings"))return;
    if (LastSessionMenu != Menu)
    {
        SelectTab(Menu == TEXT("Confirm") || Menu == TEXT("Quit") || Menu == TEXT("MenuSettings")
            ? FName(TEXT("Settings")) : FName(*Menu));
        LastSessionMenu = Menu;
    }
    const bool Confirm = Menu == TEXT("Confirm");
    const bool Exit = Menu == TEXT("Quit");
    if (auto* TabsWidget = GetWidgetFromName(TEXT("MenuTabs")))
        TabsWidget->SetVisibility(Confirm || Exit ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    if (auto* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SessionMessage"))))
    {
        Text->SetText(Message);
        Text->SetVisibility(Confirm || Exit ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    }
    for (const auto* Name : {TEXT("BTN_Save"), TEXT("BTN_Load"), TEXT("BTN_GameSettings")})
        if (auto* Button = GetWidgetFromName(Name)) Button->SetVisibility(Confirm ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    if (auto* Button = GetWidgetFromName(TEXT("BTN_ReturnToTitle")))
        Button->SetVisibility(Confirm || Exit ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Resume"))))
        if (auto* Caption = Cast<UTextBlock>(Button->GetContent()))
            Caption->SetText(ICFrontendLayout::Text(Confirm ? TEXT("Accept") : Exit ? TEXT("Back") : TEXT("Resume")));
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Quit"))))
        if (auto* Caption = Cast<UTextBlock>(Button->GetContent()))
            Caption->SetText(ICFrontendLayout::Text(Confirm ? TEXT("Back") : Exit ? TEXT("QuitWithoutSave") : TEXT("Quit")));
    RefreshNavigation();
}

void UICGameMenuWidget::RefreshNavigation()
{
    auto* Inventory=SelectedTab==TEXT("Inventory")?Cast<UICInventoryMenuWidget>(GetWidgetFromName(TEXT("InventoryContent"))):nullptr;
    auto* CodexContent=SelectedTab==TEXT("Codex")?Cast<UICCodexMenuWidget>(GetWidgetFromName(TEXT("CodexContent"))):nullptr;
    auto* NPCContent=SelectedTab==TEXT("NPC")?Cast<UICNPCDirectoryWidget>(GetWidgetFromName(TEXT("NPCContent"))):nullptr;
    if(auto* TabsWidget=GetWidgetFromName(TEXT("MenuTabs")))TabsWidget->SetIsEnabled((!Inventory||!Inventory->IsBusy())&&(!CodexContent||!CodexContent->IsModalOpen())&&(!NPCContent||!NPCContent->IsModalOpen()));
    TArray<UButton*> Actions;
    for(const auto* Name:{TEXT("BTN_Resume"),TEXT("BTN_Save"),TEXT("BTN_Load"),TEXT("BTN_GameSettings"),TEXT("BTN_ReturnToTitle"),TEXT("BTN_Quit")})
        if(auto* Button=Cast<UButton>(GetWidgetFromName(Name));Button&&Button->IsVisible()&&Button->GetIsEnabled())Actions.Add(Button);
    SettingsActionIndex=FMath::Clamp(SettingsActionIndex,0,FMath::Max(0,Actions.Num()-1));
    for(int32 Index=0;Index<Actions.Num();++Index)ICUITheme::SetSelected(Actions[Index],SelectedTab==TEXT("Settings")&&NavigationArea==1&&Index==SettingsActionIndex);
    FText Hint;
    if(NavigationArea==0)Hint=NSLOCTEXT("ICParty","TabsHint","A / D  탭 이동     S / G  열기     ESC  닫기");
    else if(SelectedTab==TEXT("Party")&&NavigationArea==2)Hint=NSLOCTEXT("ICParty","StoryHint","W / S  이야기 스크롤     A  인물 목록     D  상단 탭     ESC  닫기");
    else if(SelectedTab==TEXT("Party"))Hint=NSLOCTEXT("ICParty","PartyHint","W / S  인물 선택     D  이야기 읽기     A  상단 탭     ESC  닫기");
    else if(SelectedTab==TEXT("Settings"))Hint=NSLOCTEXT("ICParty","SettingsHint","W / S  버튼 이동     G / F  선택     A / D  상단 탭     ESC  닫기");
    else if(Inventory)Hint=Inventory->NavigationHint();
    else if(SelectedTab==TEXT("Quest")){if(auto* Quests=Cast<UICQuestMenuWidget>(GetWidgetFromName(TEXT("QuestContent"))))Hint=Quests->NavigationHint();}
    else if(CodexContent)Hint=CodexContent->NavigationHint();
    else if(NPCContent)Hint=FText::Format(FText::AsCultureInvariant(TEXT("Q / E · {0}    A / D · NPC    F · {1}")),ICText::Get(TEXT("SystemAllRegions")),ICText::Get(TEXT("Menu_Confirm")));
    else Hint=NSLOCTEXT("ICParty","EmptyHint","A / D  상단 탭     ESC  닫기");
    FText PadHint;
    if(NavigationArea==0)PadHint=NSLOCTEXT("ICParty","PadTabsHint","← / → 또는 LB / RB 탭 이동   ·   ↓ / {Accept} 열기   ·   {Back} 닫기");
    else if(SelectedTab==TEXT("Party")&&NavigationArea==2)PadHint=NSLOCTEXT("ICParty","PadStoryHint","↑ / ↓ 이야기 스크롤   ·   ← 인물 목록   ·   LB / RB 탭 이동   ·   {Back} 닫기");
    else if(SelectedTab==TEXT("Party"))PadHint=NSLOCTEXT("ICParty","PadPartyHint","↑ / ↓ 인물 선택   ·   → 이야기 읽기   ·   LB / RB 탭 이동   ·   {Back} 닫기");
    else if(SelectedTab==TEXT("Settings"))PadHint=NSLOCTEXT("ICParty","PadSettingsHint","↑ / ↓ 버튼 이동   ·   {Accept} 선택   ·   LB / RB 탭 이동   ·   {Back} 닫기");
    else if(Inventory)PadHint=Inventory->NavigationHint(true);
    else if(SelectedTab==TEXT("Quest")){if(auto* Quests=Cast<UICQuestMenuWidget>(GetWidgetFromName(TEXT("QuestContent"))))PadHint=Quests->NavigationHint(true);}
    else if(CodexContent)PadHint=CodexContent->NavigationHint(true);
    else if(NPCContent)PadHint=FText::Format(FText::AsCultureInvariant(TEXT("LT / RT · {0}    ← / → · NPC    {1} · {2}")),ICText::Get(TEXT("SystemAllRegions")),FText::AsCultureInvariant(TEXT("{Accept}")),ICText::Get(TEXT("Menu_Confirm")));
    else PadHint=NSLOCTEXT("ICParty","PadEmptyHint","LB / RB 탭 이동   ·   {Back} 닫기");
    ICInputPresentation::SetHint(Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_Navigation"))),Cast<AICPlayerController>(GetOwningPlayer()),Hint,PadHint);
    if(auto* Body=Cast<UBorder>(GetWidgetFromName(TEXT("MenuContent"))))Body->SetBrushColor(
        NavigationArea==2?FLinearColor(.055f,.067f,.085f):FLinearColor(.025f,.038f,.06f));
}

void UICGameMenuWidget::CodexNavigationChanged()
{if(SelectedTab==TEXT("Codex")){NavigationArea=1;RefreshNavigation();}}
void UICGameMenuWidget::InventoryNavigationChanged()
{if(SelectedTab==TEXT("Inventory")){NavigationArea=1;RefreshNavigation();}}
void UICGameMenuWidget::NPCNavigationChanged()
{if(SelectedTab==TEXT("NPC")){NavigationArea=1;RefreshNavigation();}}

void UICGameMenuWidget::MoveTab(int32 Direction)
{
    const auto& Names=Tabs();const int32 Current=FMath::Max(0,Names.IndexOfByKey(SelectedTab));
    for(int32 Step=1;Step<=Names.Num();++Step)
    {
        const int32 Index=(Current+(Direction>0?Step:Names.Num()-Step))%Names.Num();
        if(GetWidgetFromName(FName(*(TEXT("TAB_")+Names[Index].ToString())))&&SelectTab(Names[Index]))return;
    }
}

bool UICGameMenuWidget::HandleMenuKey(FKey Key,bool bRepeat)
{
    if(SelectedTab==TEXT("NPC"))
        if(const auto* NPC=Cast<UICNPCDirectoryWidget>(GetWidgetFromName(TEXT("NPCContent")));NPC&&NPC->IsRegionChoiceOpen())return false;
    if(Key==EKeys::Gamepad_LeftShoulder||Key==EKeys::Gamepad_RightShoulder)
    {
        const auto* Inventory=Cast<UICInventoryMenuWidget>(GetWidgetFromName(TEXT("InventoryContent")));
        const auto* Codex=Cast<UICCodexMenuWidget>(GetWidgetFromName(TEXT("CodexContent")));
        const auto* NPCContent=Cast<UICNPCDirectoryWidget>(GetWidgetFromName(TEXT("NPCContent")));
        if((Inventory&&Inventory->IsBusy())||(Codex&&Codex->IsModalOpen())||(NPCContent&&NPCContent->IsModalOpen()))return true;
        if(auto* TabBar=GetWidgetFromName(TEXT("MenuTabs"));TabBar&&TabBar->IsVisible()&&!bRepeat)
            MoveTab(Key==EKeys::Gamepad_RightShoulder?1:-1);
        return true;
    }
    auto* CodexContent=SelectedTab==TEXT("Codex")?Cast<UICCodexMenuWidget>(GetWidgetFromName(TEXT("CodexContent"))):nullptr;
    if(CodexContent&&(NavigationArea!=0||CodexContent->IsModalOpen()))
    {
        if(CodexContent->IsModalOpen())NavigationArea=1;
        if(CodexContent->HandleMenuKey(Key,bRepeat)){RefreshNavigation();return true;}
    }
    auto* NPCContent=SelectedTab==TEXT("NPC")?Cast<UICNPCDirectoryWidget>(GetWidgetFromName(TEXT("NPCContent"))):nullptr;
    if(NPCContent&&(NavigationArea!=0||NPCContent->IsModalOpen()))
    {
        if(NPCContent->IsModalOpen())NavigationArea=1;
        if(NPCContent->HandleMenuKey(Key,bRepeat)){RefreshNavigation();return true;}
    }
    auto* Inventory=SelectedTab==TEXT("Inventory")?Cast<UICInventoryMenuWidget>(GetWidgetFromName(TEXT("InventoryContent"))):nullptr;
    if(Inventory&&(NavigationArea!=0||Inventory->IsBusy()))
    {
        if(Inventory->HandleMenuKey(Key,bRepeat)){RefreshNavigation();return true;}
    }
    auto* Quests=SelectedTab==TEXT("Quest")?Cast<UICQuestMenuWidget>(GetWidgetFromName(TEXT("QuestContent"))):nullptr;
    if(Quests&&(NavigationArea!=0||Quests->bShowingDetails))
    {
        if(Quests->bShowingDetails)NavigationArea=1;
        if(Quests->HandleMenuKey(Key,bRepeat)){RefreshNavigation();return true;}
    }
    const bool Up=Key==EKeys::W||Key==EKeys::Up||Key==EKeys::Gamepad_DPad_Up;
    const bool Down=Key==EKeys::S||Key==EKeys::Down||Key==EKeys::Gamepad_DPad_Down;
    const bool Left=Key==EKeys::A||Key==EKeys::Left||Key==EKeys::Gamepad_DPad_Left;
    const bool Right=Key==EKeys::D||Key==EKeys::Right||Key==EKeys::Gamepad_DPad_Right;
    const bool Accept=(Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)||Key==EKeys::SpaceBar||UICGameUserSettings::IsGamepadAcceptKey(Key);
    if(!Up&&!Down&&!Left&&!Right&&!Accept)return false;
    auto* TabsWidget=GetWidgetFromName(TEXT("MenuTabs"));const bool TabsVisible=!TabsWidget||TabsWidget->IsVisible();
    if(!TabsVisible)NavigationArea=1;
    if(NavigationArea==0)
    {
        if(Left||Right){MoveTab(Right?1:-1);NavigationArea=0;}
        else if(Down||Accept)NavigationArea=1;
    }
    else if(SelectedTab==TEXT("Party"))
    {
        auto* Party=Cast<UICPartyMenuWidget>(GetWidgetFromName(TEXT("PartyContent")));
        if(NavigationArea==2)
        {if(Left)NavigationArea=1;else if(Right)NavigationArea=0;else if(Up||Down){if(Party)Party->ScrollStory(Down?72:-72);}}
        else if(Left||(Up&&Party&&Party->SelectedIndex<=0))NavigationArea=0;
        else if(Right)NavigationArea=2;
        else if(Party&&(Up||Down))Party->MoveSelection(Down?1:-1);
    }
    else if(SelectedTab==TEXT("Settings"))
    {
        TArray<UButton*> Actions;
        for(const auto* Name:{TEXT("BTN_Resume"),TEXT("BTN_Save"),TEXT("BTN_Load"),TEXT("BTN_GameSettings"),TEXT("BTN_ReturnToTitle"),TEXT("BTN_Quit")})
            if(auto* Button=Cast<UButton>(GetWidgetFromName(Name));Button&&Button->IsVisible()&&Button->GetIsEnabled())Actions.Add(Button);
        if(TabsVisible&&(Left||Right||(Up&&SettingsActionIndex==0)))NavigationArea=0;
        else if(Up||Down)SettingsActionIndex=FMath::Clamp(SettingsActionIndex+(Down?1:-1),0,FMath::Max(0,Actions.Num()-1));
        else if(Accept&&!bRepeat&&Actions.IsValidIndex(SettingsActionIndex))Actions[SettingsActionIndex]->OnClicked.Broadcast();
    }
    else if(SelectedTab==TEXT("Mastery"))
    {
        if(Left||Right)NavigationArea=0;
        else if(auto* Scroll=Cast<UScrollBox>(GetWidgetFromName(TEXT("MasteryScroll")));Scroll&&(Up||Down))
            Scroll->SetScrollOffset(FMath::Max(0.f,Scroll->GetScrollOffset()+(Down?110.f:-110.f)));
    }
    else if(Inventory)NavigationArea=0;
    else if(Quests)NavigationArea=0;
    else if(CodexContent)NavigationArea=0;
    else if(NPCContent&&Up)NavigationArea=0;
    else if(Left||Right||Up)NavigationArea=0;
    RefreshNavigation();return true;
}

FReply UICGameMenuWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    return HandleMenuKey(Event.GetKey(),Event.IsRepeat())?FReply::Handled():Super::NativeOnPreviewKeyDown(Geometry,Event);
}

FReply UICGameMenuWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if(HandleMenuKey(Event.GetKey(),Event.IsRepeat()))return FReply::Handled();
    if (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::Equals || UICGameUserSettings::IsGamepadBackKey(Event.GetKey()))
    {
        if (!Event.IsRepeat())
        {
            if (OnBackRequested.IsBound()) OnBackRequested.Broadcast();
            else Resume();
        }
        return FReply::Handled();
    }
    return Super::NativeOnKeyDown(Geometry, Event);
}

void UICGameMenuWidget::Party() { SelectTab(TEXT("Party")); }
void UICGameMenuWidget::Inventory() { SelectTab(TEXT("Inventory")); }
void UICGameMenuWidget::Quest() { SelectTab(TEXT("Quest")); }
void UICGameMenuWidget::Codex() { SelectTab(TEXT("Codex")); }
void UICGameMenuWidget::NPC() { SelectTab(TEXT("NPC")); }
void UICGameMenuWidget::Mastery() { SelectTab(TEXT("Mastery")); }

void UICGameMenuWidget::RefreshMastery()
{
    auto* List=Cast<UVerticalBox>(GetWidgetFromName(TEXT("MasteryList")));
    const auto* Mastery=GetGameInstance()?GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>():nullptr;
    const auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_LifeMastery.DT_IC_LifeMastery"));
    if(!List||!Mastery||!Table||Table->GetRowStruct()!=FICLifeMasteryRow::StaticStruct())return;
    List->ClearChildren();
    TArray<FName> Tracks;
    for(const auto& Entry:Table->GetRowMap())
    {
        const FName Track=reinterpret_cast<const FICLifeMasteryRow*>(Entry.Value)->Track;
        if(Track!=TEXT("alchemy"))Tracks.AddUnique(Track);
    }
    Tracks.Sort(FNameLexicalLess());
    for(FName Track:Tracks)
    {
        const auto Current=Mastery->GetMastery(Track);const int32 XP=Mastery->GetExperience(Track);
        const auto* Next=Table->FindRow<FICLifeMasteryRow>(FName(*FString::Printf(TEXT("%s_%02d"),*Track.ToString(),Current.Level+1)),TEXT("Mastery menu"),false);
        auto* Row=ICWidgetTemplates::Create(this,TEXT("WBP_IC_MasteryRow"));
        if(!Row)continue;
        if(auto* Text=Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("MasteryName"))))
            Text->SetText(FText::Format(ICFrontendLayout::Text(TEXT("MasteryMenuRow")),
                ICFrontendLayout::Text(*(TEXT("MasteryTrack_")+Track.ToString())),FText::AsNumber(Current.Level),FText::AsNumber(XP)));
        if(auto* Bar=Cast<UProgressBar>(Row->GetWidgetFromName(TEXT("MasteryProgress"))))
            Bar->SetPercent(Next?FMath::Clamp(float(XP-Current.RequiresXP)/FMath::Max(1,Next->RequiresXP-Current.RequiresXP),0.f,1.f):1.f);
        if(auto* Detail=Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("MasteryDetail"))))
            Detail->SetText(Next?FText::Format(ICFrontendLayout::Text(TEXT("MasteryMenuNext")),FText::AsNumber(FMath::Max(0,Next->RequiresXP-XP)),FText::AsNumber(Next->RequiresXP)):
                ICFrontendLayout::Text(TEXT("MasteryMenuMax")));
        List->AddChildToVerticalBox(Row)->SetPadding(FMargin(0,12,0,14));
    }
}
void UICGameMenuWidget::Settings() { SelectTab(TEXT("Settings")); }
void UICGameMenuWidget::Resume() { if (OnResumeRequested.IsBound()) OnResumeRequested.Broadcast(); else SetVisibility(ESlateVisibility::Collapsed); }
void UICGameMenuWidget::Save() { OnSaveRequested.Broadcast(); }
void UICGameMenuWidget::Load() { OnLoadRequested.Broadcast(); }
void UICGameMenuWidget::GameSettings() { OnGameSettingsRequested.Broadcast(); }
void UICGameMenuWidget::Quit() { OnQuitRequested.Broadcast(); }
void UICGameMenuWidget::ReturnToTitle() { OnReturnToTitleRequested.Broadcast(); }
