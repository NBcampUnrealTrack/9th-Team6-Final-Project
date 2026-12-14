// 프로젝트 기획 규칙이 설정과 실제 UI·플레이 조건에 반영됐는지 검사합니다.
// 정의만으로 판단하지 않고 해당 경로를 실행해 기대 동작을 비교합니다.

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Life/Survival/ICPlayerSurvival.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Combat/GAS/Simulation/ICCombatSimulation.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Time/ICTimeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Save/Compatibility/ICSaveDataMigration.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPlanRulesCheck,"IC.Runtime.ApprovedPlanRules",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPlanRulesCheck::RunTest(const FString& Parameters)
{
    FPlayerSurvivalState Survival;Survival.MaxSP=500;Survival.SP=500;
    TestEqual(TEXT("Full SP still sleeps two game hours"),Survival.CalculateSleepMinutes(1),120);
    Survival.SP=99;TestEqual(TEXT("Integer ceiling division"),Survival.CalculateSleepMinutes(3),134);
    Survival.SP=99.5f;TestEqual(TEXT("Fractional SP rounds missing SP up"),Survival.CalculateSleepMinutes(3),134);
    auto* GI=NewObject<UGameInstance>();auto* Definitions=NewObject<UICDefinitionSubsystem>(GI);
    Definitions->ConfigureCatalog(GetDefault<UICDefinitionSettings>()->Catalog.LoadSynchronous());
    FICWorldState World;FICCharacterState Member;Member.CharacterId=TEXT("NPC_R01_009");Member.Kind=EICCharacterKind::Recruitable;Member.Mode=EICCharacterMode::Companion;Member.PartySlot=0;Member.HP=1;Member.MP=0;Member.SP=0;Member.MaxSP=1;
    FICCharacterState Player;Player.CharacterId=TEXT("CHR_PLAYER");Player.Kind=EICCharacterKind::Player;Player.MainStats.CHA=10000;World.Characters.Add(Player.CharacterId,Player);
    TestTrue(TEXT("Living companion recovers"),ICCombatSimulation::RecoverFromSleep(Member,World,Definitions));
    TestEqual(TEXT("Companion HP full"),Member.HP,Member.MaxHP);TestEqual(TEXT("Companion MP full"),Member.MP,Member.MaxMP);
    const float HP=Member.MaxHP;World.Characters.FindChecked(Player.CharacterId).MainStats.CHA=1;
    ICCombatSimulation::RecoverFromSleep(Member,World,Definitions);
    TestEqual(TEXT("Retired player CHA cannot scale companion HP"),Member.MaxHP,HP);
    Member.LifeState=EICCharacterLifeState::Downed;Member.HP=0;Member.MP=7;
    TestFalse(TEXT("Sleep cannot revive downed companions"),ICCombatSimulation::RecoverFromSleep(Member,World,Definitions));
    TestEqual(TEXT("Downed HP unchanged"),Member.HP,0.f);TestEqual(TEXT("Downed MP unchanged"),Member.MP,7.f);
    TestFalse(TEXT("Legacy CHA growth rejected"),Player.MainStats.Set(EICMainStat::CHA,2));
    auto* Time=NewObject<UICTimeSubsystem>(GI);const auto Before=Time->GetClock();Time->JumpGameMinutes(120);
    TestEqual(TEXT("Sleep advances only GameClock"),Time->GetClock().GameMinute,Before.GameMinute+120);
    TestEqual(TEXT("PlayClock stays fixed"),Time->GetClock().PlaySecond,Before.PlaySecond);
    auto* Inventory=NewObject<UICInventoryComponent>();Inventory->BeginStaging(Definitions,0);
    TestFalse(TEXT("A chest can never expand to three stages"),Inventory->SetHomeStorageStage(3));
    TestEqual(TEXT("Each chest is fixed at forty slots"),Inventory->GetSnapshot().Storage.FindChecked(TEXT("PlayerHome")).Slots.Num(),40);
    TestFalse(TEXT("Stage 4 rejected"),Inventory->SetHomeStorageStage(4));
    auto Legacy=Inventory->GetSnapshot();auto& Slots=Legacy.Storage.FindChecked(TEXT("PlayerHome")).Slots;
    Slots.SetNum(160);FPlayerItemInstance Gift;Gift.ItemID=TEXT("ITM_R01_FOOD_15");Gift.Count=1;Gift.InstanceID=FGuid::NewGuid();Slots[130]=Gift;
    TestFalse(TEXT("New inventory transactions reject expanded chests"),Inventory->ApplySnapshot(Legacy));
    FICWorldState Old;Old.Inventory=Legacy;ICSaveDataMigration::NormalizeInventoryIDs(Old);
    if(!TestTrue(TEXT("Old expanded saves compact into forty slots"),Inventory->ApplySnapshot(Old.Inventory)))return false;
    if(!TestTrue(TEXT("Compacted old item can be withdrawn"),Inventory->Transfer(TEXT("PlayerHome"),0,false)))return false;
    Legacy=Inventory->GetSnapshot();
    TestEqual(TEXT("Withdrawal preserves forty slots"),Legacy.Storage.FindChecked(TEXT("PlayerHome")).Slots.Num(),40);
    for(int32 Index=0;Index<40;++Index){auto Full=Gift;Full.Count=99;Full.InstanceID=FGuid::NewGuid();Legacy.Storage.FindChecked(TEXT("PlayerHome")).Slots[Index]=Full;}
    TestTrue(TEXT("Legacy full storage snapshot accepted"),Inventory->ApplySnapshot(Legacy));
    TestFalse(TEXT("New deposit cannot use legacy overflow slots"),Inventory->Transfer(TEXT("PlayerHome"),0,true));
    TestEqual(TEXT("Failed legacy deposit preserves bag item"),Inventory->CountItem(Gift.ItemID),1);
    Old.Inventory=Legacy;Old.Inventory.Storage[TEXT("PlayerHome")].Slots.SetNum(160);Old.Inventory.Storage[TEXT("PlayerHome")].Slots[130]=Gift;Old.Inventory.Storage[TEXT("PlayerHome")].Slots[130].InstanceID=FGuid::NewGuid();
    ICSaveDataMigration::NormalizeInventoryIDs(Old);TestEqual(TEXT("Full legacy container stays forty slots"),Old.Inventory.Storage[TEXT("PlayerHome")].Slots.Num(),40);
    TestTrue(TEXT("Legacy overflow stays in a saved non-expiring recovery drop"),Old.Drops.Num()==1&&Old.Drops[0].bStorageRecovery&&Old.Drops[0].Contents.Num()==1);
    FICDefinitionResult Result;
    const auto* Rules=Definitions->Find<FICInventorySettingsRow>(TEXT("CFG_INVENTORY_001"),Result);
    if(TestNotNull(TEXT("Actual inventory DT resolves"),Rules))TestEqual(TEXT("Actual drop lifetime is ten PlayClock minutes"),Rules->DropLifetimePlaySeconds,600.);
    const auto* Recipe=Definitions->Find<FICRecipeRow>(TEXT("RCP_R01_COOK_19"),Result);
    if(TestNotNull(TEXT("Chicken recipe resolves"),Recipe))TestTrue(TEXT("Roast chicken needs two real chicken meat"),Recipe->Ingredients.Num()==1&&Recipe->Ingredients[0].ItemID==TEXT("ITM_R01_CHICKEN_MEAT")&&Recipe->Ingredients[0].Count==2);
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICRetiredGatheringItemsMigrationCheck,"IC.Runtime.RetiredGatheringItemsMigration",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICRetiredGatheringItemsMigrationCheck::RunTest(const FString& Parameters)
{
    const TArray<TPair<FName,FName>> Cases={
        {TEXT("ITM_R01_FISH_01"),TEXT("ITM_FSH_NEW_R01_01")},{TEXT("ITM_R01_FISH_02"),TEXT("ITM_FSH_NEW_R01_02")},
        {TEXT("ITM_R01_FISH_03"),TEXT("ITM_FSH_NEW_R01_03")},{TEXT("ITM_R01_FISH_04"),TEXT("ITM_FSH_NEW_R01_01")},
        {TEXT("ITM_R01_FISH_05"),TEXT("ITM_FSH_NEW_R01_02")},{TEXT("ITM_R01_FISH_06"),TEXT("ITM_FSH_NEW_R01_03")},
        {TEXT("ITM_R01_FISH_07"),TEXT("ITM_FSH_NEW_R01_01")},{TEXT("ITM_R01_FISH_08"),TEXT("ITM_FSH_NEW_R01_02")},
        {TEXT("ITM_R01_FISH_09"),TEXT("ITM_FSH_NEW_R01_03")},{TEXT("ITM_R01_FISH_10"),TEXT("ITM_FSH_NEW_R01_01")},
        {TEXT("ITM_R01_ORE_01"),TEXT("ITM_NEW_R01_M01")},{TEXT("ITM_R01_ORE_02"),TEXT("ITM_NEW_R01_M02")},
        {TEXT("ITM_R01_ORE_03"),TEXT("ITM_NEW_R01_M03")},{TEXT("ITM_R01_ORE_04"),TEXT("ITM_NEW_R01_M04")},
        {TEXT("ITM_R01_ORE_05"),TEXT("ITM_NEW_R01_M05")},{TEXT("ITM_R01_ORE_06"),TEXT("ITM_NEW_R02_M01")},
        {TEXT("ITM_MAT_003"),TEXT("ITM_NEW_R01_M01")}};
    FICWorldState State;
    State.Inventory.Bag.Slots.Reset();
    for(const auto& Case:Cases)
    {
        auto& Item=State.Inventory.Bag.Slots.AddDefaulted_GetRef();
        Item.ItemID=Case.Key;Item.Count=3;Item.InstanceID=FGuid::NewGuid();
    }
    const FGuid JobKey=FGuid::NewGuid();
    auto& Job=State.ProductionJobs.Add(JobKey);Job.ProductionID=TEXT("PRD_R01_MINE_06");
    Job.Materials.AddDefaulted_GetRef().ItemID=TEXT("ITM_R01_ORE_06");
    ICSaveDataMigration::NormalizeInventoryIDs(State);
    for(int32 Index=0;Index<Cases.Num();++Index)
    {
        TestEqual(TEXT("Retired item resolves to a surviving definition"),State.Inventory.Bag.Slots[Index].ItemID,Cases[Index].Value);
        TestEqual(TEXT("Migration preserves the stack count"),State.Inventory.Bag.Slots[Index].Count,3);
    }
    TestEqual(TEXT("Queued production migrates"),State.ProductionJobs.FindChecked(JobKey).ProductionID,FName(TEXT("PRD_NEW_R02_M01")));
    TestEqual(TEXT("Reserved material migrates"),State.ProductionJobs.FindChecked(JobKey).Materials[0].ItemID,FName(TEXT("ITM_NEW_R02_M01")));
    ICSaveDataMigration::NormalizeInventoryIDs(State);
    for(int32 Index=0;Index<Cases.Num();++Index)
        TestEqual(TEXT("Repeated migration is stable"),State.Inventory.Bag.Slots[Index].ItemID,Cases[Index].Value);
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICRecipeMasteryXPCheck,"IC.Runtime.RecipeMasteryXP",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICRecipeMasteryXPCheck::RunTest(const FString& Parameters)
{
    FICLifeMasteryRow Rank;Rank.Level=1;Rank.GrantedXP=5;
    TestEqual(TEXT("Existing recipes use track XP"),UICLifeMasterySubsystem::AwardAmount(Rank,0),5);
    TestEqual(TEXT("A recipe can specify its own XP"),UICLifeMasterySubsystem::AwardAmount(Rank,23),23);
    TestEqual(TEXT("Negative recipe values do not subtract XP"),UICLifeMasterySubsystem::AwardAmount(Rank,-1),5);
    Rank.Level=10;
    TestEqual(TEXT("The level cap is preserved"),UICLifeMasterySubsystem::AwardAmount(Rank,23),0);
    return !HasAnyErrors();
}
#endif
