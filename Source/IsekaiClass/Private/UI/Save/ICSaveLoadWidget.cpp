// 저장·불러오기 슬롯 목록과 선택을 관리하는 화면입니다.
// 세이브 메타데이터와 미리보기를 보여 주고 확정한 슬롯을 저장 시스템에 전달합니다.

#include "UI/Save/ICSaveLoadWidget.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICInputPresentation.h"
#include "Blueprint/WidgetTree.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "UI/Save/ICSaveSlotWidget.h"
#include "UI/Save/ICLoadConfirmWidget.h"
#include "UI/Save/ICSavePreviewHelpers.h"
#include "Core/Controller/ICPlayerController.h"
#include "Save/ICSaveSubsystem.h"
#include "Debug/ICLog.h"
#include "Engine/LocalPlayer.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "HAL/PlatformTime.h"

UICSaveSubsystem* UICSaveLoadWidget::GetSaves() const
{
    IC_TRACE_FUNCTION();
    const auto* PC=Cast<AICPlayerController>(GetOwningPlayer());return PC?PC->GetSaves():nullptr;
}
void UICSaveLoadWidget::NativeOnInitialized()
{
    IC_TRACE_FUNCTION();Super::NativeOnInitialized();SetIsFocusable(true);
    if(IC_SaveLoad_Load)IC_SaveLoad_Load->OnClicked.AddUniqueDynamic(this,&ThisClass::HandleLoadClicked);
    if(IC_SaveLoad_Save)IC_SaveLoad_Save->OnClicked.AddUniqueDynamic(this,&ThisClass::HandleSaveClicked);
    if(IC_SaveLoad_Delete)IC_SaveLoad_Delete->OnClicked.AddUniqueDynamic(this,&ThisClass::HandleDeleteClicked);
    if(IC_SaveLoad_Close)IC_SaveLoad_Close->OnClicked.AddUniqueDynamic(this,&ThisClass::HandleCloseClicked);
    // Older serialized hidden buttons referenced removed string-table keys.
    const TPair<UButton*,FText> Actions[]={
        {IC_SaveLoad_Save,NSLOCTEXT("ICSaveUI","SaveAction","저장")},
        {IC_SaveLoad_Load,NSLOCTEXT("ICSaveUI","LoadAction","불러오기")},
        {IC_SaveLoad_Delete,NSLOCTEXT("ICSaveUI","DeleteAction","삭제")},
        {IC_SaveLoad_Close,NSLOCTEXT("ICSaveUI","CloseAction","닫기")}};
    for(const auto& Action:Actions)if(Action.Key)
        if(auto* Label=Cast<UTextBlock>(Action.Key->GetContent()))Label->SetText(Action.Value);
}
void UICSaveLoadWidget::Configure(bool bInAllowSave,TSoftObjectPtr<UWorld> InGameplayMap)
{
    IC_TRACE_FUNCTION();bAllowSave=bInAllowSave;GameplayMap=InGameplayMap;
}
void UICSaveLoadWidget::NativeConstruct()
{
    IC_TRACE_FUNCTION();Super::NativeConstruct();bClosing=false;SetIsEnabled(true);
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if(!PC){SetNotice(ICText::Get(TEXT("Native_6fd24890b13a")));return;}
    PC->OnMenuChanged.AddUniqueDynamic(this,&ThisClass::HandleMenuChanged);
    PC->OnNoticeChanged.AddUniqueDynamic(this,&ThisClass::HandleNoticeChanged);
    PC->OnSaveSessionChanged.AddUniqueDynamic(this,&ThisClass::RefreshSlots);
    if(auto* Saves=GetSaves())
    {
        Saves->OnSaveStarted.AddUniqueDynamic(this,&ThisClass::HandleSaveStarted);
        Saves->OnSaveFinished.AddUniqueDynamic(this,&ThisClass::HandleSaveFinished);
    }
    PC->SetSessionGameplayMap(GameplayMap);
    const FString Mode=PC->GetSessionMenu();
    if(Mode!=TEXT("Save")&&Mode!=TEXT("Load"))
    {if(bAllowSave)PC->OpenSaveMenu();else PC->OpenLoadMenu();}
    else PC->RefreshSaveSlots();
    HandleMenuChanged(PC->Menu);HandleNoticeChanged(PC->Notice);
    ICInputPresentation::SetHint(Cast<UTextBlock>(GetWidgetFromName(TEXT("SaveHelp"))),PC,
        NSLOCTEXT("ICSaveUI","MouseKeyboardControls","클릭 / W·S / ↑·↓ 선택   ·   F / Enter 확인   ·   Delete 삭제   ·   Esc 뒤로"),
        NSLOCTEXT("ICSaveUI","GamepadControls","방향키 / LS 선택   ·   {Accept} 확인   ·   {FaceTop} 삭제   ·   {Back} 뒤로"));
    UE_LOG(LogICUI,Log,TEXT("[SaveUI.Opened] Widget=%s SessionMenu=%s"),*GetName(),*PC->GetSessionMenu());
}
void UICSaveLoadWidget::NativeDestruct()
{
    IC_TRACE_FUNCTION();
    if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))
    {
        PC->OnMenuChanged.RemoveDynamic(this,&ThisClass::HandleMenuChanged);
        PC->OnNoticeChanged.RemoveDynamic(this,&ThisClass::HandleNoticeChanged);
        PC->OnSaveSessionChanged.RemoveDynamic(this,&ThisClass::RefreshSlots);
    }
    if(auto* Saves=GetSaves())
    {
        Saves->OnSaveStarted.RemoveDynamic(this,&ThisClass::HandleSaveStarted);
        Saves->OnSaveFinished.RemoveDynamic(this,&ThisClass::HandleSaveFinished);
    }
    CloseConfirmScreen();
    for (const auto& Row : SlotRows)
    {
        Row->OnSlotPicked.RemoveDynamic(this, &ThisClass::HandleSlotPicked);
        Row->Configure(INDEX_NONE, FText::GetEmpty());
    }
    if (IC_SaveLoad_Carousel) IC_SaveLoad_Carousel->ClearChildren();
    else if (IC_SaveLoad_SlotList) IC_SaveLoad_SlotList->ClearChildren();
    SlotRows.Reset();Super::NativeDestruct();
}
FReply UICSaveLoadWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& KeyEvent)
{
    IC_TRACE_FUNCTION();
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!PC)return Super::NativeOnPreviewKeyDown(Geometry,KeyEvent);
    const FKey Key=UICGameUserSettings::MenuKey(KeyEvent.GetKey());
    if(Key==EKeys::Escape){if(!KeyEvent.IsRepeat())HandleCloseClicked();return FReply::Handled();}
    if(!GetIsEnabled()||PC->Menu==TEXT("Confirm")||(GetSaves()&&GetSaves()->bSaving))return FReply::Handled();
    if(Key==EKeys::W||Key==EKeys::Up||Key==EKeys::S||Key==EKeys::Down||Key==EKeys::A||Key==EKeys::Left||Key==EKeys::D||Key==EKeys::Right)
    {
        TArray<int32> Slots;
        const bool SaveMode=PC->GetSessionMenu()==TEXT("Save");
        for(const auto& Info:DisplaySlots)if(!SaveMode||Info.Slot!=0)Slots.Add(Info.Slot);
        if(!Slots.IsEmpty())
        {
            const int32 Current=Slots.IndexOfByKey(PC->GetSelectedSessionSlot());
            const bool Forward=Key==EKeys::S||Key==EKeys::Down||Key==EKeys::D||Key==EKeys::Right;
            const int32 Next=Current==INDEX_NONE?0:FMath::Clamp(Current+(Forward?1:-1),0,Slots.Num()-1);
            PC->SelectSessionSlot(Slots[Next]);
            // The list screen owns navigation, including after a save refreshes its rows.
            SetUserFocus(PC);
        }
    }
    else if(Key==EKeys::Enter||Key==EKeys::SpaceBar)
    {
        // A clicked/focused toolbar button must activate itself, not the list's default action.
        if(HasFocusedDescendants())return Super::NativeOnPreviewKeyDown(Geometry,KeyEvent);
        if(!KeyEvent.IsRepeat())
        {if(PC->GetSessionMenu()==TEXT("Save"))HandleSaveClicked();else HandleLoadClicked();}
    }
    else if(Key==EKeys::Delete||KeyEvent.GetKey()==UICGameUserSettings::GamepadFaceKey(1))
    {if(!KeyEvent.IsRepeat())HandleDeleteClicked();}
    else return Super::NativeOnPreviewKeyDown(Geometry,KeyEvent);
    return FReply::Handled();
}
FReply UICSaveLoadWidget::NativeOnAnalogValueChanged(const FGeometry& Geometry,const FAnalogInputEvent& Event)
{
    const bool Horizontal=Event.GetKey()==EKeys::Gamepad_LeftX;
    if(!Horizontal&&Event.GetKey()!=EKeys::Gamepad_LeftY)return Super::NativeOnAnalogValueChanged(Geometry,Event);
    const float Value=Event.GetAnalogValue();
    if(FMath::Abs(Value)<.25f){NextStickMove=0;return FReply::Handled();}
    const double Now=FPlatformTime::Seconds();
    if(FMath::Abs(Value)>.55f&&Now>=NextStickMove)
    {
        NextStickMove=Now+.18;
        const FKey Direction=Horizontal?(Value>0?EKeys::Right:EKeys::Left):(Value>0?EKeys::Up:EKeys::Down);
        NativeOnPreviewKeyDown(Geometry,FKeyEvent(Direction,FModifierKeysState(),Event.GetUserIndex(),false,0,0));
    }
    return FReply::Handled();
}
void UICSaveLoadWidget::SetNotice(const FText& Text)
{
    IC_TRACE_FUNCTION();if(IC_SaveLoad_Notice)IC_SaveLoad_Notice->SetText(Text);
}
void UICSaveLoadWidget::HandleNoticeChanged(const FString& Notice)
{
    IC_TRACE_FUNCTION();
    if (const auto* PC=Cast<AICPlayerController>(GetOwningPlayer())) SetNotice(PC->NoticeDisplayText);
    else SetNotice(FText::FromString(Notice));
    UpdateSelection();
}
void UICSaveLoadWidget::RefreshSlots()
{
    IC_TRACE_FUNCTION();auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if(!PC||!IC_SaveLoad_SlotList)return;
    if(!SlotRows.IsEmpty()&&DisplaySlots.Num()==PC->SaveSlots.Num())
    {
        bool Same=true;
        for(int32 I=0;I<DisplaySlots.Num();++I)
            if(!FICSaveSlotInfo::StaticStruct()->CompareScriptStruct(&DisplaySlots[I],&PC->SaveSlots[I],0)){Same=false;break;}
        if(Same){UpdateSelection();return;}
    }
    const bool RestoreFocus=HasAnyUserFocus()||HasFocusedDescendants();
    DisplaySlots=PC->SaveSlots;
    if (IC_SaveLoad_CardDeck)
    {
        if (SlotRows.IsEmpty() && SaveDeckLeft && SaveDeckCenter && SaveDeckRight)
        {
            SlotRows = {SaveDeckLeft, SaveDeckCenter, SaveDeckRight};
            for (const auto& Row : SlotRows) Row->OnSlotPicked.AddUniqueDynamic(this, &ThisClass::HandleSlotPicked);
        }
        DeckCenter = INDEX_NONE;
        UpdateSelection();
        if (RestoreFocus && GetIsEnabled()) SetUserFocus(GetOwningPlayer());
        return;
    }
    for(const auto& Row:SlotRows)if(Row)Row->OnSlotPicked.RemoveDynamic(this,&ThisClass::HandleSlotPicked);
    if(IC_SaveLoad_Carousel)IC_SaveLoad_Carousel->ClearChildren();
    else IC_SaveLoad_SlotList->ClearChildren();
    SlotRows.Reset();
    for(int32 Index=0;Index<DisplaySlots.Num();++Index)
    {
        auto* Row=CreateWidget<UICSaveSlotWidget>(GetOwningPlayer(),SlotWidgetClass);
        if(!Row)continue;
        const FICSaveSlotInfo& Info = DisplaySlots[Index];
        Row->ConfigureData(Info, PortraitTextures, RegionThumbnails.FindRef(Info.RegionID).Get());
        Row->OnSlotPicked.AddUniqueDynamic(this,&ThisClass::HandleSlotPicked);
        if(!IC_SaveLoad_Carousel)if(auto* Layout=IC_SaveLoad_SlotList->AddChildToVerticalBox(Row))Layout->SetPadding(FMargin(0,0,0,12));
        SlotRows.Add(Row);
    }
    UpdateSelection();
    if(RestoreFocus&&GetIsEnabled())SetUserFocus(GetOwningPlayer());
}
void UICSaveLoadWidget::HandleSlotPicked(int32 SlotIndex)
{
    IC_TRACE_FUNCTION();if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->SelectSessionSlot(SlotIndex);
}
void UICSaveLoadWidget::UpdateSelection()
{
    IC_TRACE_FUNCTION();const auto* PC=Cast<AICPlayerController>(GetOwningPlayer());const auto* Saves=GetSaves();
    if(!PC)return;
    const bool bSaveMode=PC->GetSessionMenu()==TEXT("Save");
    const bool bBusy=!Saves||Saves->bSaving||PC->Menu==TEXT("Confirm");
    const int32 SelectedSlot=PC->GetSelectedSessionSlot();
    const auto* Selected=DisplaySlots.FindByPredicate([SelectedSlot](const FICSaveSlotInfo& Info){return Info.Slot==SelectedSlot;});
    if (IC_SaveLoad_CardDeck && SlotRows.Num() == 3 && !DisplaySlots.IsEmpty() && DeckCenter != SelectedSlot)
    {
        DeckCenter = SelectedSlot;
        int32 Center = DisplaySlots.IndexOfByPredicate([SelectedSlot](const FICSaveSlotInfo& Info) { return Info.Slot == SelectedSlot; });
        if (Center == INDEX_NONE) Center = 0;
        const int32 Count = DisplaySlots.Num();
        for (int32 Offset = -1; Offset <= 1; ++Offset)
        {
            auto* Row = SlotRows[Offset + 1].Get();
            const bool bShow = Offset == 0 || Count > 2 || (Count == 2 && Offset > 0);
            Row->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
            if (!bShow) continue;
            const auto& Info = DisplaySlots[(Center + Offset + Count) % Count];
            Row->ConfigureData(Info, PortraitTextures, RegionThumbnails.FindRef(Info.RegionID).Get());
        }
    }
    else if(IC_SaveLoad_Carousel&&!SlotRows.IsEmpty())
    {
        IC_SaveLoad_Carousel->ClearChildren();
        int32 Center=SlotRows.IndexOfByPredicate([SelectedSlot](const UICSaveSlotWidget* Row){return Row&&Row->GetSlotIndex()==SelectedSlot;});
        if(Center==INDEX_NONE)Center=0;
        const int32 Count=SlotRows.Num();
        for(int32 Offset=-1;Offset<=1;++Offset)
        {
            if(Count<3&&Offset!=0)continue;
            auto* Row=SlotRows[(Center+Offset+Count)%Count].Get();if(!Row)continue;
            if(auto* Size=Cast<USizeBox>(Row->GetWidgetFromName(TEXT("SlotSize"))))Size->SetHeightOverride(Offset==0?300.f:220.f);
            if(auto* Layout=IC_SaveLoad_Carousel->AddChildToHorizontalBox(Row))
            {
                FSlateChildSize Width(ESlateSizeRule::Fill);Width.Value=Offset==0?1.6f:1.f;
                Layout->SetSize(Width);Layout->SetVerticalAlignment(VAlign_Center);Layout->SetPadding(FMargin(8));
            }
        }
    }
    for(const auto& Row:SlotRows)
    {
        Row->SetSelected(Row->GetSlotIndex()==SelectedSlot);
        Row->SetIsEnabled(!bBusy&&(!bSaveMode||Row->GetSlotIndex()!=0));
    }
    if (IC_SaveLoad_CardDeck)
    {
        if (IC_SaveLoad_Title) IC_SaveLoad_Title->SetText(ICText::Get(bSaveMode && PC->IsQuitAfterSave()
            ? TEXT("Native_f0a45ce4c600") : TEXT("SaveCard_Title")));
        if (auto* LoadCaption = Cast<UTextBlock>(GetWidgetFromName(TEXT("IC_SaveLoad_Load_Text"))))
            LoadCaption->SetText(ICText::Get(PC->IsMainMenuLevel() ? TEXT("Continue") : TEXT("Load")));
        if (IC_SaveLoad_Delete)
            IC_SaveLoad_Delete->SetVisibility(Selected && Selected->bExists ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    }
    else if(IC_SaveLoad_Title)IC_SaveLoad_Title->SetText(bSaveMode?(PC->IsQuitAfterSave()?ICText::Get(TEXT("Native_f0a45ce4c600")):ICText::Get(TEXT("Native_1f1712acff27"))):ICText::Get(TEXT("Native_f01a5a522927")));
    if(IC_SaveLoad_Save){IC_SaveLoad_Save->SetVisibility(bSaveMode?ESlateVisibility::Visible:ESlateVisibility::Collapsed);IC_SaveLoad_Save->SetIsEnabled(!bBusy&&PC->bCreated&&SelectedSlot>=1&&SelectedSlot<=4);}
    if(IC_SaveLoad_Load){IC_SaveLoad_Load->SetVisibility(bSaveMode?ESlateVisibility::Collapsed:ESlateVisibility::Visible);IC_SaveLoad_Load->SetIsEnabled(!bBusy&&Selected&&Selected->bValid);}
    if(IC_SaveLoad_Delete)IC_SaveLoad_Delete->SetIsEnabled(!bBusy&&Selected&&Selected->bExists);
    if(IC_SaveLoad_Close)IC_SaveLoad_Close->SetIsEnabled(!bBusy);
    UImage* Images[]={IC_SaveLoad_Party0.Get(),IC_SaveLoad_Party1.Get(),IC_SaveLoad_Party2.Get(),IC_SaveLoad_Party3.Get()};
    for(int32 Index=0;Index<4;++Index)ICSavePreviewUI::SetImage(Images[Index],Selected&&Selected->bValid?ICSavePreviewUI::Portrait(*Selected,Index,PortraitTextures):nullptr);
    if(IC_SaveLoad_Detail)
    {
        FText Detail=ICText::Get(TEXT("Native_461723f0248e"));
        if(Selected)
        {
            if(!Selected->bExists)Detail=ICText::Get(TEXT("Native_0011e9fbfb8b"));
            else if(!Selected->bValid)Detail=ICText::Get(TEXT("Native_b3f14ad18593"));
            else Detail=ICSavePreviewUI::Summary(*Selected);
        }
        IC_SaveLoad_Detail->SetText(Detail);
    }
}
void UICSaveLoadWidget::HandleMenuChanged(const FString& Menu)
{
    IC_TRACE_FUNCTION();auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!PC)return;
    const FString Mode=PC->GetSessionMenu();
    if(Mode!=TEXT("Save")&&Mode!=TEXT("Load")){CloseView();return;}
    if(Menu!=TEXT("Confirm")){SetIsEnabled(true);CloseConfirmScreen();UpdateSelection();return;}
    if(ConfirmScreen)return;
    if(!ConfirmWidgetClass){PC->ConfirmModal(false);PC->Show(*ICText::Get(TEXT("Native_b196e7c0611d")).ToString());return;}
    ConfirmScreen=CreateWidget<UICLoadConfirmWidget>(GetOwningPlayer(),ConfirmWidgetClass);
    if(!ConfirmScreen){PC->ConfirmModal(false);return;}
    const int32 PendingSlot=PC->GetPendingSessionSlot();
    const auto* Info=DisplaySlots.FindByPredicate([PendingSlot](const FICSaveSlotInfo& Entry){return Entry.Slot==PendingSlot;});
    ConfirmScreen->Configure(Info?*Info:FICSaveSlotInfo());
    ConfirmScreen->ConfigurePrompt(PC->ModalDisplayText);
    ConfirmScreen->OnConfirmed.AddUniqueDynamic(this,&ThisClass::HandleLoadConfirmed);
    ConfirmScreen->OnCancelled.AddUniqueDynamic(this,&ThisClass::HandleLoadCancelled);
    auto* LP=GetOwningLocalPlayer();auto* UI=LP?LP->GetSubsystem<UICUIManagerSubsystem>():nullptr;
    if(!UI||!UI->OpenScreen(ConfirmScreen,true,200)){CloseConfirmScreen();PC->ConfirmModal(false);return;}
    SetIsEnabled(false);
}
void UICSaveLoadWidget::CloseConfirmScreen()
{
    IC_TRACE_FUNCTION();if(!ConfirmScreen)return;
    auto* Closing=ConfirmScreen.Get();ConfirmScreen=nullptr;
    Closing->OnConfirmed.RemoveDynamic(this,&ThisClass::HandleLoadConfirmed);
    Closing->OnCancelled.RemoveDynamic(this,&ThisClass::HandleLoadCancelled);
    if(auto* LP=GetOwningLocalPlayer())LP->GetSubsystem<UICUIManagerSubsystem>()->CloseScreen(Closing);else Closing->RemoveFromParent();
}
void UICSaveLoadWidget::HandleLoadConfirmed()
{
    IC_TRACE_FUNCTION();if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->ConfirmModal(true);
}
void UICSaveLoadWidget::HandleLoadCancelled()
{
    IC_TRACE_FUNCTION();if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->ConfirmModal(false);
}
void UICSaveLoadWidget::HandleLoadClicked()
{
    IC_TRACE_FUNCTION();if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->RequestLoadPlayer();
}
void UICSaveLoadWidget::HandleSaveClicked()
{
    IC_TRACE_FUNCTION();if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->RequestManualSave();
}
void UICSaveLoadWidget::HandleDeleteClicked()
{
    IC_TRACE_FUNCTION();if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->RequestDelete();
}
void UICSaveLoadWidget::HandleSaveStarted(int32  )
{
    IC_TRACE_FUNCTION();UpdateSelection();
}
void UICSaveLoadWidget::HandleSaveFinished(int32  ,bool  ,const FString&  )
{
    IC_TRACE_FUNCTION();if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->RefreshSaveSlots();
}
void UICSaveLoadWidget::HandleCloseClicked()
{
    IC_TRACE_FUNCTION();if(auto* Saves=GetSaves();Saves&&Saves->bSaving)return;
    if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->CloseSessionMenu();
}
void UICSaveLoadWidget::CloseView()
{
    IC_TRACE_FUNCTION();if(bClosing)return;bClosing=true;
    if(auto* LP=GetOwningLocalPlayer())LP->GetSubsystem<UICUIManagerSubsystem>()->CloseScreen(this);else RemoveFromParent();
    OnClosed.Broadcast();
}
