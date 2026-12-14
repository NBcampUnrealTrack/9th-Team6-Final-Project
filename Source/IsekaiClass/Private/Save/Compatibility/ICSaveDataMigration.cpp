// 이전 저장 구조와 아이템 ID를 현재 프로젝트에 맞게 정리합니다.
// 가방, 장비, 단축 슬롯처럼 같은 아이템을 가리키는 여러 기록에 일관된 변환을 적용합니다.

#include "Save/Compatibility/ICSaveDataMigration.h"
#include "Life/Production/ICBuiltInTools.h"
#include "Inventory/Types/ICGrowthBookIDs.h"
#include "Debug/ICLog.h"
#include "Engine/DataTable.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "Data/Rows/Life/ICRecipeRow.h"
#include "Data/Rows/Items/ICItemRows.h"

namespace
{
void NormalizeSharedSkills(FICWorldState& State)
{
    // The four retired player-only starters now use the same definitions as NPCs.
    static const TMap<FName,FName> Aliases={
        {TEXT("SKL_START_SWORD_001"),TEXT("SKL_NPC_R01_002")},
        {TEXT("SKL_START_BOW_001"),TEXT("SKL_NPC_R01_004")},
        {TEXT("SKL_START_STAFF_001"),TEXT("SKL_NPC_R01_001")},
        {TEXT("SKL_START_WAND_001"),TEXT("SKL_NPC_R01_003")}};
    const auto Canonical=[](FName ID){const auto* Mapped=Aliases.Find(ID);return Mapped?*Mapped:ID;};
    State.FirstSkill=Canonical(State.FirstSkill);
    for(auto& Pair:State.Characters)
    {
        auto& Character=Pair.Value;
        TSet<FName> Skills;for(FName ID:Character.UnlockedSkillIDs)Skills.Add(Canonical(ID));
        Character.UnlockedSkillIDs=MoveTemp(Skills);
        for(auto& Equipped:Character.EquippedWeaponSkills)Equipped.Value=Canonical(Equipped.Value);
        TMap<FName,double> Cooldowns;
        for(const auto& Cooldown:Character.Combat.SkillReadyAtPlaySecond)
        {
            // Merging an acquired NPC skill with its old starter must not shorten a cooldown.
            const FName ID=Canonical(Cooldown.Key);
            if(auto* Existing=Cooldowns.Find(ID))*Existing=FMath::Max(*Existing,Cooldown.Value);
            else Cooldowns.Add(ID,Cooldown.Value);
        }
        Character.Combat.SkillReadyAtPlaySecond=MoveTemp(Cooldowns);
    }
}
}

// 옛 저장에서 이름을 바꿨거나 교체한 품목 ID를 현재 게임의 ID로 맞춥니다.
// 같은 장비라도 보관 위치가 다를 수 있어 가방·장착·저장 기록에서 일관되게 변환합니다.
void ICSaveDataMigration::NormalizeInventoryIDs(FICWorldState& State)
{
    IC_TRACE_FUNCTION();
    NormalizeSharedSkills(State);
    static const TMap<FName,FName> ItemIDs={
        {TEXT("PotionHP"),TEXT("ITM_CONS_001")},{TEXT("Food"),TEXT("ITM_FOOD_001")},{TEXT("BookSTR"),TEXT("ITM_ELIXIR_001")},
        {TEXT("ITM_BOOK_001"),TEXT("ITM_ELIXIR_001")},{TEXT("ITM_BOOK_002"),TEXT("ITM_ELIXIR_002")},{TEXT("ITM_BOOK_003"),TEXT("ITM_ELIXIR_003")},
        {TEXT("ITM_BOOK_004"),TEXT("ITM_ELIXIR_004")},{TEXT("ITM_BOOK_005"),TEXT("ITM_ELIXIR_005")},{TEXT("ITM_BOOK_006"),TEXT("ITM_ELIXIR_006")},
        {TEXT("ITM_BOOK_007"),TEXT("ITM_ELIXIR_007")},{TEXT("ITM_BOOK_008"),TEXT("ITM_ELIXIR_008")},{TEXT("ITM_BOOK_009"),TEXT("ITM_ELIXIR_009")},
        {TEXT("ITM_BOOK_010"),TEXT("ITM_ELIXIR_010")},{TEXT("ITM_BOOK_011"),TEXT("ITM_ELIXIR_011")},{TEXT("ITM_BOOK_012"),TEXT("ITM_ELIXIR_012")},
        {TEXT("ITM_BOOK_016"),TEXT("ITM_ELIXIR_016")},{TEXT("ITM_BOOK_017"),TEXT("ITM_ELIXIR_017")},{TEXT("ITM_BOOK_018"),TEXT("ITM_ELIXIR_018")},
        {TEXT("Wood"),TEXT("ITM_R01_PLANT_03")},{TEXT("Ticket"),TEXT("ITM_TKT_001")},{TEXT("QuestRing"),TEXT("ITM_QST_001")},
        {TEXT("ITM_MAT_001"),TEXT("ITM_R01_PLANT_03")},{TEXT("ITM_MAT_002"),TEXT("ITM_R01_CROP_01")},{TEXT("ITM_MAT_003"),TEXT("ITM_NEW_R01_M01")},
        // Preserve existing inventory and queued materials after the prototype fish and ore are retired.
        {TEXT("ITM_R01_FISH_01"),TEXT("ITM_FSH_NEW_R01_01")},{TEXT("ITM_R01_FISH_02"),TEXT("ITM_FSH_NEW_R01_02")},
        {TEXT("ITM_R01_FISH_03"),TEXT("ITM_FSH_NEW_R01_03")},{TEXT("ITM_R01_FISH_04"),TEXT("ITM_FSH_NEW_R01_01")},
        {TEXT("ITM_R01_FISH_05"),TEXT("ITM_FSH_NEW_R01_02")},{TEXT("ITM_R01_FISH_06"),TEXT("ITM_FSH_NEW_R01_03")},
        {TEXT("ITM_R01_FISH_07"),TEXT("ITM_FSH_NEW_R01_01")},{TEXT("ITM_R01_FISH_08"),TEXT("ITM_FSH_NEW_R01_02")},
        {TEXT("ITM_R01_FISH_09"),TEXT("ITM_FSH_NEW_R01_03")},{TEXT("ITM_R01_FISH_10"),TEXT("ITM_FSH_NEW_R01_01")},
        {TEXT("ITM_R01_ORE_01"),TEXT("ITM_NEW_R01_M01")},{TEXT("ITM_R01_ORE_02"),TEXT("ITM_NEW_R01_M02")},
        {TEXT("ITM_R01_ORE_03"),TEXT("ITM_NEW_R01_M03")},{TEXT("ITM_R01_ORE_04"),TEXT("ITM_NEW_R01_M04")},
        {TEXT("ITM_R01_ORE_05"),TEXT("ITM_NEW_R01_M05")},{TEXT("ITM_R01_ORE_06"),TEXT("ITM_NEW_R02_M01")},
        {TEXT("ITEM_P0_01"),TEXT("ITM_R01_FOOD_15")},{TEXT("ITM_MAT_PORK"),TEXT("ITM_R01_RANCH_03")},
        {TEXT("ITM_MAT_GREEN_HERB"),TEXT("ITM_R01_PLANT_05")},{TEXT("ITEM_HERO_GIFT"),TEXT("ITM_R01_FOOD_19")},
        {TEXT("ITM_BOOK_013"),TEXT("ITM_ELIXIR_001")},{TEXT("ITM_BOOK_014"),TEXT("ITM_ELIXIR_002")},{TEXT("ITM_BOOK_015"),TEXT("ITM_ELIXIR_003")},
        {TEXT("ITEM_R01_01"),TEXT("ITM_R01_PLANT_01")},{TEXT("ITEM_R01_02"),TEXT("ITM_R01_PLANT_02")},
        {TEXT("ITEM_R01_03"),TEXT("ITM_R01_PLANT_03")},{TEXT("ITEM_R01_04"),TEXT("ITM_R01_PLANT_04")},
        {TEXT("ITEM_R01_05"),TEXT("ITM_R01_PLANT_05")},{TEXT("ITEM_R01_06"),TEXT("ITM_R01_PLANT_06")},
        {TEXT("ITEM_R01_07"),TEXT("ITM_R01_PLANT_07")},{TEXT("ITEM_R01_08"),TEXT("ITM_R01_PLANT_08")},
        {TEXT("ITEM_R01_09"),TEXT("ITM_R01_PLANT_09")},{TEXT("ITEM_R01_10"),TEXT("ITM_R01_PLANT_10")},{TEXT("ITEM_R01_11"),TEXT("ITM_R01_CROP_01")},
        {TEXT("Sword"),TEXT("EQP_WPN_SWORD_001")},{TEXT("Bow"),TEXT("EQP_WPN_BOW_001")},{TEXT("Staff"),TEXT("EQP_WPN_STAFF_001")},
        {TEXT("HealBook"),TEXT("EQP_NEW_WAND_01")},{TEXT("Clothes"),TEXT("EQP_ARM_001")},{TEXT("Ring"),TEXT("EQP_RNG_001")},{TEXT("Necklace"),TEXT("EQP_NCK_001")}};
    static const TMap<FName,FName> OptionIDs={
        {TEXT("Attack"),TEXT("OPT_ATTACK")},{TEXT("Defense"),TEXT("OPT_DEFENSE")},{TEXT("MaxHP"),TEXT("OPT_MAXHP")},
        {TEXT("MaxMP"),TEXT("OPT_MAXMP")},{TEXT("MaxSP"),TEXT("OPT_MAXSP")},{TEXT("AttackSpeed"),TEXT("OPT_ATTACK_SPEED")},
        {TEXT("MoveSpeed"),TEXT("OPT_MOVE_SPEED")},{TEXT("CriticalRate"),TEXT("OPT_CRITICAL")}};
    const UDataTable* Registry = LoadObject<UDataTable>(nullptr,
        TEXT("/Game/IsekaiClass/Data/DataTable/Registry/DT_IC_IDRegistry.DT_IC_IDRegistry"));
    auto ID=[&](FName& Value)
    {
        IC_TRACE_FUNCTION();
        if(const auto* New=ItemIDs.Find(Value))
        {
            UE_LOG(LogICSave, Verbose, TEXT("[Save.Migrate.ItemID] Before=%s After=%s"),*Value.ToString(),*New->ToString());
            Value=*New;
        }
        Value=ICGrowthBooks::CanonicalID(Value);
        // Keep old weapon instances and their upgrades, applying the roster's replacement ID.
        if (!Registry || !Value.ToString().StartsWith(TEXT("EQP_"))) return;
        const auto* Old = Registry->FindRow<FICIDRegistryRow>(Value, TEXT("Saved weapon replacement"), false);
        if (!Old || !Old->bDeprecated || Old->DefinitionType != EICDefinitionType::Item || Old->ReplacementID.IsNone()) return;
        const auto* Current = Registry->FindRow<FICIDRegistryRow>(Old->ReplacementID, TEXT("Current weapon"), false);
        if (Current && !Current->bDeprecated && !Current->bTestOnly && Current->DefinitionType == EICDefinitionType::Item)
            Value = Old->ReplacementID;
    };
    auto Item=[&](FPlayerItemInstance& Value)
    {
        IC_TRACE_FUNCTION();
        ID(Value.ItemID);if(Value.OwnerID==TEXT("Player"))Value.OwnerID=TEXT("CHR_PLAYER");
        TMap<FName,float> Options;
        for(const auto& Pair:Value.Options)
        {
            if(const auto* New=OptionIDs.Find(Pair.Key))
            {
                const bool Ratio=Pair.Key==TEXT("AttackSpeed")||Pair.Key==TEXT("MoveSpeed")||Pair.Key==TEXT("CriticalRate");
                UE_LOG(LogICSave, Verbose, TEXT("[Save.Migrate.Option] Before=%s After=%s Value=%.4f Converted=%.4f"),*Pair.Key.ToString(),*New->ToString(),Pair.Value,Ratio?Pair.Value/100.f:Pair.Value);
                Options.FindOrAdd(*New)+=Ratio?Pair.Value/100.f:Pair.Value;
            }
            else Options.FindOrAdd(Pair.Key)+=Pair.Value;
        }
        Value.Options=MoveTemp(Options);
    };
    for(auto& Value:State.Inventory.Bag.Slots)Item(Value);
    for(auto& Value:State.Inventory.QuestItems)Item(Value);
    for(auto& Value:State.Inventory.Equipment)Item(Value);
    for(auto& Value:State.Inventory.WeaponSlots)Item(Value);
    for(auto& Container:State.Inventory.Storage)for(auto& Value:Container.Value.Slots)Item(Value);
    for(auto& Value:State.Inventory.QuickSlots)ID(Value);
    TMap<FName,double> Ready;
    for(const auto& Pair:State.Inventory.ItemReadyAtPlaySecond){FName Key=Pair.Key;ID(Key);Ready.FindOrAdd(Key)=FMath::Max(Ready.FindRef(Key),Pair.Value);}
    State.Inventory.ItemReadyAtPlaySecond=MoveTemp(Ready);
    for(auto& Character:State.Characters)for(auto& Value:Character.Value.Equipment)Item(Value);
    for(auto& Drop:State.Drops)for(auto& Value:Drop.Contents)Item(Value);
    for(auto& Job:State.ProductionJobs)
    {
        for(auto& Value:Job.Value.Materials)ID(Value.ItemID);
        Job.Value.Materials.RemoveAll([](const auto& Value){return ICBuiltInTools::IsTool(Value.ItemID);});
    }
    TSet<FName> Acquired;for(auto Value:State.Codex.AcquiredItemIDs){ID(Value);Acquired.Add(Value);}State.Codex.AcquiredItemIDs=MoveTemp(Acquired);
    auto RecipeID=[](FName& Value)
    {
        if(Value==TEXT("RCP_HERO_GIFT"))Value=TEXT("RCP_R01_COOK_19");
        else if(Value==TEXT("RCP_GREEN_JUICE"))Value=TEXT("RCP_R01_COOK_15");
    };
    TSet<FName> Recipes;for(auto Value:State.UnlockedRecipeIDs){RecipeID(Value);Recipes.Add(Value);}State.UnlockedRecipeIDs=MoveTemp(Recipes);
    for(auto& Pair:State.ProductionJobs)
    {
        auto& Job=Pair.Value;RecipeID(Job.RecipeID);
        if(Job.ProductionID==TEXT("PRD_HERO_GIFT"))Job.ProductionID=TEXT("PRD_R01_COOK_19");
        else if(Job.ProductionID==TEXT("PRD_GREEN_JUICE"))Job.ProductionID=TEXT("PRD_R01_COOK_15");
        else if(Job.ProductionID==TEXT("PRD_R01_MINE_01"))Job.ProductionID=TEXT("PRD_NEW_R01_M01");
        else if(Job.ProductionID==TEXT("PRD_R01_MINE_02"))Job.ProductionID=TEXT("PRD_NEW_R01_M02");
        else if(Job.ProductionID==TEXT("PRD_R01_MINE_03"))Job.ProductionID=TEXT("PRD_NEW_R01_M03");
        else if(Job.ProductionID==TEXT("PRD_R01_MINE_04"))Job.ProductionID=TEXT("PRD_NEW_R01_M04");
        else if(Job.ProductionID==TEXT("PRD_R01_MINE_05"))Job.ProductionID=TEXT("PRD_NEW_R01_M05");
        else if(Job.ProductionID==TEXT("PRD_R01_MINE_06"))Job.ProductionID=TEXT("PRD_NEW_R02_M01");
    }
    // Retired queued recipes are refunded once; active atlas jobs keep their fixed roll and timer.
    if(auto* LegacyRecipes=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Recipes/DT_IC_Recipe.DT_IC_Recipe")))
    for(auto& Pair:State.ProductionJobs)
    {
        auto& Job=Pair.Value;if(Job.bAtlasJob||Job.bEnhancementJob||(Job.Status!=EICProductionJobStatus::Running&&Job.Status!=EICProductionJobStatus::Ready))continue;
        const auto* Row=LegacyRecipes->FindRow<FICRecipeRow>(Job.RecipeID,TEXT("Atlas migration"),false);
        if(!Row||!Row->bDeprecated)continue;
        if(Job.bCostsCommitted)
        {
            if(auto* Owner=State.Characters.Find(Job.OwnerCharacterID))Owner->SP=FMath::Min<double>(Owner->MaxSP,Owner->SP+Job.ReservedSP);
            State.Gold=int32(FMath::Min<int64>(MAX_int32,int64(State.Gold)+Job.ReservedGold));
            for(const auto& Material:Job.Materials)if(Material.Timing==EICProductionMaterialTiming::ConsumeAtStart&&Material.Count>0)
            {
                int32 Remaining=Material.Count,Page=1;
                while(Remaining>0)
                {
                    auto& Slots=State.Inventory.Storage.FindOrAdd(FName(*FString::Printf(TEXT("PlayerBagOverflow_Atlas_%d"),Page++))).Slots;
                    Slots.SetNum(40);
                    for(auto& Slot:Slots)if(Slot.IsEmpty()&&Remaining>0){Slot.ItemID=Material.ItemID;Slot.InstanceID=FGuid::NewGuid();Slot.Count=FMath::Min(99,Remaining);Remaining-=Slot.Count;}
                }
            }
        }
        Job.Status=EICProductionJobStatus::Cancelled;
    }
    // Pack old building/station bag items into the construction inventory, leaving overflow intact.
    if(auto* Items=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Items/DT_IC_Item.DT_IC_Item")))
    {
        TSet<FGuid> Reserved;
        for(const auto& Pair:State.ProductionJobs)if(Pair.Value.Status==EICProductionJobStatus::Running||Pair.Value.Status==EICProductionJobStatus::Ready)
            for(const auto& Material:Pair.Value.Materials)Reserved.Add(Material.ItemInstanceID);
        auto Unpack=[&](TArray<FPlayerItemInstance>& Slots){for(auto& Item:Slots)
        {
            if(Item.IsEmpty()||Reserved.Contains(Item.InstanceID))continue;
            if(!Item.ItemID.ToString().StartsWith(TEXT("ITM_NEW_BUILD_"))&&!Item.ItemID.ToString().StartsWith(TEXT("ITM_NEW_STATION_")))continue;
            const auto* Row=Items->FindRow<FICItemRow>(Item.ItemID,TEXT("Construction migration"),false);
            if(!Row||Row->ConstructionVariant.IsNone())continue;
            const int32 Count=FMath::Min(Item.Count,FMath::Max(0,999-State.PlayerHouse.OwnedCount(Row->ConstructionVariant)));
            State.PlayerHouse.ConstructionStock.FindOrAdd(Row->ConstructionVariant)+=Count;Item.Count-=Count;if(Item.Count==0)Item={};
        }};
        Unpack(State.Inventory.Bag.Slots);for(auto& Pair:State.Inventory.Storage)Unpack(Pair.Value.Slots);
    }
    NormalizeWeaponOnly(State);
    // Retired expanded containers become fixed chests without deleting overflow.
    FICDropState Recovery;Recovery.ID=FGuid::NewGuid();Recovery.Position=State.PlayerPosition+FVector(100,0,0);Recovery.bStorageRecovery=true;
    for(auto& Pair:State.Inventory.Storage)
    {
        auto& Slots=Pair.Value.Slots;
        if(Slots.Num()<=40||Slots.Num()>160)continue;
        for(int32 Index=40;Index<Slots.Num();++Index)if(!Slots[Index].IsEmpty())
        {
            const int32 Empty=Slots.IndexOfByPredicate([](const auto& Item){return Item.IsEmpty();});
            if(Empty>=0&&Empty<40){Slots[Empty]=Slots[Index];Slots[Index]=FPlayerItemInstance();}
            else Recovery.Contents.Add(Slots[Index]);
        }
        Slots.SetNum(40);
    }
    if(!Recovery.Contents.IsEmpty())State.Drops.Add(MoveTemp(Recovery));
}

void ICSaveDataMigration::NormalizeWeaponOnly(FICWorldState& State)
{
    auto Retired=[](FName ID){const auto Name=ID.ToString();return ICBuiltInTools::IsTool(ID)||Name.StartsWith(TEXT("EQP_ARM_"))||Name.StartsWith(TEXT("EQP_RNG_"))||Name.StartsWith(TEXT("EQP_NCK_"));};
    auto Clean=[&](TArray<FPlayerItemInstance>& Items){for(auto& Item:Items)if(Retired(Item.ItemID))Item={};};
    Clean(State.Inventory.Bag.Slots);Clean(State.Inventory.QuestItems);Clean(State.Inventory.Equipment);Clean(State.Inventory.WeaponSlots);
    if(State.Inventory.Equipment.Num()==4)State.Inventory.Equipment.SetNum(1);
    for(auto& Pair:State.Inventory.Storage)Clean(Pair.Value.Slots);
    for(auto& ID:State.Inventory.QuickSlots)if(Retired(ID))ID=NAME_None;
    for(auto& Pair:State.Characters){Clean(Pair.Value.Equipment);if(Pair.Value.Equipment.Num()==4)Pair.Value.Equipment.SetNum(1);}
    for(auto& Drop:State.Drops){Clean(Drop.Contents);Drop.Contents.RemoveAll([](const auto& Item){return Item.IsEmpty();});}
    State.Drops.RemoveAll([](const auto& Drop){return Drop.Contents.IsEmpty();});
    for(auto It=State.Codex.AcquiredItemIDs.CreateIterator();It;++It)if(Retired(*It))It.RemoveCurrent();
}
