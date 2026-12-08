#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "NPC/Character/ICNPCBase.h"
#include "Combat/Actors/ICWeaponActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Life/World/ICLifeActor.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Core/Controller/ICPlayerController.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "UI/Map/ICMapWidget.h"

namespace
{
struct FCurrentGameFixture
{
    UGameInstance* GI=NewObject<UGameInstance>(GEngine);
    UWorld* World=nullptr;
    UICDefinitionSubsystem* Definitions=nullptr;
    UICWorldStateSubsystem* State=nullptr;
    FCurrentGameFixture()
    {
        GI->InitializeStandalone();World=GI->GetWorld();World->InitializeActorsForPlay(FURL(),false);
        Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();State=GI->GetSubsystem<UICWorldStateSubsystem>();
        FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("현재 연결 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_008");
        FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;
        Initial.Characters.Add(Player.CharacterId,Player);State->RestoreState(Initial);
    }
    ~FCurrentGameFixture(){GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCurrentNPCWeaponsCheck,"IC.CurrentGame.NPCRegionalWeapons",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCurrentNPCWeaponsCheck::RunTest(const FString&)
{
    FCurrentGameFixture F;TArray<FName> IDs;F.Definitions->GetDefinitionIDs(EICDefinitionType::NPC,IDs);IDs.Sort(FNameLexicalLess());
    const int32 Tiers[]={1,2,2,3,4,4,4,5,5,6,6,6,7,7,8,8,10};
    TSet<EICWeaponFamily> VisualFamilies;int32 Count=0;
    for(FName ID:IDs)
    {
        FICDefinitionResult Lookup;const auto* NPC=F.Definitions->Find<FICNPCRow>(ID,Lookup);
        if(!NPC||!NPC->bRecruitable)continue;
        const auto* Recruit=F.Definitions->Find<FICRecruitCombatRow>(NPC->RecruitCombatID,Lookup);
        if(!TestNotNull(ID.ToString()+TEXT(" recruit data"),Recruit))continue;
        FICCharacterState State;
        if(!TestTrue(ID.ToString()+TEXT(" builds a real initial state"),UICWorldStateSubsystem::BuildInitialNPCState(ID,F.Definitions,State)))continue;
        TestEqual(TEXT("Authored NPC STR is not inflated to bypass player equipment rules"),State.MainStats.STR,Recruit->InitialBaseStats.STR);
        TestEqual(TEXT("Authored NPC INT is preserved"),State.MainStats.INT,Recruit->InitialBaseStats.INT);
        if(!TestEqual(TEXT("One initial weapon"),State.Equipment.Num(),1))continue;
        const auto* Item=F.Definitions->Find<FICItemRow>(State.Equipment[0].ItemID,Lookup);
        const auto* Gear=Item?F.Definitions->Find<FICEquipmentRow>(Item->EquipmentID,Lookup):nullptr;
        if(!TestNotNull(TEXT("Initial equipment resolves through the current item row"),Gear))continue;
        const int32 Region=FCString::Atoi(*NPC->RegionID.ToString().Mid(1));
        TestTrue(TEXT("Region has an equipment tier"),Region>=1&&Region<=17);
        if(Region>=1&&Region<=17)TestEqual(ID.ToString()+TEXT(" actual atlas tier"),Gear->WeaponTier,Tiers[Region-1]);
        TestEqual(TEXT("Weapon family matches profession"),Gear->WeaponFamily,Recruit->WeaponFamily);
        TestNotNull(TEXT("Actual atlas mesh exists"),Gear->WeaponMesh.LoadSynchronous());++Count;
        {
            // This isolated world tests the real appearance pipeline, without
            // village SmartObjects/navigation required by the separate life tests.
            auto* MutableNPC=const_cast<FICNPCRow*>(NPC);
            const auto Routine=MutableNPC->ScheduleStateTree;
            MutableNPC->ScheduleStateTree.Reset();
            UClass* ActorClass=NPC->ActorClass.LoadSynchronous();
            if(!TestNotNull(TEXT("The actual NPC Blueprint loads"),ActorClass))
            {MutableNPC->ScheduleStateTree=Routine;continue;}
            auto* Actor=F.World->SpawnActor<AICNPCBase>(ActorClass);
            if(TestTrue(TEXT("NPC initializes its runtime appearance"),Actor->InitializeNPC(ID)))
            {
                auto* Weapon=Actor->EquippedWeaponActor.Get();
                if(TestNotNull(TEXT("NPC spawns a weapon actor"),Weapon))
                {
                    TestEqual(TEXT("Current equipment overrides the old Blueprint mesh"),Weapon->Visual->GetStaticMesh().Get(),Gear->WeaponMesh.LoadSynchronous());
                    TestEqual(TEXT("Weapon is attached to this NPC"),Weapon->GetAttachParentActor(),static_cast<AActor*>(Actor));
                    TestTrue(TEXT("The authored hand socket exists"),Actor->GetMesh()->DoesSocketExist(Gear->AttachSocket));
                    TArray<AActor*> Attached;Actor->GetAttachedActors(Attached);
                    TestEqual(TEXT("Only the selected weapon actor remains attached"),
                        Attached.FilterByPredicate([](AActor* A){return A->IsA<AICWeaponActor>();}).Num(),1);
                }
            }
            Actor->ReleaseForLoad();Actor->Destroy();MutableNPC->ScheduleStateTree=Routine;
            VisualFamilies.Add(Gear->WeaponFamily);
        }
    }
    TestEqual(TEXT("All 85 combat NPCs checked"),Count,85);
    TestEqual(TEXT("All four weapon families checked on runtime NPCs"),VisualFamilies.Num(),4);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCurrentGatherSeedsCheck,"IC.CurrentGame.GatherCropSeeds",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCurrentGatherSeedsCheck::RunTest(const FString&)
{
    FCurrentGameFixture F;TArray<FName> IDs;F.Definitions->GetDefinitionIDs(EICDefinitionType::Resource,IDs);
    int32 Count=0;FICDefinitionResult Lookup;
    for(FName ID:IDs)
    {
        const auto* Resource=F.Definitions->Find<FICResourceRow>(ID,Lookup);
        if(!Resource||Resource->bDeprecated||Resource->Activity!=EICLifeActivity::Gathering)continue;
        const auto* Seed=F.Definitions->Find<FICItemRow>(Resource->RareYield.ItemID,Lookup);
        if(!Seed||Seed->CropID.IsNone())continue;
        const auto* Crop=F.Definitions->Find<FICCropRow>(Seed->CropID,Lookup);
        if(!TestNotNull(TEXT("Seed plants an existing crop"),Crop))continue;
        TestTrue(TEXT("Seed's crop yields the gathered item"),Crop->HarvestYields.ContainsByPredicate([Resource](const FICItemAmount& Y){return Resource->Yields.ContainsByPredicate([&Y](const FICItemAmount& R){return R.ItemID==Y.ItemID;});}));
        TestTrue(TEXT("Bonus seed does not replace gathered produce"),Resource->bAddRareYield);
        TestTrue(TEXT("Restored seed chance follows the previous rule"),FMath::IsNearlyEqual(Resource->RareChance,FMath::Min(1.,FMath::Max(Crop->SeedDropChance,Crop->NextGradeSeedChance)+.10),1.e-6));
        ++Count;
    }
    TestEqual(TEXT("Every current crop-gathering overlap is connected"),Count,64);
    auto* PC=F.World->SpawnActor<AICPlayerController>();auto* Player=F.World->SpawnActor<AICPlayerCharacter>();
    PC->Possess(Player);Player->InitializeState(UICWorldStateSubsystem::PlayerId());Player->Inventory->BindWorldState(F.State);
    auto* Resource=const_cast<FICResourceRow*>(F.Definitions->Find<FICResourceRow>(TEXT("RES_NEW_R01_CROP_01"),Lookup));
    if(TestNotNull(TEXT("Real village crop resource"),Resource))
    {
        const double OriginalChance=Resource->RareChance;
        for(int32 Trial=0;Trial<2;++Trial)
        {
            Resource->RareChance=Trial==0?0.:1.;
            auto* Wild=F.World->SpawnActor<AICLifeActor>();Wild->LifeType=EICDefinitionType::Resource;Wild->DefinitionID=Resource->ID;
            Wild->PointID=FName(*FString::Printf(TEXT("TEST_SEED_DROP_%d"),Trial));
            const int32 Before=Player->Inventory->CountItem(Resource->RareYield.ItemID),Produce=Player->Inventory->CountItem(Resource->Yields[0].ItemID);
            const float SPBefore = F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId()).SP;
            FText Failure;TestTrue(TEXT("Real gathering completion succeeds"),Wild->CompletePlayerAction(PC,NAME_None,Failure));
            TestEqual(TEXT("Gathering wild levee wheat charges exactly four SP"),
                SPBefore - F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId()).SP, 4.f);
            TestEqual(TEXT("Guaranteed and excluded seed branches pay correctly"),Player->Inventory->CountItem(Resource->RareYield.ItemID),Before+Trial);
            TestTrue(TEXT("Produce is retained in both branches"),Player->Inventory->CountItem(Resource->Yields[0].ItemID)>Produce);
            Wild->Destroy();
        }
        Resource->RareChance=OriginalChance;
    }
    const TPair<FName, double> ExpectedResourceCosts[] = {
        {TEXT("RES_NEW_R02_CROP_01"), 4.0},
        {TEXT("RES_NEW_R17_CROP_03"), 10.0},
        {TEXT("RES_R01_GATHER_07"), 0.0},
        {TEXT("RES_NEW_R01_M01"), 6.0},
        {TEXT("RES_NEW_TREE_R01"), 7.0},
    };
    for (const auto& [ResourceID, ExpectedSP] : ExpectedResourceCosts)
    {
        auto* Site = F.World->SpawnActor<AICLifeActor>();
        Site->LifeType = EICDefinitionType::Resource;
        Site->DefinitionID = ResourceID;
        Site->PointID = FName(*FString::Printf(TEXT("TEST_COST_%s"), *ResourceID.ToString()));
        const double SPBefore = F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId()).SP;
        FText Failure;
        TestTrue(FString::Printf(TEXT("%s can be collected"), *ResourceID.ToString()),
            Site->CompletePlayerAction(PC, NAME_None, Failure));
        const double Spent = SPBefore - F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId()).SP;
        TestTrue(FString::Printf(TEXT("%s charges %.2f SP (actual %.4f)"), *ResourceID.ToString(), ExpectedSP, Spent),
            FMath::IsNearlyEqual(Spent, ExpectedSP, 0.001));
        Site->Destroy();
    }
    const auto* FarmCrop = F.Definitions->Find<FICCropRow>(TEXT("CRP_NEW_R01_01_C"), Lookup);
    if (TestNotNull(TEXT("Cultivated levee wheat crop"), FarmCrop))
    {
        const auto* Harvest = F.Definitions->Find<FICProductionRow>(FarmCrop->HarvestProductionID, Lookup);
        if (TestNotNull(TEXT("Cultivated wheat harvest production"), Harvest))
            TestEqual(TEXT("Cultivated wheat has its original harvest cost"), Harvest->SPCost, 3.0);
    }
    auto Preview = F.State->ExportState();
    auto& Effects = Preview.Characters.FindChecked(UICWorldStateSubsystem::PlayerId()).Combat.Effects;
    auto* Mastery = F.GI->GetSubsystem<UICLifeMasterySubsystem>();
    auto& GatherDiscount = Effects.AddDefaulted_GetRef();
    GatherDiscount.EffectID = TEXT("STE_ATLAS_LIFE_BOOST_01");
    GatherDiscount.ExpiresAtPlaySecond = 10.0;
    double Cost = 4.0, Duration = 1.0;
    Mastery->ConsumeActionBonus(Preview, TEXT("gather"), 0.0, Cost, Duration);
    TestEqual(TEXT("A 20 percent discount rounds gathering's 3.2 SP charge to 3"), Cost, 3.0);

    auto& MiningDiscount = Effects.AddDefaulted_GetRef();
    MiningDiscount.EffectID = TEXT("STE_ATLAS_LIFE_BOOST_04");
    MiningDiscount.ExpiresAtPlaySecond = 10.0;
    Cost = 6.0;
    Mastery->ConsumeActionBonus(Preview, TEXT("mine"), 0.0, Cost, Duration);
    TestEqual(TEXT("A 25 percent discount keeps mining's 4.5 SP charge"), Cost, 4.5);
    Player->ReleaseForLoad();return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCurrentMinimapTerrainCheck,"IC.CurrentGame.MinimapTerrain",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCurrentMinimapTerrainCheck::RunTest(const FString&)
{
    auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/UI/Map/DT_IC_MinimapLevelMap.DT_IC_MinimapLevelMap"));
    if(!TestNotNull(TEXT("Minimap-specific map table"),Table))return false;
    const auto* Row=Table->FindRow<FICMapRow>(TEXT("L_NewOpenWorld"),TEXT("Current terrain"));
    if(!TestNotNull(TEXT("Current actual level is mapped"),Row))return false;
    TestEqual(TEXT("World overview plus 17 regional captures"),Row->Layers.Num(),18);
    UClass* WidgetClass=LoadClass<UICMapWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_Minimap.WBP_IC_Minimap_C"));
    if(TestNotNull(TEXT("Actual minimap Blueprint loads"),WidgetClass))
        TestEqual(TEXT("Actual widget uses the new terrain table"),WidgetClass->GetDefaultObject<UICMapWidget>()->LevelMapTable.Get(),Table);
    for(int32 I=0;I<Row->Layers.Num();++I)
    {
        auto* Texture=Row->Layers[I].MapTexture.LoadSynchronous();
        if(TestNotNull(TEXT("Saved terrain source exists"),Texture))
        {
            TestEqual(TEXT("Terrain source width"),int32(Texture->Source.GetSizeX()),I==0?8192:4096);
            TestEqual(TEXT("Terrain source height"),int32(Texture->Source.GetSizeY()),I==0?5461:4096);
        }
    }
    for(int32 I=1;I<Row->Layers.Num();++I)
    {
        const auto& L=Row->Layers[I];const FVector2D Center=(L.WorldBoundsMinCm+L.WorldBoundsMaxCm)*.5;
        const int32 Pick=UICMapWidget::FindTerrainLayer(Row->Layers,Center,16250.);
        TestTrue(TEXT("Regional terrain is selected instead of the overview"),Pick>0);
        TestTrue(TEXT("Capture uses the world Y/-X axes"),L.WorldAxisU.Equals({0,1})&&L.WorldAxisV.Equals({-1,0}));
        TestNotNull(TEXT("Captured terrain texture loads"),L.MapTexture.LoadSynchronous());
    }
    TArray<FICMapLayerDefinition> Layers;
    FICMapLayerDefinition World=Row->Layers[0];World.WorldBoundsMinCm={-10000,-10000};World.WorldBoundsMaxCm={10000,10000};World.WorldCmPerUV={20000,20000};Layers.Add(World);
    auto Local=World;Local.WorldBoundsMinCm={-1000,-1000};Local.WorldBoundsMaxCm={1000,1000};Local.WorldCmPerUV={2000,2000};Layers.Add(Local);
    TestEqual(TEXT("Close view uses detailed local image"),UICMapWidget::FindTerrainLayer(Layers,{0,0},1000),1);
    TestEqual(TEXT("Crossing a tile border falls back without empty terrain"),UICMapWidget::FindTerrainLayer(Layers,{900,0},1000),0);
    TestEqual(TEXT("Zooming out beyond a tile uses the overview"),UICMapWidget::FindTerrainLayer(Layers,{0,0},4000),0);
    return !HasAnyErrors();
}
#endif
