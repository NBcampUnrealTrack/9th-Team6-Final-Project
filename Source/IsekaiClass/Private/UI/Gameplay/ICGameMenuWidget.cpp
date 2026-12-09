#include "UI/Gameplay/ICGameMenuWidget.h"
#include "Settings/ICGameUserSettings.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "Core/Controller/ICPlayerController.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Gameplay/ICPartyMenuWidget.h"
#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Quest/ICQuestMenuWidget.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "UI/Codex/ICNPCDirectoryWidget.h"
#include "UI/Framework/ICText.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Engine/GameInstance.h"

namespace
{
UTextBlock* TabCaption(UWidget* Widget)
{
    if (auto* Text = Cast<UTextBlock>(Widget)) return Text;
    if (auto* Panel = Cast<UPanelWidget>(Widget))
        for (auto* Child : Panel->GetAllChildren())
            if (auto* Text = TabCaption(Child)) return Text;
    return nullptr;
}
}

const TArray<FName>& UICGameMenuWidget::Tabs()
{
    static const TArray<FName> Names = {TEXT("Party"), TEXT("Inventory"), TEXT("Quest"), TEXT("Codex"), TEXT("NPC"), TEXT("Mastery"), TEXT("Settings")};
    return Names;
}

void UICGameMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);
    if (auto* Card = Cast<UBorder>(GetWidgetFromName(TEXT("MenuCard"))))
    {
        if (auto* CardSlot = Cast<UCanvasPanelSlot>(Card->Slot)) WatercolorCardLayout = CardSlot->GetLayout();
        WatercolorCardPadding = Card->GetPadding();
        WatercolorCardBrush = Card->Background;
        WatercolorCardTint = Card->GetBrushColor();
    }
    if (auto* Dim = Cast<UBorder>(GetWidgetFromName(TEXT("MenuDim")))) WatercolorDimTint = Dim->GetBrushColor();
    if (auto* Close = Cast<UButton>(GetWidgetFromName(TEXT("PartyMenuClose"))))
    {
        AuthoredCloseTranslation = Close->GetRenderTransform().Translation;
        Close->OnClicked.AddUniqueDynamic(this, &ThisClass::Resume);
    }
    if (auto* NPCButton = GetWidgetFromName(TEXT("TAB_NPC")))
        if (auto* Caption = TabCaption(NPCButton)) Caption->SetText(ICText::Get(TEXT("PartySkillsLabel")));
    OriginalTabStyles.SetNum(Tabs().Num());
    for (int32 Index = 0; Index < Tabs().Num(); ++Index)
        if (auto* Button = Cast<UButton>(GetWidgetFromName(FName(*(TEXT("TAB_") + Tabs()[Index].ToString())))))
        {
            OriginalTabStyles[Index] = Button->GetStyle();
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

void UICGameMenuWidget::ApplyPartyAppearance(bool bShow)
{
    auto* Card = Cast<UBorder>(GetWidgetFromName(TEXT("MenuCard")));
    auto* Dim = Cast<UBorder>(GetWidgetFromName(TEXT("MenuDim")));
    auto* CardSlot = Card ? Cast<UCanvasPanelSlot>(Card->Slot) : nullptr;
    if (!Card || !Dim || !CardSlot) return;
    bPartyAppearance = bShow;
    if (auto* Blur = GetWidgetFromName(TEXT("PartyMenuBlur")))
        Blur->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (auto* Close = GetWidgetFromName(TEXT("PartyMenuClose")))
        Close->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (auto* TabStrip = Cast<UBorder>(GetWidgetFromName(TEXT("MenuTabStrip"))))
        TabStrip->SetBrushColor(bShow ? FLinearColor::White : FLinearColor::Transparent);
    if (bShow)
    {
        Card->SetBrush(WatercolorCardBrush);
        Card->SetBrushColor(WatercolorCardTint);
        Card->SetPadding(WatercolorCardPadding);
        CardSlot->SetLayout(WatercolorCardLayout);
        Dim->SetBrushColor(WatercolorDimTint);
    }
    else
    {
        Card->SetBrush(FSlateColorBrush(FLinearColor::White));
        Card->SetBrushColor(FLinearColor(.018f, .027f, .044f));
        Card->SetPadding(FMargin(28));
        CardSlot->SetAnchors(FAnchors(0, 0, 1, 1));
        CardSlot->SetOffsets(FMargin(64, 40, 64, 40));
        Dim->SetBrushColor(FLinearColor(0, 0, 0, .45f));
    }
    for (const auto* Name : {TEXT("TXT_MenuTitle"), TEXT("MenuHeaderRule")})
        if (auto* Widget = GetWidgetFromName(Name)) Widget->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    for (int32 Index = 0; Index < Tabs().Num(); ++Index)
        if (auto* Button = Cast<UButton>(GetWidgetFromName(FName(*(TEXT("TAB_") + Tabs()[Index].ToString())))))
        {
            const bool bSelected = Tabs()[Index] == SelectedTab;
            if (bShow)
            {
                auto Style = Button->GetStyle();
                const FLinearColor Fill = bSelected ? FLinearColor(.66f, .50f, .84f) : FLinearColor(.80f, .69f, .91f, .26f);
                Style.Normal = FSlateRoundedBoxBrush(Fill);
                Style.Hovered = FSlateRoundedBoxBrush(FLinearColor(.72f, .58f, .87f));
                Style.Pressed = FSlateRoundedBoxBrush(FLinearColor(.61f, .46f, .80f));
                Style.NormalPadding = FMargin(6, 7);
                Style.PressedPadding = FMargin(6, 8, 6, 6);
                Button->SetStyle(Style);
            }
            else if (OriginalTabStyles.IsValidIndex(Index))
            {
                Button->SetStyle(OriginalTabStyles[Index]);
                ICUITheme::SetSelected(Button, bSelected);
            }
            if (auto* Contents = Cast<UHorizontalBox>(Button->GetContent()))
                if (Contents->GetChildrenCount() > 1) Contents->GetChildAt(0)->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
            if (auto* Label = TabCaption(Button))
            {
                if (Tabs()[Index] == TEXT("Inventory")) Label->SetText(bShow ? ICText::Get(TEXT("PartyMenuBag")) : ICFrontendLayout::Text(TEXT("Inventory")));
                if (Tabs()[Index] == TEXT("Settings")) Label->SetText(bShow ? ICText::Get(TEXT("PartyMenuMenu")) : ICFrontendLayout::Text(TEXT("Settings")));
                Label->SetFont(ICFrontendLayout::Font(bShow && bSelected ? 24 : 16, bShow && bSelected));
                Label->SetColorAndOpacity(bShow ? FLinearColor(.048f,.038f,.11f) : FLinearColor(.91f,.93f,.97f));
            }
        }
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
    ApplyPartyAppearance(Tab==TEXT("Party")||Tab==TEXT("Inventory"));
    if (auto* Close = GetWidgetFromName(TEXT("PartyMenuClose")))
        Close->SetRenderTranslation(AuthoredCloseTranslation + (Tab == TEXT("Party") ? PartyCloseOffset : FVector2D::ZeroVector));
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
    for (const auto* Name : {TEXT("MenuTabs"), TEXT("MenuTabStrip")})
        if (auto* TabsWidget = GetWidgetFromName(Name))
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
    if(auto* Body=Cast<UBorder>(GetWidgetFromName(TEXT("MenuContent"))))Body->SetBrushColor(
        bPartyAppearance ? FLinearColor::Transparent : FLinearColor(.025f,.038f,.06f));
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
    auto* PartyContent = SelectedTab == TEXT("Party") ? Cast<UICPartyMenuWidget>(GetWidgetFromName(TEXT("PartyContent"))) : nullptr;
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
    else if(PartyContent)
    {
        if(Up)NavigationArea=0;
        else if((Left||Right)&&!bRepeat)PartyContent->MoveSelection(Right?1:-1);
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
