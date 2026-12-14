// 생활 콘텐츠의 데이터 표가 올바르게 등록돼 있는지 검사합니다.
// 채집·제작 등에서 사용하는 참조를 따라가 누락이나 불일치를 찾습니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Life/World/ICRanchAnimal.h"
#include "Life/World/ICLifeActor.h"
#include "Life/World/ICFishingCatch.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "Inventory/Use/ICItemUseService.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "NPC/LifeNPC/ICShopSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Save/ICSaveGame.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICMaterialGradeCheck,"IC.Life.MaterialGrade",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICMaterialGradeCheck::RunTest(const FString&)
{
    FICLifeMasteryRow Row;Row.RanchGradeWeights={70,20,8,1.9,.1};
    TestEqual(TEXT("C interval"),UICLifeMasterySubsystem::RollMaterialGrade(Row,.69),0);
    TestEqual(TEXT("B interval"),UICLifeMasterySubsystem::RollMaterialGrade(Row,.71),1);
    TestEqual(TEXT("A interval"),UICLifeMasterySubsystem::RollMaterialGrade(Row,.91),2);
    TestEqual(TEXT("S interval"),UICLifeMasterySubsystem::RollMaterialGrade(Row,.981),3);
    TestEqual(TEXT("R interval"),UICLifeMasterySubsystem::RollMaterialGrade(Row,.9999),4);
    Row.RanchGradeWeights={-1,20,8,1.9,.1};
    TestEqual(TEXT("Invalid weights fall back to C"),UICLifeMasterySubsystem::RollMaterialGrade(Row,.9),0);
    const auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_LifeMastery.DT_IC_LifeMastery"));
    if(!TestNotNull(TEXT("Life mastery table"),Table))return false;
    const double Expected[10][5]={{70,20,8,1.9,.1},{67,21,9,2.8,.2},{64,22,10,3.7,.3},{60,23,11,5.5,.5},{56,24,12,7.3,.7},{52,25,13,9,1},{48,26,14,10.5,1.5},{44,27,15,12,2},{40,28,17,12.5,2.5},{36,29,19,13,3}};
    for(const TCHAR* Track:{TEXT("gather"),TEXT("mine"),TEXT("wood"),TEXT("fish")})for(int32 Level=1;Level<=10;++Level)
    {
        const FName Name(*FString::Printf(TEXT("%s_%02d"),Track,Level));
        const auto* Actual=Table->FindRow<FICLifeMasteryRow>(Name,TEXT("Atlas grade test"),false);
        if(!TestTrue(*FString::Printf(TEXT("%s has five grades"),*Name.ToString()),Actual&&Actual->RanchGradeWeights.Num()==5))continue;
        for(int32 Grade=0;Grade<5;++Grade)
            TestTrue(*FString::Printf(TEXT("%s grade %d"),*Name.ToString(),Grade),FMath::IsNearlyEqual(double(Actual->RanchGradeWeights[Grade]),Expected[Level-1][Grade],.0001));
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICLifeCalendarCheck,"IC.Life.CalendarResourceRegeneration",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICLifeCalendarCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();World->InitializeActorsForPlay(FURL(),false);
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("생활 달력 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Initial.Characters.Add(Player.CharacterId,Player);State->RestoreState(Initial);
    auto* PC=World->SpawnActor<AICPlayerController>();FICDefinitionResult R;const auto* Row=D->Find<FICResourceRow>(TEXT("RES_R01_GATHER_01"),R);
    auto* Plant=World->SpawnActor<AICLifeActor>(Row->ResourceActorClass.LoadSynchronous());Plant->PointID=TEXT("TEST_CALENDAR_RESOURCE");FText Failure;
    TestTrue(TEXT("Resource initially available"),Plant->IsResourceAvailable());
    auto* MasteryTable=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_LifeMastery.DT_IC_LifeMastery"));
    auto* GatherRule=MasteryTable?MasteryTable->FindRow<FICLifeMasteryRow>(TEXT("gather_01"),TEXT("Grade integration"),false):nullptr;
    if(!TestNotNull(TEXT("Gather mastery rule"),GatherRule)){GI->Shutdown();World->DestroyWorld(false);return false;}
    {
        TGuardValue<TArray<double>> RestoreWeights(GatherRule->RanchGradeWeights,TArray<double>{0,0,0,0,100});
        TestTrue(TEXT("Harvest grants resource"),Plant->CompleteResourceGather(PC,Failure));
    }
    const auto GradedState=State->ExportState();
    const auto* Graded=GradedState.Inventory.Bag.Slots.FindByPredicate([&](const auto& Slot){return Slot.ItemID==Row->Yields[0].ItemID&&Slot.Count>0;});
    TestTrue(TEXT("Actual gather awards the selected R grade"),Graded&&Graded->Grade==static_cast<int32>(EPlayerItemGrade::Legendary));
    FICFishingCatch Catch;Catch.FishID=TEXT("FSH_R01_01");Catch.Reward={TEXT("ITM_R01_FISH_01"),1};Catch.Receipt=FGuid::NewGuid();Catch.Grade=4;
    TestTrue(TEXT("Fish reward can be committed"),Plant->GrantFishingCatch(Catch,Failure));
    const auto FishState=State->ExportState();
    const auto* Fish=FishState.Inventory.Bag.Slots.FindByPredicate([&](const auto& Slot){return Slot.ItemID==Catch.Reward.ItemID&&Slot.Count>0;});
    TestTrue(TEXT("Fishing reward retains selected R grade"),Fish&&Fish->Grade==static_cast<int32>(EPlayerItemGrade::Legendary));
    TestFalse(TEXT("Just harvested resource is unavailable"),Plant->IsResourceAvailable());
    const double PlayBefore=Time->GetClock().PlaySecond;Time->JumpGameMinutes(119);
    TestFalse(TEXT("119 game minutes is still depleted"),Plant->IsResourceAvailable());
    auto* Save=NewObject<UICSaveGame>();Save->WorldState=State->ExportState();Save->Clock=Time->GetClock();TArray<uint8> Bytes;
    TestTrue(TEXT("Calendar cooldown saves"),UICSaveGame::EncodeForFile(Save,Bytes));auto* Loaded=UICSaveGame::DecodeFile(Bytes);
    if(TestNotNull(TEXT("Calendar cooldown reloads"),Loaded)){Time->RestoreClock(Loaded->Clock);State->RestoreState(Loaded->WorldState);TestFalse(TEXT("Reload cannot reset cooldown"),Plant->IsResourceAvailable());}
    Time->JumpGameMinutes(1);TestEqual(TEXT("Sleeping does not advance play seconds"),Time->GetClock().PlaySecond,PlayBefore);
    TestTrue(TEXT("Exactly two game hours restores availability"),Plant->IsResourceAvailable());
    TestTrue(TEXT("A regenerated resource can be harvested again"),Plant->CompleteResourceGather(PC,Failure));
    GI->Shutdown();World->DestroyWorld(false);return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICAtlasCropGradeCheck,"IC.Life.AtlasCropGrade",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICAtlasCropGradeCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();World->InitializeActorsForPlay(FURL(),false);
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
    FICDefinitionResult Result;const auto* Crop=D->Find<FICCropRow>(TEXT("CRP_NEW_R01_01_B"),Result);
    if(!TestNotNull(TEXT("B crop definition"),Crop)){GI->Shutdown();World->DestroyWorld(false);return false;}
    const auto* Seed=D->Find<FICItemRow>(Crop->SeedItemID,Result);
    TestTrue(TEXT("B seed definition carries grade"),Seed&&Seed->DefaultGrade==EPlayerItemGrade::Uncommon);
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("수확 등급 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Initial.Characters.Add(Player.CharacterId,Player);
    FICCropState Plot;Plot.CropID=Crop->ID;Plot.OwnerCharacterID=Player.CharacterId;Plot.PlantedAtGameMinute=0;Plot.HarvestableAtGameMinute=1;
    Initial.Crops.Add(TEXT("ATLAS_GRADE_TEST"),Plot);State->RestoreState(Initial);Time->JumpGameMinutes(10000);
    auto* PC=World->SpawnActor<AICPlayerController>();auto* Actor=World->SpawnActor<AICLifeActor>();
    Actor->LifeType=EICDefinitionType::Crop;Actor->DefinitionID=Crop->ID;Actor->PointID=TEXT("ATLAS_GRADE_TEST");Actor->bPlantingPlot=true;
    FText Failure;TestTrue(TEXT("B crop is ready"),Actor->IsHarvestable());
    TestTrue(TEXT("Harvest succeeds"),Actor->CompletePlayerAction(PC,NAME_None,Failure));
    const auto After=State->ExportState();
    const FName Item=Crop->HarvestYields.IsEmpty()?NAME_None:Crop->HarvestYields[0].ItemID;
    const auto* Harvest=After.Inventory.Bag.Slots.FindByPredicate([&](const auto& Slot){return Slot.ItemID==Item&&Slot.Count>0;});
    TestTrue(TEXT("Harvest retains B quality"),Harvest&&Harvest->Grade==static_cast<int32>(EPlayerItemGrade::Uncommon));
    GI->Shutdown();World->DestroyWorld(false);return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICRanchHuntingCheck,"IC.Life.ChickenCombatAndSavedLoot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICRanchHuntingCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();World->InitializeActorsForPlay(FURL(),false);
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("닭 사냥 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Initial.Characters.Add(Player.CharacterId,Player);State->RestoreState(Initial);
    FICDefinitionResult R;const auto* Row=D->Find<FICRanchingRow>(TEXT("RAN_R01_01"),R);
    auto* Type=Row?Row->AnimalActorClass.LoadSynchronous():nullptr;
    auto* Chicken=Type?Cast<AICRanchAnimal>(World->SpawnActor<AActor>(Type)):nullptr;
    if(!TestNotNull(TEXT("Authored chicken BP is a real combat character"),Chicken)){GI->Shutdown();World->DestroyWorld(false);return false;}
    if(!Chicken->HasActorBegunPlay())Chicken->DispatchBeginPlay();Chicken->RefreshAnimal();
    auto* ASC=Chicken->GetICAbilitySystem();TestTrue(TEXT("Chicken has living GAS vitals"),ASC&&ASC->IsAlive());
    FICAttackCapture Hit;Hit.Magnitude=5;
    TestTrue(TEXT("Actual combat damage can hit chicken"),ASC->ApplyDamage(Hit,nullptr,false,false,false,false));
    const auto Injured=State->ExportState();const float HurtHP=ASC->Capture().HP;State->RestoreState(Injured);
    TestEqual(TEXT("Loading preserves nonlethal damage"),ASC->Capture().HP,HurtHP);
    Hit.Magnitude=1000;TestTrue(TEXT("Combat killing blow applies"),ASC->ApplyDamage(Hit,nullptr,false,false,false,false));ASC->TickComponent(.01f,LEVELTICK_All,nullptr);
    TestTrue(TEXT("Killing blow starts the visible slaughter phase"),Chicken->IsSlaughtering());
    // Timers created before the first world tick enter the active heap on the following frame.
    {TGuardValue<uint64> Frame(GFrameCounter,GFrameCounter+1);World->GetTimerManager().Tick(.01f);}
    {TGuardValue<uint64> Frame(GFrameCounter,GFrameCounter+2);World->GetTimerManager().Tick(30.f);}
    auto* Bag=NewObject<UICInventoryComponent>();Bag->BeginStaging(D,0);Bag->ApplySnapshot(State->GetInventorySnapshot());
    TestEqual(TEXT("Kill grants exactly one chicken meat"),Bag->CountItem(TEXT("ITM_R01_CHICKEN_MEAT")),1);
    const auto Killed=State->ExportState();Chicken->HandleZeroHP();State->RestoreState(Killed);Chicken->RefreshAnimal();
    TestTrue(TEXT("Loading keeps the killed animal absent"),Chicken->IsHidden());
    Bag->ApplySnapshot(State->GetInventorySnapshot());TestEqual(TEXT("Death retry/load cannot duplicate meat"),Bag->CountItem(TEXT("ITM_R01_CHICKEN_MEAT")),1);
    int32 WithEgg=0,WithoutEgg=0;TSet<int32> Quantities;
    for(int32 Index=1;Index<=128;++Index)
    {
        auto Next=Initial;TArray<FICItemAmount> Received;FString Reason;const FGuid Receipt(1,2,3,Index);
        TestTrue(TEXT("DT livestock reward rolls"),FICRewardService::PrepareLifeLoot(Next,Row->DropTableID,Receipt,D,FVector::ZeroVector,0,Received,Reason));
        Bag->ApplySnapshot(Next.Inventory);TestEqual(TEXT("Every roll guarantees meat"),Bag->CountItem(TEXT("ITM_R01_CHICKEN_MEAT")),1);
        const int32 Eggs=Bag->CountItem(TEXT("ITM_R01_RANCH_01"));TestTrue(TEXT("Egg drop is absent or within 1..4"),Eggs==0||(Eggs>=1&&Eggs<=4));
        if(Eggs>0){++WithEgg;Quantities.Add(Eggs);}else ++WithoutEgg;
        const auto Once=Next.Inventory;FICRewardService::PrepareLifeLoot(Next,Row->DropTableID,Receipt,D,FVector::ZeroVector,0,Received,Reason);
        TestTrue(TEXT("Same death receipt never grants twice"),Received.IsEmpty());Bag->ApplySnapshot(Next.Inventory);TestEqual(TEXT("Meat remains one after retry"),Bag->CountItem(TEXT("ITM_R01_CHICKEN_MEAT")),1);
    }
    TestTrue(TEXT("DT probability produces success and failure"),WithEgg>0&&WithoutEgg>0);TestEqual(TEXT("All four allowed egg quantities are possible"),Quantities.Num(),4);
    auto Full=Initial;for(auto& Slot:Full.Inventory.Bag.Slots){Slot.ItemID=TEXT("ITM_R01_SEED_01");Slot.Count=99;Slot.InstanceID=FGuid::NewGuid();}
    TArray<FICItemAmount> Received;FString Reason;
    TestTrue(TEXT("Full bag still commits hunting reward"),FICRewardService::PrepareLifeLoot(Full,Row->DropTableID,FGuid::NewGuid(),D,FVector::ZeroVector,0,Received,Reason));
    TestTrue(TEXT("Overflow stays in a saved world drop"),!Full.Drops.IsEmpty());TestTrue(TEXT("Full bag does not show received items"),Received.IsEmpty());
    GI->Shutdown();World->DestroyWorld(false);return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICLifeEconomyCheck,"IC.Life.ItemEconomyRecoveryAndMigration",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICLifeEconomyCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("아이템 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Player.HP=Player.SP=1;Initial.Characters.Add(Player.CharacterId,Player);State->RestoreState(Initial);
    FICDefinitionResult R;auto* Bag=NewObject<UICInventoryComponent>();Bag->BeginStaging(D,0);
    for(int32 I=1;I<=30;++I)
    {
        FName ID(*FString::Printf(TEXT("ITM_R01_FOOD_%02d"),I));const auto* Food=D->Find<FICItemRow>(ID,R);
        if(!TestNotNull(TEXT("Every R01 dish exists"),Food))continue;
        Bag->ApplySnapshot(FICInventoryState());Bag->AddItem(ID,1,false);auto Use=UICItemUseService::Prepare(Bag,D,ID,Player);
        TestTrue(TEXT("Every dish is usable through the actual item service"),Use.bSuccess);
        TestEqual(TEXT("Food DT restores HP 25"),Use.Character.HP,26.f);TestEqual(TEXT("Food DT restores SP 15"),Use.Character.SP,16.f);
        TestTrue(TEXT("Food sale is enabled"),Food->bCanSell&&Food->SellPrice>=0);
    }
    auto* Egg=const_cast<FICItemRow*>(D->Find<FICItemRow>(TEXT("ITM_R01_RANCH_01"),R));
    if(Egg){TGuardValue<float> HP(Egg->RestoreHP,17);TGuardValue<float> SP(Egg->RestoreSP,9);Bag->ApplySnapshot(FICInventoryState());Bag->AddItem(Egg->ID,1,false);auto Use=UICItemUseService::Prepare(Bag,D,Egg->ID,Player);TestTrue(TEXT("Livestock recovery works"),Use.bSuccess);TestEqual(TEXT("Edited DT HP is used directly"),Use.Character.HP,18.f);TestEqual(TEXT("Edited DT SP is used directly"),Use.Character.SP,10.f);}
    State->EnsureCharacter(TEXT("NPC_R01_101"),EICCharacterKind::Resident);
    auto Merchant=State->GetSnapshot(TEXT("NPC_R01_101"));Merchant.CurrentAnchorID=TEXT("ANC_MERCHANT_SHOP");State->SetCharacterState(Merchant);
    auto* Time=GI->GetSubsystem<UICTimeSubsystem>();auto Clock=Time->GetClock();Clock.GameMinute=600;Time->RestoreClock(Clock);
    TArray<FICShopOffer> Offers;FString Reason;TestTrue(TEXT("Existing merchant resolves seed offers"),GI->GetSubsystem<UICShopSubsystem>()->GetOffers(TEXT("SRV_MERCHANT_SHOP"),Offers,Reason));
    for(int32 I=1;I<=5;++I){const FName ID(*FString::Printf(TEXT("ITM_R01_SEED_%02d"),I));const auto* Seed=D->Find<FICItemRow>(ID,R);const auto* Offer=Offers.FindByPredicate([&](const auto& Value){return Value.ItemID==ID;});TestTrue(TEXT("Every seed has buy/sell DT prices and an offer"),Seed&&Seed->BuyPrice>0&&Seed->SellPrice>0&&Offer&&Offer->BasePrice==Seed->BuyPrice&&Offer->SellPrice==Seed->SellPrice);}
    const auto* Ring=D->Find<FICItemRow>(TEXT("ITM_QST_001"),R);TestTrue(TEXT("Quest ring restrictions remain"),Ring&&Ring->Tab==EPlayerItemTab::Quest&&!Ring->bCanDiscard&&!Ring->bCanSell&&!Ring->bCanGift);
    auto Legacy=Initial;auto& Old=Legacy.Inventory.Bag.Slots[0];Old.ItemID=TEXT("ITM_MAT_002");Old.Count=3;Old.InstanceID=FGuid::NewGuid();Legacy.Inventory.QuickSlots[0]=Old.ItemID;Legacy.Codex.AcquiredItemIDs.Add(Old.ItemID);
    TestTrue(TEXT("Old inventory still loads"),State->RestoreState(Legacy));const auto Migrated=State->ExportState();
    TestEqual(TEXT("Deleted flour becomes actual wheat"),Migrated.Inventory.Bag.Slots[0].ItemID,FName(TEXT("ITM_R01_CROP_01")));
    TestEqual(TEXT("Migration retains quantity"),Migrated.Inventory.Bag.Slots[0].Count,3);TestTrue(TEXT("Discovery migrates too"),Migrated.Codex.AcquiredItemIDs.Contains(TEXT("ITM_R01_CROP_01")));
    auto* World=GI->GetWorld();GI->Shutdown();World->DestroyWorld(false);return !HasAnyErrors();
}
#endif
