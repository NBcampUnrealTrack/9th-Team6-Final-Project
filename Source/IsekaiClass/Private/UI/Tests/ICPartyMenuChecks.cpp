// 파티 메뉴에서 보이는 동료 상태와 실제 구성 변경이 맞는지 확인합니다.
// 동료 선택·편성 등 플레이어의 요청이 파티 데이터에 반영되는지 검사합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "UI/Gameplay/ICPartyMenuWidget.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Combat/ICSkillRows.h"
#include "Codex/ICCodexSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Components/Image.h"
#include "Components/Button.h"
#include "Components/UniformGridSlot.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/NavigationConfig.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/SWindow.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPartyMenuCheck,"IC.UI.PartyMenu",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPartyMenuCheck::RunTest(const FString& Parameters)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);
    Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);World->InitializeActorsForPlay(FURL(),false);
    auto* PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
    auto* Player=World->SpawnActor<AICPlayerCharacter>();Player->EnableCombat(true,true);PC->Possess(Player);
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(D,0);
    FICWorldState Data;Data.bPlayerCreated=true;Data.PlayerName=TEXT("실제 파티 플레이어");Data.Preset=1;Data.FirstSkill=TEXT("SKL_NPC_R01_002");Data.Inventory=Staging->GetSnapshot();
    FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;P.MainStats.STR=12;
    P.UnlockedSkillIDs.Add(Data.FirstSkill);P.EquippedWeaponSkills.Add(EICWeaponFamily::Wand,Data.FirstSkill);Data.Characters.Add(P.CharacterId,P);
    TestTrue(TEXT("Actual player data initializes"),State->RestoreState(Data));TestTrue(TEXT("Live player initializes"),Player->InitializeState(P.CharacterId));Player->Inventory->BindWorldState(State);
    PC->bCreated=true;PC->Menu=TEXT("Pause");
    auto* Class=LoadClass<UICGameplayWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_GameHUD.WBP_GameHUD_C"));
    auto* HUD=Class?CreateWidget<UICGameplayWidget>(PC,Class):nullptr;
    auto* Menu=HUD?Cast<UICGameMenuWidget>(HUD->GetWidgetFromName(TEXT("GameMenu"))):nullptr;
    auto* Party=Menu?Cast<UICPartyMenuWidget>(Menu->GetWidgetFromName(TEXT("PartyContent"))):nullptr;
    if(TestNotNull(TEXT("Separate party WBP is embedded in the Party tab"),Party))
    {
        const auto Slate=Menu->TakeWidget();Party->RefreshParty();
        auto* Close = Menu->GetWidgetFromName(TEXT("PartyMenuClose"));
        if (TestNotNull(TEXT("The shared WBP owns the menu close button"), Close))
        {
            const FVector2D PartyClose = Close->GetRenderTransform().Translation;
            TestTrue(TEXT("The bag tab still opens"), Menu->SelectTab(TEXT("Inventory")));
            const FVector2D BagClose = Close->GetRenderTransform().Translation;
            TestEqual(TEXT("Party and inventory share the same close position"), PartyClose, BagClose);
            Menu->SelectTab(TEXT("Party"));
        }
        TestNull(TEXT("The menu has no navigation footer"), Menu->GetWidgetFromName(TEXT("TXT_Navigation")));
        TestNotNull(TEXT("Portrait has an independent frame"), Party->GetWidgetFromName(TEXT("PartyPortraitFrame")));
        TestNotNull(TEXT("Name has an independent plate"), Party->GetWidgetFromName(TEXT("PartyNamePlate")));
        for(const auto* Group:{TEXT("ResourcesGroup"),TEXT("AttributesGroup"),TEXT("CombatGroup")})TestNotNull(TEXT("Stats have three distinct groups"),Party->GetWidgetFromName(Group));
        TestNull(TEXT("The large stats heading is removed"), Party->GetWidgetFromName(TEXT("StatsHeading")));
        TestNull(TEXT("The skill panel has no heading"), Party->GetWidgetFromName(TEXT("SkillHeading")));
        const auto* Primary = CastChecked<UGridPanel>(Party->GetWidgetFromName(TEXT("AttributesGroup")));
        const auto* Derived = CastChecked<UGridPanel>(Party->GetWidgetFromName(TEXT("CombatGroup")));
        TestEqual(TEXT("The primary grid displays the five active stats"), Primary->GetChildrenCount(), 5);
        TestEqual(TEXT("The derived grid displays eight stats"), Derived->GetChildrenCount(), 8);
        const auto* LastDerived = CastChecked<UGridSlot>(Derived->GetChildAt(7)->Slot);
        TestTrue(TEXT("The derived grid has four rows in each column"), LastDerived->GetColumn() == 1 && LastDerived->GetRow() == 3);
        TestEqual(TEXT("CON is labelled stamina constitution in Korean"),CastChecked<UTextBlock>(Party->GetWidgetFromName(TEXT("LABEL_CON")))->GetText().ToString(),FString(TEXT("체력")));
        auto Label=[&](const TCHAR* Key){return CastChecked<UTextBlock>(Party->GetWidgetFromName(Key))->GetText().ToString();};
        auto Picture=[&](const TCHAR* Key){return CastChecked<UImage>(Party->GetWidgetFromName(Key))->GetBrush().GetResourceObject();};
        auto* Previous=CastChecked<UButton>(Party->GetWidgetFromName(TEXT("BTN_PartyPrev")));
        auto* Next=CastChecked<UButton>(Party->GetWidgetFromName(TEXT("BTN_PartyNext")));
        TestTrue(TEXT("The arrows move towards opposite outer edges"),
            Previous->GetRenderTransform().Translation.X < -40.f && Next->GetRenderTransform().Translation.X > 40.f);
        TestEqual(TEXT("Without companions the roster contains only the player"),Party->Members.Num(),1);
        TestEqual(TEXT("Portrait caption uses actual player name"),Label(TEXT("TXT_PartyMember")),Data.PlayerName);
        TestFalse(TEXT("No navigation for a single member"),Previous->IsVisible()||Next->IsVisible());
        auto* Arrow=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/GiftPicker/T_IC_Gift_Arrow.T_IC_Gift_Arrow"));
        TestNotNull(TEXT("The gift arrow texture exists"),Arrow);
        TestEqual(TEXT("Party reuses the gift arrow art"),Next->GetStyle().Normal.GetResourceObject(),static_cast<UObject*>(Arrow));
        TestNull(TEXT("Party subtab strip is removed"),Party->GetWidgetFromName(TEXT("PartyTabs")));
        TestNull(TEXT("Story is absent from formation"), Party->GetWidgetFromName(TEXT("TXT_Story")));
        TestNull(TEXT("Active effects are absent from formation"), Party->GetWidgetFromName(TEXT("TXT_CurrentStatuses")));
        TestNull(TEXT("Tracking opens at a physical ranch only"), Party->GetWidgetFromName(TEXT("PartyTrackingHost")));
        TestNull(TEXT("Owned-pet management is no longer part of formation"), Party->GetWidgetFromName(TEXT("PartyPetHost")));
        FICDefinitionResult R;const auto* Preset=D->Find<FICPlayerPresetRow>(TEXT("PRESET_PLAYER_F"),R);
        TestEqual(TEXT("Actual selected preset portrait"),Picture(TEXT("IMG_PartyMember")),static_cast<UObject*>(Preset?Preset->Portrait.LoadSynchronous():nullptr));
        TestEqual(TEXT("Stats read live GAS including derived bonuses"),Label(TEXT("STAT_STR")),FString::FromInt(FMath::RoundToInt(Player->GetICAbilitySystem()->Stat(EICStat::STR))));
        const auto* PlayerSkill=D->Find<FICSkillRow>(Data.FirstSkill,R);
        TestEqual(TEXT("Wand displays the actual player skill icon"),Picture(TEXT("IMG_PartySkill3")),static_cast<UObject*>(PlayerSkill?PlayerSkill->Presentation.Icon.LoadSynchronous():nullptr));
        auto* Codex=GI->GetSubsystem<UICCodexSubsystem>();
        if (TestNotNull(TEXT("The equipped wand skill has a definition"), PlayerSkill))
            TestEqual(TEXT("The player skill name matches the equipped skill"), Label(TEXT("TXT_PartySkill3")), Codex->DefinitionText(PlayerSkill->NameKey, PlayerSkill->ID).ToString());
        TestNull(TEXT("An unassigned weapon has an empty skill slot"),Picture(TEXT("IMG_PartySkill0")));
        TestTrue(TEXT("An unassigned weapon has no skill name"), Label(TEXT("TXT_PartySkill0")).IsEmpty());
        TestFalse(TEXT("Player has no visible companion skill label"),Party->GetWidgetFromName(TEXT("PartyCompanionSkill"))->IsVisible());
        const FName IDs[]={TEXT("NPC_R01_002"),TEXT("NPC_R01_008"),TEXT("NPC_R01_011")};
        for(int32 I=0;I<3;++I)
        {FICCharacterState NPC;NPC.CharacterId=IDs[I];NPC.Affinity=300;State->SetCharacterState(NPC);}
        Party->RefreshParty();TestEqual(TEXT("Unrecruited NPCs stay out of the party"),Party->Members.Num(),1);
        TestTrue(TEXT("Recruit into first slot"),State->SetPartySlot(IDs[0],0));
        Party->RefreshParty();
        TestTrue(TEXT("With one companion the player only shows the right arrow"), !Previous->IsVisible() && Next->IsVisible());
        Next->OnClicked.Broadcast();
        TestTrue(TEXT("With one companion the companion only shows the left arrow"), Previous->IsVisible() && !Next->IsVisible());
        Previous->OnClicked.Broadcast();
        TestTrue(TEXT("Recruit into third slot"),State->SetPartySlot(IDs[2],2));TestTrue(TEXT("Recruit into middle slot"),State->SetPartySlot(IDs[1],1));
        Party->RefreshParty();TestEqual(TEXT("Player plus three companions"),Party->Members.Num(),4);
        Menu->SelectTab(TEXT("Party"));Menu->HandleMenuKey(EKeys::D);
        TestEqual(TEXT("D selects the next member"),Party->SelectedCharacter,IDs[0]);
        const auto* Recruit=D->Find<FICNPCRow>(IDs[0],R);
        const auto* Combat=Recruit?D->Find<FICRecruitCombatRow>(Recruit->RecruitCombatID,R):nullptr;
        const auto* Unique=Combat?D->Find<FICSkillRow>(Combat->UniqueSkillID,R):nullptr;
        if(TestNotNull(TEXT("This companion has a defined unique skill"),Unique))
        {
            TestEqual(TEXT("Companion skill shows its actual name"),Label(TEXT("TXT_CompanionSkill")),Codex->DefinitionText(Unique->NameKey,Unique->ID).ToString());
            TestEqual(TEXT("Companion skill shows its matching icon"),Picture(TEXT("IMG_CompanionSkill")),static_cast<UObject*>(Unique->Presentation.Icon.LoadSynchronous()));
        }
        TestFalse(TEXT("Player skills are hidden on the companion"),Party->GetWidgetFromName(TEXT("PartyPlayerSkills"))->IsVisible());
        Next->OnClicked.Broadcast();Next->OnClicked.Broadcast();
        TestEqual(TEXT("Next moves through one member per click"),Party->SelectedCharacter,IDs[2]);
        TestFalse(TEXT("Last member hides next"),Next->IsVisible());
        Menu->HandleMenuKey(EKeys::A);TestEqual(TEXT("A goes back one member"),Party->SelectedCharacter,IDs[1]);
        auto* NPC=D->Find<FICNPCRow>(IDs[1],R);
        TestEqual(TEXT("Companion uses its own actual portrait"),Picture(TEXT("IMG_PartyMember")),static_cast<UObject*>(NPC?NPC->Portrait.LoadSynchronous():nullptr));
        Menu->HandleMenuKey(EKeys::W);TestEqual(TEXT("W returns to top tabs"),Menu->NavigationArea,0);
        Menu->HandleMenuKey(EKeys::A);TestEqual(TEXT("A moves to Settings without a mouse"),Menu->GetSelectedTab(),FName(TEXT("Settings")));
        for (int32 Action = 0; Action < UICGameMenuWidget::SettingsActions().Num(); ++Action)
        {
            auto* Button = Menu->GetWidgetFromName(UICGameMenuWidget::SettingsActions()[Action]);
            const auto* Slot = Button ? Cast<UUniformGridSlot>(Button->Slot) : nullptr;
            if (TestNotNull(TEXT("Each settings action has a slot in the WBP grid"), Slot))
            {
                TestEqual(TEXT("Settings action row"), Slot->GetRow(), Action % 3);
                TestEqual(TEXT("Settings action column"), Slot->GetColumn(), Action / 3);
            }
        }
        Menu->HandleMenuKey(EKeys::S);Menu->HandleMenuKey(EKeys::S);TestEqual(TEXT("W/S selects Settings actions"),Menu->SettingsActionIndex,1);
        Menu->HandleMenuKey(EKeys::D);
        TestEqual(TEXT("Right selects the corresponding action in the second column"),Menu->SettingsActionIndex,4);
        Menu->HandleMenuKey(EKeys::Gamepad_DPad_Down);
        TestEqual(TEXT("D-pad moves down in the second column"),Menu->SettingsActionIndex,5);
        Menu->HandleMenuKey(EKeys::Gamepad_DPad_Left);
        TestEqual(TEXT("D-pad moves across within the same row"),Menu->SettingsActionIndex,2);
        Menu->HandleMenuKey(EKeys::W);
        PC->Screen=nullptr;Menu->HandleMenuKey(EKeys::Enter);TestEqual(TEXT("Keyboard activates the actual Save button"),PC->Menu,FString(TEXT("Save")));PC->CloseSessionMenu();
        Menu->SelectTab(TEXT("Party"));Party->SelectMember(2);State->SetPartySlot(IDs[1],INDEX_NONE);Party->RefreshParty();
        TestEqual(TEXT("Dismissed member is removed immediately"),Party->Members.Num(),3);TestFalse(TEXT("Selection cannot retain a dismissed character"),Party->SelectedCharacter==IDs[1]);
        State->RestoreState(Data);Party->RefreshParty();TestEqual(TEXT("Loading a different party rebuilds the roster"),Party->Members.Num(),1);
        TestEqual(TEXT("No equipped pet clears the portrait"),CastChecked<UImage>(Party->GetWidgetFromName(TEXT("IMG_Pet")))->GetVisibility(),ESlateVisibility::Collapsed);
        TestTrue(TEXT("The empty pet tile uses a dragon texture"),
            Party->GetWidgetFromName(TEXT("EmptyPetBadge"))->IsVisible() && Picture(TEXT("IMG_EmptyPet")) != nullptr);
        TestTrue(TEXT("An empty pet slot has no caption"), Label(TEXT("TXT_PetName")).IsEmpty());
        // Register the menu through the real UI manager, then verify shared WASD rules.
        PC->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>()->SetHUD(Menu);
        const auto Config=FSlateApplication::Get().GetNavigationConfig();
        TestEqual(TEXT("Shared menus understand WASD"),Config->GetNavigationDirectionFromKey(FKeyEvent(EKeys::S,FModifierKeysState(),0,false,0,0)),EUINavigation::Down);
        auto Window=SNew(SWindow).ClientSize(FVector2D(300,70)).CreateTitleBar(false);auto Edit=SNew(SEditableText);Window->SetContent(Edit);
        FSlateApplication::Get().AddWindow(Window,false);FSlateApplication::Get().SetKeyboardFocus(Edit);
        TestEqual(TEXT("WASD remains text inside name fields"),Config->GetNavigationDirectionFromKey(FKeyEvent(EKeys::W,FModifierKeysState(),0,false,0,0)),EUINavigation::Invalid);
        FSlateApplication::Get().RequestDestroyWindow(Window);
        Menu->ReleaseSlateResources(true);
    }
    Player->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return !HasAnyErrors();
}
#endif
