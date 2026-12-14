// 개발용 명령이 게임 상태에 요청된 변경을 하는지 검사합니다.
// 정해진 테스트 상태에서 치트를 실행해 보상, 장비, 진행 등 결과를 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/OutputDeviceNull.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Debug/ICDebugCheatManager.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Life/World/ICLifeActor.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/Warp/ICPartyWarpComponent.h"
#include "World/Warp/ICWarpStone.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICDebugCheatCheck, "IC.Debug.StarterWeaponsAndGameHours", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICDebugCheatCheck::RunTest(const FString&)
{
    auto* GI = NewObject<UGameInstance>(GEngine); GI->InitializeStandalone();
    auto* World = GI->GetWorld(); World->InitializeActorsForPlay(FURL(), false);
    auto* State = GI->GetSubsystem<UICWorldStateSubsystem>(); auto* Time = GI->GetSubsystem<UICTimeSubsystem>();
    auto* D = GI->GetSubsystem<UICDefinitionSubsystem>();
    FICWorldState Initial; Initial.bPlayerCreated = true; Initial.PlayerName = TEXT("치트 검증"); Initial.FirstSkill = TEXT("SKL_NPC_R01_002");
    FICCharacterState Player; Player.CharacterId = UICWorldStateSubsystem::PlayerId(); Player.Kind = EICCharacterKind::Player; Initial.Characters.Add(Player.CharacterId, Player);
    TestTrue(TEXT("Cheat test world restores"), State->RestoreState(Initial));
    auto* PC = World->SpawnActor<AICPlayerController>(); auto* Pawn = World->SpawnActor<AICPlayerCharacter>(); PC->Possess(Pawn);
    auto* Inventory = Pawn->Inventory.Get(); Inventory->BindWorldState(State);
    auto* Cheats = NewObject<UICDebugCheatManager>(PC); PC->CheatManager = Cheats;
    // UPlayer forwards console commands to the cheat manager's Exec entry point.
    FOutputDeviceNull Output;
    TestTrue(TEXT("Configured cheat class is the project manager"), PC->CheatClass == UICDebugCheatManager::StaticClass());
    TestTrue(TEXT("Weapon console command resolves without parameters"), Cheats->ProcessConsoleExec(TEXT("ICGiveStarterWeapons"), Output, PC));
    const FName IDs[] = {TEXT("EQP_WPN_SWORD_001"), TEXT("EQP_WPN_BOW_001"), TEXT("EQP_WPN_STAFF_001"), TEXT("EQP_NEW_WAND_01")};
    for (FName ID : IDs) TestEqual(TEXT("Each starter weapon is granted once"), Inventory->CountItem(ID), 1);
    TestTrue(TEXT("Grant uses valid saved inventory instances"), UICWorldStateSubsystem::ValidateState(State->ExportState()));
    const int32 GoldBefore=State->ExportState().Gold;
    TestTrue(TEXT("Gold command resolves without parameters"),Cheats->ProcessConsoleExec(TEXT("ICGiveGold"),Output,PC));
    TestEqual(TEXT("Gold cheat adds exactly 10000"),State->ExportState().Gold,GoldBefore+10000);
    TestEqual(TEXT("Gold cheat refreshes the visible wallet"),PC->Gold,GoldBefore+10000);

    // Three empty slots must not leave a partially granted four-weapon set.
    FICInventoryState Full;
    for (int32 I = 0; I < Full.Bag.Slots.Num() - 3; ++I)
    { auto& Item = Full.Bag.Slots[I]; Item.ItemID = TEXT("ITM_R01_SEED_01"); Item.Count = 99; Item.InstanceID = FGuid::NewGuid(); }
    TestTrue(TEXT("Nearly full bag fixture applies"), Inventory->ApplySnapshot(Full));
    Cheats->ProcessConsoleExec(TEXT("ICGiveStarterWeapons"), Output, PC);
    for (FName ID : IDs) TestEqual(TEXT("Insufficient space grants no partial set"), Inventory->CountItem(ID), 0);
    TestTrue(TEXT("Insufficient space gives a useful notice"), PC->Notice.Contains(TEXT("공간")));
    TestEqual(TEXT("Existing items remain intact"), Inventory->CountItem(TEXT("ITM_R01_SEED_01")), (Full.Bag.Slots.Num() - 3) * 99);

    FICDefinitionResult R; const auto* Crop = D->Find<FICCropRow>(TEXT("CRP_R01_01"), R);
    auto* Plot = Crop ? World->SpawnActor<AICLifeActor>(Crop->CropActorClass.LoadSynchronous()) : nullptr;
    if (TestNotNull(TEXT("Actual natural crop loads for hour skip"), Plot))
    {
        Plot->PointID = TEXT("CHEAT_TEST_CROP"); if (!Plot->HasActorBegunPlay()) Plot->DispatchBeginPlay(); Plot->RefreshLife();
        TestEqual(TEXT("Crop begins at first stage"), Plot->GetGrowthStage(), 0);
    }
    const auto Before = Time->GetClock();
    auto Next = State->ExportState(); Next.ResourceReadyAtGameMinute.Add(TEXT("CHEAT_TEST_RESOURCE"), Before.GameMinute + 120);
    TestTrue(TEXT("Pending calendar regeneration commits"), State->CommitGameplayTransaction(Next, FGuid::NewGuid()));
    auto* Resource = World->SpawnActor<AICLifeActor>(); Resource->PointID = TEXT("CHEAT_TEST_RESOURCE");
    TestFalse(TEXT("Resource is initially depleted"), Resource->IsResourceAvailable());
    TestTrue(TEXT("Hour console command resolves"), Cheats->ProcessConsoleExec(TEXT("ICAddGameHours 2"), Output, PC));
    TestEqual(TEXT("Two hours advances 120 game minutes"), Time->GetClock().GameMinute, Before.GameMinute + 120);
    TestTrue(TEXT("Hour skip regenerates depleted resource"), Resource->IsResourceAvailable());
    Cheats->ProcessConsoleExec(TEXT("ICAddGameHours 0.5"), Output, PC);
    TestEqual(TEXT("Fractional hours work"), Time->GetClock().GameMinute, Before.GameMinute + 150);
    Cheats->ProcessConsoleExec(TEXT("ICAddGameHours -1"), Output, PC);
    Cheats->ICAddGameHours(DBL_MAX);
    TestEqual(TEXT("Negative and overflowing hours do not change time"), Time->GetClock().GameMinute, Before.GameMinute + 150);
    Cheats->ProcessConsoleExec(TEXT("ICAddGameHours 24"), Output, PC);
    TestEqual(TEXT("A day advances 1440 more minutes"), Time->GetClock().GameMinute, Before.GameMinute + 1590);
    if (Plot) TestEqual(TEXT("Hour command advances actual crop growth"), Plot->GetGrowthStage(), 1);
    TestEqual(TEXT("Hour skip does not advance combat/production play seconds"), Time->GetClock().PlaySecond, Before.PlaySecond);
    Cheats->ProcessConsoleExec(TEXT("ICAddGameMinutes 30"), Output, PC);
    TestEqual(TEXT("Original minute command still works"), Time->GetClock().GameMinute, Before.GameMinute + 1620);
    GI->Shutdown(); World->DestroyWorld(false); return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICDebugRegionalCheatCheck, "IC.Debug.RegionalAndPlayerCheats",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICDebugRegionalCheatCheck::RunTest(const FString&)
{
    auto* GI = NewObject<UGameInstance>(GEngine);
    GI->InitializeStandalone();
    auto* World = GI->GetWorld();
    World->InitializeActorsForPlay(FURL(), false);
    auto* State = GI->GetSubsystem<UICWorldStateSubsystem>();
    const FName PlayerID = UICWorldStateSubsystem::PlayerId();
    FICWorldState Initial;
    Initial.bPlayerCreated = true;
    Initial.PlayerName = TEXT("CheatTest");
    Initial.FirstSkill = TEXT("SKL_NPC_R01_002");
    auto& Character = Initial.Characters.Add(PlayerID);
    Character.CharacterId = PlayerID;
    Character.Kind = EICCharacterKind::Player;
    TestTrue(TEXT("Initial state restores"), State->RestoreState(Initial));
    auto* PC = World->SpawnActor<AICPlayerController>();
    auto* Pawn = World->SpawnActor<AICPlayerCharacter>(FVector(0, 0, 100), FRotator::ZeroRotator);
    Pawn->EnableCombat(true, true);
    PC->Possess(Pawn);
    Pawn->Inventory->BindWorldState(State);
    TestTrue(TEXT("Live player state initialized"), Pawn->InitializeState(PlayerID));
    auto* Cheats = NewObject<UICDebugCheatManager>(PC);
    PC->CheatManager = Cheats;
    FOutputDeviceNull Output;
    const auto Run = [&](const TCHAR* Command)
    {
        TestTrue(Command, Cheats->ProcessConsoleExec(Command, Output, PC));
    };

    const int32 Before = State->ExportState().Gold;
    Run(TEXT("ICDepositGold"));
    TestEqual(TEXT("Deposit reaches wallet"), PC->Gold, Before + 100000);
    TestTrue(TEXT("Near gold limit"), PC->SetGold(MAX_int32 - 99999));
    Run(TEXT("ICDepositGold"));
    TestEqual(TEXT("Overflow is rejected"), PC->Gold, MAX_int32 - 99999);

    Run(TEXT("ICGiveRanchPets"));
    TestEqual(TEXT("Four owned pets are granted"), State->GetCodexState().Individuals.Num(), 4);
    Run(TEXT("ICGiveRanchPet 1"));
    TestEqual(TEXT("First numbered monster grants one pet"), State->GetCodexState().Individuals.Num(), 5);
    Run(TEXT("ICGiveRanchPet 0"));
    TestEqual(TEXT("Invalid number grants nothing"), State->GetCodexState().Individuals.Num(), 5);
    Run(TEXT("ICGiveRanchPets"));
    Run(TEXT("ICGiveRanchPets"));
    TestEqual(TEXT("Batch with insufficient capacity grants no pets"), State->GetCodexState().Individuals.Num(), 9);

    Run(TEXT("ICMaxAffinity R4"));
    const auto* NPC = State->GetStoredCharacter(TEXT("NPC_R04_201"));
    if (TestNotNull(TEXT("Unloaded R04 NPC now has saved state"), NPC))
        TestEqual(TEXT("Regional NPC reaches five hearts"), NPC->Affinity, 500);
    TestNull(TEXT("Another region's NPC remains unmodified"), State->GetStoredCharacter(TEXT("NPC_R01_001")));

    auto* ASC = Pawn->GetICAbilitySystem();
    const double Attack = ASC->Stat(EICStat::PhysicalAttack);
    Run(TEXT("ICSetStat STR 200"));
    TestEqual(TEXT("Base stat persists"), State->GetStoredCharacter(PlayerID)->MainStats.STR, 200);
    TestEqual(TEXT("Base stat also applies live"), ASC->Capture().MainStats.STR, 200);
    TestTrue(TEXT("Attack recalculates"), ASC->Stat(EICStat::PhysicalAttack) > Attack);
    Run(TEXT("ICSetStat STR 200.5"));
    TestEqual(TEXT("Fractional base stat is rejected"), ASC->Capture().MainStats.STR, 200);
    Run(TEXT("ICSetStat HP 40.5"));
    TestEqual(TEXT("Fractional HP applies live"), ASC->Capture().HP, 40.5f);
    Run(TEXT("ICSetStat HP MAX"));
    TestEqual(TEXT("MAX fills to current ceiling"), ASC->Capture().HP, ASC->Capture().MaxHP);

    Run(TEXT("ICGiveRegionRecipes 4"));
    const auto Recipes = State->ExportState().UnlockedRecipeIDs;
    TestTrue(TEXT("R04 recipes are granted"), Recipes.Num() > 1);
    Run(TEXT("ICGiveRegionRecipes R04"));
    TestEqual(TEXT("Repeated recipe grant is idempotent"), State->ExportState().UnlockedRecipeIDs.Num(), Recipes.Num());

    Run(TEXT("ICGiveRegionItems 4"));
    const auto Award = State->ExportState();
    TMap<FName, int32> ItemCounts;
    for (const auto& Item : Award.Inventory.Bag.Slots) if (!Item.IsEmpty()) ItemCounts.FindOrAdd(Item.ItemID) += Item.Count;
    for (const auto& Item : Award.Inventory.QuestItems) if (!Item.IsEmpty()) ItemCounts.FindOrAdd(Item.ItemID) += Item.Count;
    TestEqual(TEXT("Overflow goes into one recovery chest"), Award.Drops.Num(), 1);
    for (const auto& Drop : Award.Drops)
    {
        TestTrue(TEXT("Recovery chest is persistent"), Drop.bStorageRecovery);
        for (const auto& Item : Drop.Contents) ItemCounts.FindOrAdd(Item.ItemID) += Item.Count;
    }
    TestTrue(TEXT("Item grant covers more than one bag"), ItemCounts.Num() > 40);
    for (const auto& Item : ItemCounts)
    {
        TestTrue(TEXT("Item belongs to R04"), (Item.Key.ToString() + TEXT("_")).Contains(TEXT("_R04_")));
        TestEqual(TEXT("Each type totals exactly 30"), Item.Value, 30);
    }

    auto* Ground = World->SpawnActor<AActor>(FVector(5000, 0, -25), FRotator::ZeroRotator);
    auto* Floor = NewObject<UBoxComponent>(Ground);
    Ground->SetRootComponent(Floor);
    Floor->SetWorldLocation(FVector(5000, 0, -25));
    Floor->SetBoxExtent(FVector(500, 500, 25));
    Floor->SetCollisionProfileName(TEXT("BlockAll"));
    Floor->RegisterComponent();
    auto* Portal = World->SpawnActor<AICWarpStone>(FVector(5000, 0, 0), FRotator::ZeroRotator);
    Portal->AtlasRegionID = TEXT("R04");
    Portal->ArrivalPoint->SetWorldLocation(FVector(5200, 0, 100));
    FString Reason;
    TestFalse(TEXT("Normal warp rejects locked portal"), Pawn->PartyWarp->CanWarp(Portal->GetEffectiveWarpID(), 0, Reason));
    Run(TEXT("ICWarp R4"));
    TestTrue(TEXT("Cheat warp reaches the portal"), FMath::IsNearlyEqual(Pawn->GetActorLocation().X, 5200.));
    TestEqual(TEXT("Cheat warp is free"), State->ExportState().Gold, Award.Gold);
    Run(TEXT("ICWarp 18"));
    TestTrue(TEXT("Invalid region keeps player at destination"), FMath::IsNearlyEqual(Pawn->GetActorLocation().X, 5200.));

    Pawn->ReleaseForLoad();
    GI->Shutdown();
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
