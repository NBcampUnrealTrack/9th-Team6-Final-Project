// 가방과 장비 화면의 목록, 입력, 실제 장착 결과를 검사합니다.
// 가방 데이터와 메뉴가 같은 아이템을 보여 주고 각 기능으로 이어지는지 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/GridPanel.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICInventoryMenuCheck,"IC.UI.InventoryMenu",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICInventoryMenuCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);
    Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);World->InitializeActorsForPlay(FURL(),false);
    auto* PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
    auto* Player=World->SpawnActor<AICPlayerCharacter>();Player->EnableCombat(true,true);PC->Possess(Player);
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    FICWorldState Data;Data.bPlayerCreated=true;Data.PlayerName=TEXT("인벤토리");Data.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;Data.Characters.Add(P.CharacterId,P);
    TestTrue(TEXT("Initialize actual world inventory"),State->RestoreState(Data));Player->InitializeState(P.CharacterId);Player->Inventory->BindWorldState(State);
    PC->bCreated=true;PC->Menu=TEXT("Pause");auto* Inv=Player->Inventory.Get();
    const auto Class=LoadClass<UICGameplayWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_GameHUD.WBP_GameHUD_C"));
    auto* HUD=Class?CreateWidget<UICGameplayWidget>(PC,Class):nullptr;
    auto* Menu=HUD?Cast<UICGameMenuWidget>(HUD->GetWidgetFromName(TEXT("GameMenu"))):nullptr;
    auto* UI=Menu?Cast<UICInventoryMenuWidget>(Menu->GetWidgetFromName(TEXT("InventoryContent"))):nullptr;
    if(TestNotNull(TEXT("Inventory has its own embedded WBP"),UI))
    {
        const auto Slate=Menu->TakeWidget();
        TestTrue(TEXT("Inventory top tab opens"),Menu->SelectTab(TEXT("Inventory")));
        auto* Detail=CastChecked<UICInventoryItemPopupWidget>(UI->GetWidgetFromName(TEXT("ItemPopup")));
        TestNull(TEXT("Left detail gives its full width to text"),Detail->GetWidgetFromName(TEXT("IMG_Item")));
        const auto Click=[](UUserWidget* Widget,const TCHAR* Name){CastChecked<UButton>(Widget->GetWidgetFromName(Name))->OnClicked.Broadcast();};
        const auto Caption=[](UUserWidget* Widget,const TCHAR* Name){return CastChecked<UTextBlock>(Widget->GetWidgetFromName(Name))->GetText().ToString();};
        const auto Cell=[UI](int32 Index)
        {return CastChecked<UICInventorySlotWidget>(UI->GetWidgetFromName(FName(*FString::Printf(TEXT("VisibleSlot%d"),Index))));};
        const auto IndexOf=[Inv](FName Item)
        {return Inv->GetSnapshot().Bag.Slots.IndexOfByPredicate([Item](const auto& Slot){return !Slot.IsEmpty()&&Slot.ItemID==Item;});};
        const auto OpenVisible=[&](FName ID)
        {
            const auto* Def=Inv->Find(ID);if(!Def)return false;
            for(int32 Page=0;Page<5;++Page)
            {
                const int32 Before=UI->PageIndex;
                for(int32 Index=0;Index<10;++Index)
                    if(Cell(Index)->GetIsEnabled()&&(Caption(Cell(Index),TEXT("TXT_Name"))==Def->DisplayName.ToString()||
                        Caption(Cell(Index),TEXT("TXT_Name")).StartsWith(Def->DisplayName.ToString()+TEXT(" · "))))
                    {Click(Cell(Index),TEXT("BTN_Select"));return UI->bDetailOpen;}
                Click(UI,TEXT("BTN_NextPage"));if(UI->PageIndex==Before)return false;
            }
            return false;
        };
        const FName Potion=TEXT("ITM_CONS_001"),Tea=TEXT("ITM_PLAN_PROLOGUE_APPLE_TEA_01"),Quest=TEXT("ITM_QST_001");
        const FName Weapons[]={TEXT("EQP_WPN_SWORD_001"),TEXT("EQP_WPN_BOW_001"),TEXT("EQP_WPN_STAFF_001"),TEXT("EQP_NEW_WAND_01")};
        TestEqual(TEXT("The displayed page always has ten cells"),CastChecked<UGridPanel>(UI->GetWidgetFromName(TEXT("ItemGrid")))->GetChildrenCount(),10);
        TestEqual(TEXT("Forty physical bag slots"),Inv->GetSnapshot().Bag.Slots.Num(),40);
        TestNull(TEXT("The quest-only tab is removed"),UI->GetWidgetFromName(TEXT("TAB_Quest")));
        TestEqual(TEXT("All opens with four pages"),Caption(UI,TEXT("TXT_Page")),FString(TEXT("1 / 4")));
        auto* Previous = CastChecked<UButton>(UI->GetWidgetFromName(TEXT("BTN_PreviousPage")));
        auto* Next = CastChecked<UButton>(UI->GetWidgetFromName(TEXT("BTN_NextPage")));
        const auto* Arrow = LoadObject<UObject>(nullptr, TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/GiftPicker/T_IC_Gift_Arrow.T_IC_Gift_Arrow"));
        TestNotNull(TEXT("Gift selector arrow texture is available"), Arrow);
        TestTrue(TEXT("Both bag page arrows reuse the gift selector art"),
            Previous->GetStyle().Normal.GetResourceObject() == Arrow && Next->GetStyle().Normal.GetResourceObject() == Arrow);
        TestFalse(TEXT("The first page disables its left arrow"), Previous->GetIsEnabled());
        Click(UI,TEXT("BTN_NextPage"));TestEqual(TEXT("Next page shows the second ten cells"),Cell(0)->CellIndex,10);
        TestTrue(TEXT("The second page enables both arrows"), Previous->GetIsEnabled() && Next->GetIsEnabled());
        Click(UI,TEXT("BTN_PreviousPage"));TestEqual(TEXT("Previous page returns to the first ten cells"),Cell(0)->CellIndex,0);
        TestTrue(TEXT("Add real quest and consumable stacks"),Inv->AddItem(Quest,2,false)&&Inv->AddItem(Potion,7,false)&&Inv->AddItem(Tea,4,false));
        TestTrue(TEXT("Quest items appear under All"),OpenVisible(Quest));
        TestFalse(TEXT("Quest items cannot be discarded"),Detail->GetWidgetFromName(TEXT("BTN_Trash"))->GetIsEnabled());
        const FName IllustratedDish = TEXT("ITM_PLAN_REGION_DISH_015");
        if (TestTrue(TEXT("An illustrated dish can enter and be selected in the ordinary bag"), Inv->AddItem(IllustratedDish, 1, false) && OpenVisible(IllustratedDish)))
        {
            const auto* Icon = CastChecked<UImage>(Cell(UI->SelectedItem % 10)->GetWidgetFromName(TEXT("IMG_Icon")));
            const auto* Texture = Icon->GetBrush().GetResourceObject();
            TestTrue(TEXT("The bag displays the imported finished dish texture"), Texture &&
                Texture->GetFName() == TEXT("T_IC_WC_Production_ITM_PLAN_REGION_DISH_015"));
        }
        TestTrue(TEXT("Potion visible under All"),OpenVisible(Potion));
        TestNotNull(TEXT("Right-hand bag cells keep their item icons"),
            CastChecked<UImage>(Cell(UI->SelectedItem%10)->GetWidgetFromName(TEXT("IMG_Icon")))->GetBrush().GetResourceObject());
        auto* NameCell=Cell(UI->SelectedItem%10);
        auto* Backing=Cast<UBorder>(NameCell->GetWidgetFromName(TEXT("BagNamePanel")));
        if (TestNotNull(TEXT("The bag slot's designer supplies the name panel"), Backing))
        {
            NameCell->Present(NameCell->CellIndex,FText::FromString(TEXT("아주 긴 아이템 이름이 필요한 가방 카드 검증용 이름")),nullptr,1,true);
            TestTrue(TEXT("A long name gets a readable background above the icon"),Backing->GetBrushColor().A>.8f);
        }
        UI->RefreshInventory();
        TestTrue(TEXT("All has the direct discard action"),Detail->GetWidgetFromName(TEXT("BTN_Trash"))->IsVisible());
        Click(Detail,TEXT("BTN_Trash"));TestEqual(TEXT("One click removes precisely one item"),Inv->CountItem(Potion),6);
        Click(Detail,TEXT("BTN_Trash"));TestEqual(TEXT("Repeated clicks retain stack selection"),Inv->CountItem(Potion),5);
        TestTrue(TEXT("A locked consumable is protected"),Inv->ToggleLock(IndexOf(Potion)));
        TestFalse(TEXT("Locked stack cannot be discarded"),UI->BeginTrash());
        Inv->ToggleLock(IndexOf(Potion));

        const FName Seed=TEXT("ITM_NEW_SEED_R01_01_S");
        if(TestTrue(TEXT("Add a playable grade-S seed"),Inv->AddItem(Seed,1,false))&&TestTrue(TEXT("Seed detail opens in All"),OpenVisible(Seed)))
        {
            auto* SeedCell=Cell(UI->SelectedItem%10);
            TestEqual(TEXT("Seed grade still appears in the bag"),Caption(SeedCell,TEXT("TXT_SeedGrade")),FString(TEXT("S")));
            TestEqual(TEXT("Seed detail has the same grade"),Caption(Detail,TEXT("TXT_SeedGrade")),FString(TEXT("S")));
        }
        const FName SunflowerSeed = TEXT("ITM_R01_SEED_05");
        if (TestTrue(TEXT("The gathered sunflower seed is visible in the bag"), Inv->AddItem(SunflowerSeed, 1, false) && OpenVisible(SunflowerSeed)))
        {
            const auto* Icon = CastChecked<UImage>(Cell(UI->SelectedItem % 10)->GetWidgetFromName(TEXT("IMG_Icon")));
            const auto* Texture = Icon->GetBrush().GetResourceObject();
            TestTrue(TEXT("The sunflower seed uses its own watercolor texture"), Texture &&
                Texture->GetFName() == TEXT("T_IC_WC_Production_ITM_R01_SEED_05"));
        }

        Click(UI,TEXT("TAB_Use"));
        TestTrue(TEXT("Use displays both food and a regular consumable"),OpenVisible(Tea)&&OpenVisible(Potion));
        for(int32 Index=0;Index<10;++Index)
            if(Cell(Index)->GetIsEnabled())
                TestFalse(TEXT("Quest items and seed materials are outside Use"),
                    Caption(Cell(Index),TEXT("TXT_Name"))==Inv->Find(Quest)->DisplayName.ToString()||Caption(Cell(Index),TEXT("TXT_Name"))==Inv->Find(Seed)->DisplayName.ToString());
        TestFalse(TEXT("Use does not expose discard"),Detail->GetWidgetFromName(TEXT("BTN_Trash"))->IsVisible());
        Click(Detail,TEXT("BTN_Quick"));
        TestTrue(TEXT("Quick picker is a real modal"),UI->bPickingQuickSlot&&!Menu->SelectTab(TEXT("Party")));
        TestFalse(TEXT("Confirmation waits for a slot"),UI->GetWidgetFromName(TEXT("BTN_AcceptQuick"))->GetIsEnabled());
        TestTrue(TEXT("Select a quick slot"),UI->ChooseQuickSlot(2));
        TestTrue(TEXT("Selecting alone does not bind the slot"),Inv->GetSnapshot().QuickSlots[2].IsNone());
        Click(UI,TEXT("BTN_CancelQuick"));TestFalse(TEXT("Cancel closes picker"),UI->IsBusy());
        Click(Detail,TEXT("BTN_Quick"));
        auto* Choice=CastChecked<UICInventorySlotWidget>(UI->GetWidgetFromName(TEXT("QuickChoice2")));
        Click(Choice,TEXT("BTN_Select"));Click(UI,TEXT("BTN_AcceptQuick"));
        TestEqual(TEXT("Confirm binds the actual inventory slot"),Inv->GetSnapshot().QuickSlots[2],Potion);
        auto* Quick=CastChecked<UICInventorySlotWidget>(UI->GetWidgetFromName(TEXT("QuickSlot2")));
        TestNotNull(TEXT("Quick assignment refreshes the visible icon"),CastChecked<UImage>(Quick->GetWidgetFromName(TEXT("IMG_Icon")))->GetBrush().GetResourceObject());
        const auto NameFor=[&](const TCHAR* Prefix){return FName(*FString::Printf(TEXT("%s%d"),Prefix,UI->SelectedItem%10));};
        TestTrue(TEXT("Bound consumable displays its green badge"),UI->GetWidgetFromName(NameFor(TEXT("QuickBadge")))->IsVisible());
        TestEqual(TEXT("Bound item offers immediate removal"),Caption(Detail,TEXT("BTN_Quick_Text")),FString(TEXT("퀵슬롯 해제")));
        Click(Detail,TEXT("BTN_Quick"));
        TestTrue(TEXT("Removing clears the real quick slot"),Inv->GetSnapshot().QuickSlots[2].IsNone());
        TestFalse(TEXT("Removing hides the green badge immediately"),UI->GetWidgetFromName(NameFor(TEXT("QuickBadge")))->IsVisible());
        Player->GetICAbilitySystem()->SetVitals(30,100,300);
        Click(Detail,TEXT("BTN_Use"));
        TestEqual(TEXT("Use consumes one from the bag"),Inv->CountItem(Potion),4);
        TestTrue(TEXT("Use immediately displays the real remaining cooldown"),PC->GetItemCooldown(Potion)>0.&&UI->GetWidgetFromName(NameFor(TEXT("Cooldown")))->IsVisible());
        TestFalse(TEXT("Use is disabled during the cooldown"),Detail->GetWidgetFromName(TEXT("BTN_Use"))->GetIsEnabled());
        Click(Detail,TEXT("BTN_Use"));TestEqual(TEXT("A repeated click cannot use during cooldown"),Inv->CountItem(Potion),4);
        Click(Detail,TEXT("BTN_Quick"));UI->ChooseQuickSlot(3);
        Inv->Consume(Potion,1);UI->ResolveConfirmation(true);
        TestTrue(TEXT("A stale consumable selection cannot bind"),Inv->GetSnapshot().QuickSlots[3].IsNone());

        for(FName Weapon:Weapons)
        {
            TestTrue(TEXT("Real weapon is available"),Inv->AddItem(Weapon,1,false));
            TestTrue(TEXT("Populate the separate family slot"),Inv->Equip(IndexOf(Weapon)));
        }
        const FName NPC=TEXT("NPC_R01_002");
        State->EnsureCharacter(NPC,EICCharacterKind::Recruitable);State->SetAffinity(NPC,300);State->SetPartySlot(NPC,0);
        Click(UI,TEXT("TAB_Weapons"));
        TestEqual(TEXT("Player and companion appear in the weapon roster"),UI->Members.Num(),2);
        TestNull(TEXT("Equipped weapon panel contains no character name"),UI->GetWidgetFromName(TEXT("TXT_CharacterName")));
        for(int32 Index=0;Index<4;++Index)
            TestTrue(TEXT("Player has four family icons"),UI->GetWidgetFromName(FName(*FString::Printf(TEXT("WeaponFamilyIcon%d"),Index)))->IsVisible());
        auto* Sword=CastChecked<UICInventorySlotWidget>(UI->GetWidgetFromName(TEXT("Equipment0")));
        Click(Sword,TEXT("BTN_Select"));
        auto* Confirm=CastChecked<UICItemConfirmWidget>(UI->GetWidgetFromName(TEXT("ItemConfirm")));
        TestTrue(TEXT("Clicking equipped weapon offers confirmation"),UI->bConfirming);
        TestEqual(TEXT("Unequip is explicitly named"),Caption(Confirm,TEXT("BTN_Accept_Text")),FString(TEXT("장착해제")));
        TestEqual(TEXT("Showing the modal leaves the sword equipped"),Inv->GetWeaponLoadout()[0].ItemID,Weapons[0]);
        Click(Confirm,TEXT("BTN_Cancel"));
        TestEqual(TEXT("Cancel keeps the equipped sword"),Inv->GetWeaponLoadout()[0].ItemID,Weapons[0]);
        Click(Sword,TEXT("BTN_Select"));Click(Confirm,TEXT("BTN_Accept"));
        TestTrue(TEXT("Accept returns the sword to its bag"),Inv->GetWeaponLoadout()[0].IsEmpty()&&IndexOf(Weapons[0])!=INDEX_NONE);
        TestTrue(TEXT("Bag weapons display detail and equip action"),OpenVisible(Weapons[0])&&Detail->GetWidgetFromName(TEXT("BTN_Equip"))->IsVisible());
        Click(Detail,TEXT("BTN_Equip"));TestEqual(TEXT("Equipping from the bag updates the correct family"),Inv->GetWeaponLoadout()[0].ItemID,Weapons[0]);
        TestTrue(TEXT("Select the companion weapon view"),UI->SelectMember(1));
        TestTrue(TEXT("Companion has one full weapon panel"),UI->GetWidgetFromName(TEXT("WeaponFrame0"))->IsVisible()&&!UI->GetWidgetFromName(TEXT("WeaponFrame1"))->IsVisible());
        TestFalse(TEXT("Companion displays current weapon details"),Caption(UI,TEXT("TXT_CompanionWeapon")).IsEmpty());
        const FGuid Original=State->GetSnapshot(NPC).Equipment[0].InstanceID;
        Inv->AddItem(Weapons[2],1,false);
        TestTrue(TEXT("Show an incompatible staff in the bag"),OpenVisible(Weapons[2]));
        TestFalse(TEXT("Wrong-family equip is still blocked"),UI->EquipSelected());
        TestEqual(TEXT("A rejected equip preserves companion state"),State->GetSnapshot(NPC).Equipment[0].InstanceID,Original);

        const auto Saved=State->ExportState();State->SetPartySlot(NPC,INDEX_NONE);
        TestTrue(TEXT("Inventory can reload the party"),State->RestoreState(Saved));
        UI->RefreshInventory();TestEqual(TEXT("Restored companion is selectable"),UI->Members.Num(),2);
        Menu->ReleaseSlateResources(true);
    }
    Player->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return !HasAnyErrors();
}
#endif
