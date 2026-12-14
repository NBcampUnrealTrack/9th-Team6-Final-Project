// 성장 작업대의 화면과 실제 상태 변화가 맞는지 검증합니다.
// 항목을 선택했을 때 조건을 검사하고, 완료한 성장만 기록되는지 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Life/Crafting/ICGrowthDesk.h"
#include "Data/Rows/Items/ICItemRows.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Save/Compatibility/ICSaveDataMigration.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGrowthDeskRules,"Isekai.GrowthDesk.Rules",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGrowthDeskRules::RunTest(const FString&)
{
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Player.HP=100;
    FICItemRow Book;Book.Kind=EPlayerItemKind::Consumable;Book.UseEffect=EICItemEffect::GrowthBook;Book.GrowthStat=EPlayerMainStat::Strength;Book.GrowthAmount=3;
    int32 Before=0,After=0;
    Player.MainStats.STR=12;
    TestTrue(TEXT("Player can read a growth book"),AICGrowthDesk::Preview(Player,Book,10000,Before,After));
    TestEqual(TEXT("Preview uses permanent stat"),Before,12);TestEqual(TEXT("Only selected stat is increased"),After,15);
    TestEqual(TEXT("Preview does not mutate character"),Player.MainStats.STR,12);
    FICCharacterState Companion=Player;Companion.CharacterId=TEXT("NPC_TEST");Companion.Kind=EICCharacterKind::Recruitable;Companion.Mode=EICCharacterMode::Companion;Companion.PartySlot=0;
    TestTrue(TEXT("Current companion eligible"),AICGrowthDesk::IsEligibleTarget(Companion));
    Companion.PartySlot=-1;TestFalse(TEXT("Recruited but not accompanying is excluded"),AICGrowthDesk::IsEligibleTarget(Companion));
    Companion.PartySlot=3;TestFalse(TEXT("Out-of-range party slot excluded"),AICGrowthDesk::IsEligibleTarget(Companion));
    Companion.PartySlot=0;Companion.HP=0;TestFalse(TEXT("Fallen companion excluded"),AICGrowthDesk::IsEligibleTarget(Companion));
    Player.MainStats.STR=9999;TestTrue(TEXT("Cap clips positive gain"),AICGrowthDesk::Preview(Player,Book,10000,Before,After));TestEqual(TEXT("No stat overflow"),After,10000);
    Player.MainStats.STR=10000;TestFalse(TEXT("At cap cannot consume"),AICGrowthDesk::Preview(Player,Book,10000,Before,After));
    Player.MainStats.STR=12;Book.GrowthStat=EPlayerMainStat::Charisma;TestFalse(TEXT("Retired charisma growth excluded"),AICGrowthDesk::Preview(Player,Book,10000,Before,After));
    Book.GrowthStat=EPlayerMainStat::Strength;Book.bDeprecated=true;TestFalse(TEXT("Retired book excluded"),AICGrowthDesk::IsGrowthBook(&Book));
    Book.bDeprecated=false;Book.UseEffect=EICItemEffect::Recovery;TestFalse(TEXT("Food is not a growth book"),AICGrowthDesk::IsGrowthBook(&Book));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGrowthBookSaveCompatibility,"Isekai.GrowthDesk.SaveCompatibility",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGrowthBookSaveCompatibility::RunTest(const FString&)
{
    FICWorldState State;
    const auto Item=[](FName ID,int32 Count){FPlayerItemInstance Value;Value.ItemID=ID;Value.Count=Count;Value.InstanceID=FGuid::NewGuid();return Value;};
    State.Inventory.Bag.Slots={Item(TEXT("ITM_ELIXIR_001"),2),Item(TEXT("ITM_BOOK_005"),3),Item(TEXT("ITM_TREASURE_BOOK_CON"),4),Item(TEXT("ITM_NEW_AXE"),1),Item(TEXT("ITM_NEW_PICKAXE"),1),Item(TEXT("ITM_R01_FISH_ROD"),1),Item(TEXT("ITM_R01_PLANT_03"),5)};
    State.Inventory.Bag.Slots[1].bLocked=true;
    const FGuid BookInstance=State.Inventory.Bag.Slots[1].InstanceID;
    State.Inventory.Storage.FindOrAdd(TEXT("CHEST_TEST")).Slots={Item(TEXT("ITM_ELIXIR_018"),7),Item(TEXT("ITM_NEW_AXE"),1)};
    State.Inventory.QuickSlots={TEXT("ITM_ELIXIR_001"),TEXT("ITM_R01_FISH_ROD")};
    State.Inventory.ItemReadyAtPlaySecond.Add(TEXT("ITM_ELIXIR_001"),100.);
    State.Inventory.ItemReadyAtPlaySecond.Add(TEXT("ITM_GROWTH_STR_01"),120.);
    ICSaveDataMigration::NormalizeInventoryIDs(State);
    TestEqual(TEXT("Legacy elixir becomes a book"),State.Inventory.Bag.Slots[0].ItemID,FName(TEXT("ITM_GROWTH_STR_01")));
    TestEqual(TEXT("Original +3 book retains potency"),State.Inventory.Bag.Slots[1].ItemID,FName(TEXT("ITM_GROWTH_DEX_03")));
    TestEqual(TEXT("Treasure book shares one definition"),State.Inventory.Bag.Slots[2].ItemID,FName(TEXT("ITM_GROWTH_CON_01")));
    TestEqual(TEXT("Book quantity survives"),State.Inventory.Bag.Slots[1].Count,3);
    TestEqual(TEXT("Book instance survives"),State.Inventory.Bag.Slots[1].InstanceID,BookInstance);
    TestTrue(TEXT("Book lock survives"),State.Inventory.Bag.Slots[1].bLocked);
    for(int32 Index=3;Index<=5;++Index)TestTrue(TEXT("Built-in tool vacates inventory slot"),State.Inventory.Bag.Slots[Index].IsEmpty());
    TestEqual(TEXT("Unrelated material survives"),State.Inventory.Bag.Slots[6].Count,5);
    const auto& Chest=State.Inventory.Storage.FindChecked(TEXT("CHEST_TEST"));
    TestEqual(TEXT("Stored books migrate without loss"),Chest.Slots[0].ItemID,FName(TEXT("ITM_GROWTH_LUK_05")));
    TestEqual(TEXT("Stored book quantity survives"),Chest.Slots[0].Count,7);
    TestTrue(TEXT("Stored tool is removed"),Chest.Slots[1].IsEmpty());
    TestTrue(TEXT("Fishing rod shortcut is removed"),State.Inventory.QuickSlots[1].IsNone());
    TestEqual(TEXT("Alias cannot shorten an existing cooldown"),State.Inventory.ItemReadyAtPlaySecond.FindChecked(TEXT("ITM_GROWTH_STR_01")),120.);
    ICSaveDataMigration::NormalizeInventoryIDs(State);
    TestEqual(TEXT("Repeating migration cannot duplicate books"),State.Inventory.Bag.Slots[1].Count,3);
    TestEqual(TEXT("Repeating migration cannot shrink inventory"),State.Inventory.Bag.Slots.Num(),7);
    return true;
}
#endif
