// 플레이 중 항상 보이는 핵심 HUD와 표시 갱신을 맡습니다.
// 캐릭터 상태나 게임 사건을 HUD의 글자·수치·표식으로 연결합니다.

#include "UI/Gameplay/ICGameplayWidget.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "UI/Gameplay/ICCompanionGroupWidget.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "UI/Gameplay/ICQuickSlotsWidget.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/ICAtlasCatalog.h"
#include "UI/Map/ICMapWidget.h"
#include "Engine/GameInstance.h"
#include "UI/Framework/ICText.h"
#include "Debug/ICLog.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Time/ICTimeSubsystem.h"

namespace
{
void PositionQuickSlotsBelowQuest(UWidget* Quest, UWidget* QuickSlots)
{
    if (!Quest || !QuickSlots || !Quest->IsVisible() || Quest->GetParent() != QuickSlots->GetParent()) return;
    const auto* QuestSlot = Cast<UCanvasPanelSlot>(Quest->Slot);
    auto* QuickSlot = Cast<UCanvasPanelSlot>(QuickSlots->Slot);
    if (!QuestSlot || !QuickSlot) return;

    const auto TopAligned = [](const UCanvasPanelSlot& Slot)
    {
        const FAnchors Anchors = Slot.GetAnchors();
        return Anchors.Minimum.Y == 0.f && Anchors.Maximum.Y == 0.f && Slot.GetAlignment().Y == 0.f;
    };
    const double Height = Quest->GetDesiredSize().Y;
    if (Height <= 0. || !TopAligned(*QuestSlot) || !TopAligned(*QuickSlot)) return;

    // The quest wash can extend a few units past the stack's desired height.
    constexpr double Gap = 12.;
    auto Position = QuickSlot->GetPosition();
    const double Top = QuestSlot->GetPosition().Y + Height + Gap;
    if (!FMath::IsNearlyEqual(Position.Y, Top))
    {
        Position.Y = Top;
        QuickSlot->SetPosition(Position);
    }
}
}

void UICGameplayNoticeWidget::NativeConstruct()
{
    Super::NativeConstruct();
    MessageText = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_GameplayNotice")));
    SetVisibility(ESlateVisibility::Collapsed);
    if (auto* Player = Cast<AICPlayerController>(GetOwningPlayer()))
        Player->OnNoticeChanged.AddUniqueDynamic(this, &ThisClass::ShowNotice);
}

void UICGameplayNoticeWidget::NativeDestruct()
{
    if (auto* Player = Cast<AICPlayerController>(GetOwningPlayer()))
        Player->OnNoticeChanged.RemoveDynamic(this, &ThisClass::ShowNotice);
    Super::NativeDestruct();
}

void UICGameplayNoticeWidget::ShowNotice(const FString& Notice)
{
    const auto* Player = Cast<AICPlayerController>(GetOwningPlayer());
    if (!Player || !MessageText) return;
    if (Notice.IsEmpty())
    {
        SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    MessageText->SetText(Player->NoticeDisplayText);
    ShownAt = FPlatformTime::Seconds();
    SetRenderOpacity(1.f);
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UICGameplayNoticeWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
    Super::NativeTick(Geometry, DeltaSeconds);
    constexpr double HoldSeconds = 3.;
    constexpr double FadeSeconds = .27;
    const double Age = FPlatformTime::Seconds() - ShownAt;
    if (Age >= HoldSeconds + FadeSeconds)
        SetVisibility(ESlateVisibility::Collapsed);
    else if (Age > HoldSeconds)
        SetRenderOpacity(1.f - FMath::SmoothStep(HoldSeconds, HoldSeconds + FadeSeconds, Age));
}

AICPlayerController* UICGameplayWidget::GetICPlayerController() const
{
    IC_TRACE_FUNCTION();
    return Cast<AICPlayerController>(GetOwningPlayer());
}

void UICGameplayWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (auto* Notice = GetWidgetFromName(TEXT("TXT_Notice"))) Notice->SetVisibility(ESlateVisibility::Collapsed);
    if (auto* Hint = GetWidgetFromName(TEXT("TXT_HouseBuildHint"))) Hint->SetVisibility(ESlateVisibility::Collapsed);
    RefreshSkillCooldown();
    SetIsFocusable(true);
    auto* Minimap = GetWidgetFromName(TEXT("HUD_Minimap"));
    auto* Wash = GetWidgetFromName(TEXT("HUD_MapWatercolorFrame"));
    if (Minimap && Wash && Minimap->GetParent() == Wash->GetParent())
    {
        auto* MapSlot = Cast<UCanvasPanelSlot>(Minimap->Slot);
        const auto* WashSlot = Cast<UCanvasPanelSlot>(Wash->Slot);
        if (MapSlot && WashSlot && MapSlot->GetZOrder() <= WashSlot->GetZOrder())
            MapSlot->SetZOrder(WashSlot->GetZOrder() + 1);
    }
    // WBP_GameHUD에서 HUD_AimReticle을 선택하면 앵커, 위치, 크기를 편집할 수 있다.
    // 조준 여부에 따른 표시만 C++에서 전환한다.
    AimReticle = GetWidgetFromName(TEXT("HUD_AimReticle"));
    if (AimReticle) AimReticle->SetVisibility(ESlateVisibility::Collapsed);
    if (auto* Menu = Cast<UICGameMenuWidget>(GetWidgetFromName(TEXT("GameMenu"))))
    {
        Menu->OnResumeRequested.AddUniqueDynamic(this, &ThisClass::Resume);
        Menu->OnBackRequested.AddUniqueDynamic(this, &ThisClass::Back);
        Menu->OnSaveRequested.AddUniqueDynamic(this, &ThisClass::Save);
        Menu->OnLoadRequested.AddUniqueDynamic(this, &ThisClass::Load);
        Menu->OnGameSettingsRequested.AddUniqueDynamic(this, &ThisClass::GameSettings);
        Menu->OnReturnToTitleRequested.AddUniqueDynamic(this, &ThisClass::ReturnToTitle);
        Menu->OnQuitRequested.AddUniqueDynamic(this, &ThisClass::Quit);
        return;
    }
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Resume"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Resume);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Save"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Save);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Load"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Load);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Settings"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Settings);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_GameSettings"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::GameSettings);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Quit"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Quit);

}

void UICGameplayWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
    Super::NativeTick(Geometry, DeltaSeconds);
    const auto* PC = GetICPlayerController();
    const auto SetVisibilityIfChanged = [](UWidget& Widget, ESlateVisibility DesiredVisibility)
    {
        if (Widget.GetVisibility() != DesiredVisibility) Widget.SetVisibility(DesiredVisibility);
    };
    if (auto* Host = GetWidgetFromName(TEXT("HUD_InteractionPrompts")))
    {
        SetVisibilityIfChanged(*Host, PC && PC->CanHandleGameplayInput() && !PC->InteractionPrompts.IsEmpty()
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
    PositionQuickSlotsBelowQuest(GetWidgetFromName(TEXT("HUD_QuestTracker")), GetWidgetFromName(TEXT("HUD_QuickSlots")));
    if (AimReticle)
    {
        const bool bShowAim = PC && PC->bCreated && !PC->IsDead() && PC->Menu.IsEmpty() &&
            !PC->IsPaused() && PC->GetPawn() && PC->bInCombat;
        SetVisibilityIfChanged(*AimReticle, bShowAim ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
    if(auto* Clock=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_GameClock"))))
    {
        SetVisibilityIfChanged(*Clock, PC && PC->bCreated ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        if (PC && PC->GetTime())
        {
            const double GameMinute = PC->GetTime()->GetClock().GameMinute;
            const int64 Minute = FMath::FloorToInt64(FMath::Max(0., FMath::IsFinite(GameMinute) ? GameMinute : 0.));
            // 실제로 표시되는 분이 바뀔 때만 현지화 문구와 위젯을 갱신합니다.
            if (DisplayedClock.Get() != Clock || DisplayedGameMinute != Minute)
            {
                DisplayedClock = Clock;
                DisplayedGameMinute = Minute;
                Clock->SetText(FormatGameClock(GameMinute));
            }
        }
    }
    if (const auto* Map = Cast<UICMapWidget>(GetWidgetFromName(TEXT("HUD_Minimap"))))
    {
        const FName RegionID = Map->GetMinimapRegion();
        if (HUDRegion != RegionID)
        {
            HUDRegion = RegionID;
            const auto* Region = ICAtlas::Region(RegionID);
            if (auto* Strip = GetWidgetFromName(TEXT("HUD_RegionStrip")))
                Strip->SetVisibility(Region ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
            if (auto* RegionName = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_HUDRegion"))); RegionName && Region)
                RegionName->SetText(FText::Format(FText::AsCultureInvariant(TEXT("{0} {1}")), FText::FromName(RegionID), Region->GetDisplayName()));
        }
    }
    RefreshSkillCooldown();
    RefreshTargetInfo();
}
FText UICGameplayWidget::FormatGameClock(double GameMinute)
{
    const int64 Total=FMath::FloorToInt64(FMath::Max(0.,FMath::IsFinite(GameMinute)?GameMinute:0.));
    return FText::Format(NSLOCTEXT("ICTime","HUDDayClock","{0}일차  {1}:{2}"),FText::AsNumber(Total/1440+1),
        FText::FromString(FString::Printf(TEXT("%02lld"),(Total%1440)/60)),FText::FromString(FString::Printf(TEXT("%02lld"),Total%60)));
}

void UICGameplayWidget::RefreshSkillCooldown()
{
    auto* Status = Cast<UICCharacterStatusWidget>(GetWidgetFromName(TEXT("HUD_PlayerStatus")));
    if (!Status) return;
    auto* PC = GetICPlayerController();
    const FName SkillID = PC ? PC->GetCurrentWeaponSkill() : NAME_None;
    const auto* Definitions = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    FICDefinitionResult Result;
    const auto* Skill = Definitions ? Definitions->Find<FICSkillRow>(SkillID, Result) : nullptr;
    const double RemainingSeconds = PC ? FMath::Max(0., PC->GetCurrentWeaponSkillCooldown()) : 0.;
    const double Duration = Skill ? Skill->CooldownPlaySeconds : 0.;
    const float Progress = Duration > 0. ? FMath::Clamp(float(1. - RemainingSeconds / Duration), 0.f, 1.f) : 1.f;
    Status->UpdateSkillCooldown(!SkillID.IsNone(), Progress, RemainingSeconds);
}

void UICGameplayWidget::RefreshCurrentScreen()
{
    auto* PC = GetICPlayerController();
    if (!PC)
        return;
    RefreshInteractionPrompts(*PC);
    if (auto* Status = Cast<UICCharacterStatusWidget>(GetWidgetFromName(TEXT("HUD_PlayerStatus"))))
    {
        auto* State = PC->GetWorldState();
        const bool HasPlayer = State && State->GetStoredCharacter(UICWorldStateSubsystem::PlayerId());
        const FICWorldState Info = State ? State->ExportState() : FICWorldState();
        const int32 Preset = HasPlayer ? Info.Preset : PC->Preset;
        Status->CharacterID = UICWorldStateSubsystem::PlayerId();
        Status->DisplayName = FText::FromString(HasPlayer ? Info.PlayerName : PC->PlayerName);
        Status->Portrait = nullptr;
        auto* Definitions = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
        if (Definitions && !Status->DisplayName.IsEmpty() && Preset >= 0 && Preset <= 1)
        {
            FICDefinitionResult Result;
            const FName ID = Preset == 1 ? TEXT("PRESET_PLAYER_F") : TEXT("PRESET_PLAYER_M");
            if (const auto* Definition = Definitions->Find<FICPlayerPresetRow>(ID, Result))
                Status->Portrait = Definition->Portrait.LoadSynchronous();
        }
        FICCharacterState Snapshot;
        if (HasPlayer) Snapshot = PC->GetPlayerSnapshot();
        else Snapshot.HP = Snapshot.MP = Snapshot.SP = Snapshot.MaxHP = Snapshot.MaxMP = Snapshot.MaxSP = 0.f;
        Status->UpdateVitals(Snapshot);
    }
    if (auto* Companions = Cast<UICCompanionGroupWidget>(GetWidgetFromName(TEXT("HUD_Companions"))))
        Companions->RefreshCompanions();
    if (auto* QuickSlots = Cast<UICQuickSlotsWidget>(GetWidgetFromName(TEXT("HUD_QuickSlots"))))
        QuickSlots->RefreshQuickSlots();
    RefreshSkillCooldown();
    if (auto* Menu = Cast<UICGameMenuWidget>(GetWidgetFromName(TEXT("GameMenu"))))
    {
        if (auto* Hint = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_Hint"))))
            Hint->SetText(FText::FromString(PC->InteractionHint));
        const bool Open = !PC->Menu.IsEmpty() && PC->Menu != TEXT("Death") && PC->Menu != TEXT("Loading") && PC->Menu != TEXT("Create") &&
            PC->Menu != TEXT("Prologue") && PC->Menu != TEXT("Settings") && PC->Menu != TEXT("Dialogue") && PC->Menu != TEXT("Station") && PC->Menu != TEXT("Map") && PC->Menu != TEXT("PlayerHouse");
        Menu->SetVisibility(Open ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        Menu->SetSessionPresentation(PC->Menu, PC->Menu == TEXT("Confirm") ? PC->ModalDisplayText : PC->NoticeDisplayText);
        OnRefreshGameplayUI();
        return;
    }
    auto SetText = [this](const TCHAR* Name, const FString& Value) {
        if (auto* Text = Cast<UTextBlock>(GetWidgetFromName(Name)))
            Text->SetText(FText::FromString(Value));
    };
    SetText(TEXT("TXT_Player"), PC->PlayerName);
    const auto Snapshot = PC->GetPlayerSnapshot();
    const float Values[] = {Snapshot.HP, Snapshot.MP, Snapshot.SP};
    const float Maximums[] = {Snapshot.MaxHP, Snapshot.MaxMP, Snapshot.MaxSP};
    const TCHAR* Keys[] = {TEXT("HP"), TEXT("MP"), TEXT("SP")};
    for (int32 I = 0; I < 3; ++I)
    {
        SetText(*FString::Printf(TEXT("TXT_%s"), Keys[I]),
                FString::Printf(TEXT("%s  %d / %d"), Keys[I], FMath::FloorToInt(Values[I]),
                                FMath::FloorToInt(Maximums[I])));
        if (auto* Bar = Cast<UProgressBar>(GetWidgetFromName(FName(*FString::Printf(TEXT("BAR_%s"), Keys[I])))))
            Bar->SetPercent(Maximums[I] > 0 ? FMath::Clamp(Values[I] / Maximums[I], 0.f, 1.f) : 0);
    }
    const FString CombatHint=PC->bInCombat ? TEXT("전투 중") : TEXT("");
    SetText(TEXT("TXT_Hint"), CombatHint+(PC->InteractionHint.IsEmpty()?TEXT(""):(CombatHint.IsEmpty()?TEXT(""):TEXT("\n"))+PC->InteractionHint));
    const bool HasPanel = !PC->Menu.IsEmpty() && PC->Menu != TEXT("Death") && PC->Menu != TEXT("Loading") && PC->Menu != TEXT("Create") &&
                          PC->Menu != TEXT("Prologue") && PC->Menu != TEXT("Settings") && PC->Menu != TEXT("Dialogue") && PC->Menu != TEXT("Station") && PC->Menu != TEXT("Map") && PC->Menu != TEXT("PlayerHouse");
    if (auto* Panel = GetWidgetFromName(TEXT("MenuPanel")))
        Panel->SetVisibility(HasPanel ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (HasPanel)
    {
        const bool Confirm = PC->Menu == TEXT("Confirm");
        const bool Exit = PC->Menu == TEXT("Quit");
        const bool MainMenu = PC->Menu == TEXT("Pause");
        const bool SettingsMenu = PC->Menu == TEXT("MenuSettings");
        const bool ShowWeapons=PC->GetInventory()&&(PC->Menu==TEXT("Inventory")||PC->Menu==TEXT("Equipment"));
        if (auto* Slots=GetWidgetFromName(TEXT("WeaponSlots")))
            Slots->SetVisibility(ShowWeapons?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
        if (ShowWeapons)
        {
            auto* Inventory=PC->GetInventory();const auto Slots=Inventory->GetWeaponLoadout();
            const TCHAR* Names[]={TEXT("WeaponSlot_Sword"),TEXT("WeaponSlot_Bow"),TEXT("WeaponSlot_Staff"),TEXT("WeaponSlot_Wand")};
            for (int32 Index=0;Index<4;++Index)
            {
                FPlayerItemDefinition Item;
                const bool Filled=!Slots[Index].IsEmpty()&&Inventory->GetItemDefinition(Slots[Index].ItemID,Item);
                const bool Active=static_cast<int32>(Inventory->GetEquippedWeaponFamily())==Index+1;
                const FText Status=ICText::Get(!Filled?TEXT("WeaponSlot_Empty"):Active?TEXT("WeaponSlot_Active"):TEXT("WeaponSlot_Equipped"));
                SetText(*FString::Printf(TEXT("TXT_WeaponSlot%d"),Index),ICText::Get(Names[Index]).ToString()+TEXT("\n\n")
                    +(Filled?Item.DisplayName.ToString()+TEXT("\n"):TEXT(""))+Status.ToString());
            }
        }
        SetText(TEXT("TXT_Menu"), PC->IsDead()                ? ICText::Get(TEXT("Menu_Dead")).ToString()
                                  : Confirm                   ? ICText::Get(TEXT("Menu_Confirm")).ToString()
                                  : Exit                      ? ICText::Get(TEXT("Menu_Exit")).ToString()
                                  : MainMenu                  ? ICText::Get(TEXT("Menu")).ToString()
                                  : SettingsMenu              ? ICText::Get(TEXT("Settings")).ToString()
                                  : PC->Menu==TEXT("Equipment") ? ICText::Get(TEXT("Equipment")).ToString()
                                                              : PC->Menu);
        FString Body = Confirm ? PC->ModalText : PC->Notice;
        if (PC->Menu == TEXT("Inventory") && PC->GetInventory())
        {
            Body = ICText::Format(TEXT("Native_d52a2f45cb55"), PC->Gold);
            for (const auto& Item : PC->GetInventory()->GetSnapshot().Bag.Slots)
                if (!Item.IsEmpty())
                {
                    FICDefinitionResult Result;
                    const auto* Definition =
                        PC->GetInventory()->GetDefinitions()->Find<FICItemRow>(Item.ItemID, Result);
                    Body += FString::Printf(TEXT("%s  × %d\n"),
                                            Definition ? *Definition->DisplayName.ToString() : *Item.ItemID.ToString(),
                                            Item.Count);
                }
        }
        if (auto* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_MenuBody"))))
            Text->SetText(Confirm ? PC->ModalDisplayText : PC->Menu == TEXT("Inventory") ? FText::FromString(Body)
                : PC->Menu==TEXT("Equipment")?ICText::Get(TEXT("WeaponSlot_CycleHint")):PC->NoticeDisplayText);
        if (auto* Scroll = GetWidgetFromName(TEXT("MenuScroll")))
            Scroll->SetVisibility(MainMenu || SettingsMenu ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
        auto Label = [this](const TCHAR* Name, const TCHAR* Key) {
            if (auto* Button = Cast<UButton>(GetWidgetFromName(Name)))
                if (auto* Text = Cast<UTextBlock>(Button->GetContent()))
                    Text->SetText(ICFrontendLayout::Text(Key));
        };
        Label(TEXT("BTN_Resume"), Confirm ? TEXT("Accept") : Exit ? TEXT("Back") : MainMenu ? TEXT("BackToGame") : TEXT("Resume"));
        Label(TEXT("BTN_Quit"), Confirm ? TEXT("Back") : Exit ? TEXT("QuitWithoutSave") : TEXT("Quit"));
        for (const auto* Name : {TEXT("BTN_Party"), TEXT("BTN_Inventory"), TEXT("BTN_Quest"), TEXT("BTN_Codex")})
            if (auto* Button = GetWidgetFromName(Name))
                Button->SetVisibility(MainMenu ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        for (const auto* Name : {TEXT("BTN_Resume"), TEXT("BTN_Save"), TEXT("BTN_Load"),
                                TEXT("BTN_Settings"), TEXT("BTN_GameSettings"), TEXT("BTN_Quit")})
            if (auto* Button = GetWidgetFromName(Name))
            {
                const bool Visible = MainMenu ? FCString::Strcmp(Name, TEXT("BTN_Settings")) == 0 || FCString::Strcmp(Name, TEXT("BTN_Resume")) == 0
                    : SettingsMenu ? FCString::Strcmp(Name, TEXT("BTN_Settings")) != 0
                    : Confirm ? FCString::Strcmp(Name, TEXT("BTN_Resume")) == 0 || FCString::Strcmp(Name, TEXT("BTN_Quit")) == 0
                    : FCString::Strcmp(Name, TEXT("BTN_Settings")) != 0;
                Button->SetVisibility(Visible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
            }
    }
    OnRefreshGameplayUI();
}
FReply UICGameplayWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    auto* PC = GetICPlayerController();
    if (PC && PC->HandleSessionKey(Event.GetKey(), Event.IsRepeat()))
        return FReply::Handled();
    if(auto* Menu=Cast<UICGameMenuWidget>(GetWidgetFromName(TEXT("GameMenu")));Menu&&Menu->IsVisible())
        if(Menu->HandleMenuKey(Event.GetKey(),Event.IsRepeat()))return FReply::Handled();
    if (PC &&
        (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::Equals || UICGameUserSettings::IsGamepadBackKey(Event.GetKey())))
    {
        if (!Event.IsRepeat()) PC->HandleInputCommand(EICInputCommand::Menu);
        return FReply::Handled();
    }
    return Super::NativeOnKeyDown(Geometry, Event);
}
FReply UICGameplayWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    // Xbox A is also Slate's default Accept key; gameplay/party targeting must see it before UI navigation.
    if(!Event.IsRepeat())if(auto* PC=GetICPlayerController();PC&&PC->RouteGameplayGamepadKey(Event.GetKey(),true))return FReply::Handled();
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
FReply UICGameplayWidget::NativeOnKeyUp(const FGeometry& Geometry,const FKeyEvent& Event)
{
    if(auto* PC=GetICPlayerController();PC&&PC->RouteGameplayGamepadKey(Event.GetKey(),false))return FReply::Handled();
    return Super::NativeOnKeyUp(Geometry,Event);
}
void UICGameplayWidget::Resume()
{
    if (auto* PC = GetICPlayerController())
    {
        if (PC->Menu == TEXT("Confirm"))
            PC->ConfirmModal(true);
        else if (PC->Menu == TEXT("Quit"))
            PC->CloseSessionMenu();
        else
            PC->SetMenu(TEXT(""));
    }
}
void UICGameplayWidget::Back()
{
    if (auto* PC = GetICPlayerController()) PC->HandleInputCommand(EICInputCommand::Menu);
}
void UICGameplayWidget::Save()
{
    if (auto* PC = GetICPlayerController())
        PC->OpenSaveMenu(PC->Menu == TEXT("Quit"));
}
void UICGameplayWidget::Load()
{
    if (auto* PC = GetICPlayerController())
        PC->OpenLoadMenu();
}
void UICGameplayWidget::Settings()
{
    if (auto* PC = GetICPlayerController())
        PC->SetMenu(TEXT("MenuSettings"));
}
void UICGameplayWidget::GameSettings()
{
    if (auto* PC = GetICPlayerController())
        PC->SetMenu(TEXT("Settings"));
}
void UICGameplayWidget::ReturnToTitle()
{
    auto* PC = GetICPlayerController();
    auto* Flow = GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>();
    if (PC && Flow && Flow->Phase == EICGameFlowPhase::Playing)
        Flow->ReturnToTitle(PC);
}
void UICGameplayWidget::Quit()
{
    if (auto* PC = GetICPlayerController())
    {
        if (PC->Menu == TEXT("Confirm"))
            PC->ConfirmModal(false);
        else if (PC->Menu == TEXT("Quit"))
            PC->QuitWithoutSave();
        else
            PC->RequestQuit();
    }
}
