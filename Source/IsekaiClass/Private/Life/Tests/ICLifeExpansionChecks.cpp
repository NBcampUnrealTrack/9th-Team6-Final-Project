// 확장된 생활 활동을 실제 실행했을 때 동작하는지 확인합니다.
// 관련 아이템과 작업의 연결을 준비해 플레이에서 사용할 수 있는지 검사합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"

#include "Components/StaticMeshComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Life/ICCropRow.h"
#include "Data/Rows/Life/ICRecipeRow.h"
#include "Data/Rows/Life/ICResourceRow.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Life/World/ICLifeActor.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICRegionProductionCheck,"IC.Life.Expansion.RegionalRecipes",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FICRegionProductionCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);
    GI->InitializeStandalone();
    auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();
    FICDefinitionResult Found;
    for (int32 Region=1;Region<=17;++Region)
    {
        for (int32 Ordinal=1;Ordinal<=20;++Ordinal)
        {
            for (const TCHAR* Family : {TEXT("FOOD"),TEXT("ARTIFACT")})
            {
                const FName ID(*FString::Printf(TEXT("RCP_NEW_R%02d_%s_%02d"),Region,Family,Ordinal));
                const auto* Row=Definitions->Find<FICRecipeRow>(ID,Found);
                if (!TestNotNull(ID.ToString(),Row)) continue;
                TestTrue(TEXT("Recipe has meaningful inputs and one output"),!Row->Ingredients.IsEmpty() && Row->Results.Num()==1);
                for (const auto& Cost : Row->Ingredients)
                    TestNotNull(Cost.ItemID.ToString(),Definitions->Find<FICItemRow>(Cost.ItemID,Found));
                if (!Row->Results.IsEmpty())
                    TestNotNull(Row->Results[0].ItemID.ToString(),Definitions->Find<FICItemRow>(Row->Results[0].ItemID,Found));
            }
        }
    }
    auto* World=GI->GetWorld();
    GI->Shutdown();
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICOrchardHarvestCheck,"IC.Life.Expansion.OrchardSingleHarvest",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FICOrchardHarvestCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);
    GI->InitializeStandalone();
    auto* World=GI->GetWorld();
    World->InitializeActorsForPlay(FURL(),false);
    auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
    FICWorldState Initial;
    Initial.bPlayerCreated=true;
    Initial.PlayerName=TEXT("과수 일회 수확 검증");
    Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState Character;
    Character.CharacterId=UICWorldStateSubsystem::PlayerId();
    Character.Kind=EICCharacterKind::Player;
    Initial.Characters.Add(Character.CharacterId,Character);
    State->RestoreState(Initial);
    auto* Controller=World->SpawnActor<AICPlayerController>();
    auto* Pawn=World->SpawnActor<AICPlayerCharacter>();
    Controller->Possess(Pawn);
    Pawn->InitializeState(Character.CharacterId);
    Pawn->Inventory->BindWorldState(State);
    FICDefinitionResult Found;
    const auto* Crop=Definitions->Find<FICCropRow>(TEXT("CRP_NEW_R01_03_C"),Found);
    if (TestNotNull(TEXT("Meshy apple crop accepts planting"),Crop))
    {
        auto* Plot=World->SpawnActor<AICLifeActor>();
        Plot->LifeType=EICDefinitionType::Crop;
        Plot->PointID=TEXT("TEST_EXPANSION_ORCHARD");
        Plot->DefinitionID=Crop->ID;
        Plot->bPlantingPlot=true;
        TestTrue(TEXT("Apple tree has a full growth sequence"),Crop->GrowthStages.Num()>=3&&Crop->GrowthStages.Num()<=6);
        TestTrue(TEXT("Apple data disables regrowth"),!Crop->bKeepPlantAfterHarvest&&Crop->RegrowthGameMinutes==0);
        TestTrue(TEXT("Planting uses a real seed"),Pawn->Inventory->AddItem(Crop->SeedItemID,2,false)&&Plot->Plant(Controller));
        double Minutes=0.1;
        for (const auto& Stage:Crop->GrowthStages) Minutes+=Stage.DurationGameMinutes;
        const FICCropState OriginalPlant=State->ExportState().Crops.FindChecked(Plot->PointID);
        TestFalse(TEXT("A seed has no instant fruit"),Plot->IsHarvestable());
        Time->JumpGameMinutes(Minutes);
        TestTrue(TEXT("Game calendar ripens the Meshy tree"),Plot->IsHarvestable());
        FText Failure;
        TestTrue(TEXT("First harvest uses the normal production path"),Plot->CompletePlayerAction(Controller,NAME_None,Failure));
        TestFalse(TEXT("Harvest clears the plot"),State->HasCropAt(Plot->PointID));
        TestNull(TEXT("The harvested tree disappears"),Plot->VisualMesh->GetStaticMesh().Get());
        TestTrue(TEXT("Harvest grants the fruit"),Pawn->Inventory->CountItem(Crop->HarvestYields[0].ItemID)>=Crop->HarvestYields[0].Count);
        Time->JumpGameMinutes(Minutes);
        TestFalse(TEXT("The same seed cannot be harvested again"),Plot->CompletePlayerAction(Controller,NAME_None,Failure));

        auto LegacySave=State->ExportState();
        auto& LegacyPlant=LegacySave.Crops.Add(Plot->PointID,OriginalPlant);
        LegacyPlant.RegrowthAtGameMinute=Time->GetClock().GameMinute+1440;
        LegacyPlant.HarvestableAtGameMinute=LegacyPlant.RegrowthAtGameMinute;
        TestTrue(TEXT("An older save with an already harvested tree restores"),State->RestoreState(LegacySave));
        Plot->RefreshLife();
        TestFalse(TEXT("The legacy timer does not keep the plot occupied"),State->HasCropAt(Plot->PointID));
        TestNull(TEXT("A tree waiting for legacy regrowth stays hidden"),Plot->VisualMesh->GetStaticMesh().Get());
        TestTrue(TEXT("A fresh seed can be planted in the same plot"),Plot->CompletePlayerAction(Controller,Crop->ID,Failure));
        TestTrue(TEXT("The new seed has its own growth cycle"),State->HasCropAt(Plot->PointID)&&Plot->GetGrowthStage()==0);

        const auto* Field=Definitions->Find<FICResourceRow>(TEXT("RES_NEW_R01_CROP_03"),Found);
        if (TestNotNull(TEXT("The same apple tree has a field gathering row"),Field))
        {
            TestTrue(TEXT("Gathering uses the mature crop mesh"),Field->AvailableMesh==Crop->GrowthStages.Last().Mesh);
            TestEqual(TEXT("Gathering drops the crop's seed"),Field->RareYield.ItemID,Crop->SeedItemID);
            TestEqual(TEXT("Seed chance is 10 percentage points higher"),Field->RareChance,Crop->SeedDropChance+.10);
            TestTrue(TEXT("The seed is an additional reward"),Field->bAddRareYield);
            TGuardValue<double> GuaranteedSeed(const_cast<FICResourceRow*>(Field)->RareChance,1.0);
            auto* Wild=World->SpawnActor<AICLifeActor>();
            Wild->LifeType=EICDefinitionType::Resource;
            Wild->DefinitionID=Field->ID;
            Wild->PointID=TEXT("TEST_EXPANSION_WILD_APPLE");
            auto* Mastery=GI->GetSubsystem<UICLifeMasterySubsystem>();
            const int32 FarmXP=Mastery->GetExperience(TEXT("farm"));
            const int32 GatherXP=Mastery->GetExperience(TEXT("gather"));
            const int32 Fruit=Pawn->Inventory->CountItem(Crop->HarvestYields[0].ItemID);
            const int32 Seeds=Pawn->Inventory->CountItem(Crop->SeedItemID);
            TestTrue(TEXT("A wild crop can be gathered"),Wild->CompletePlayerAction(Controller,NAME_None,Failure));
            TestTrue(TEXT("Fruit is retained when a seed drops"),Pawn->Inventory->CountItem(Crop->HarvestYields[0].ItemID)>Fruit);
            TestEqual(TEXT("One bonus seed is received"),Pawn->Inventory->CountItem(Crop->SeedItemID),Seeds+1);
            TestTrue(TEXT("Wild crop gathers earn gathering XP"),Mastery->GetExperience(TEXT("gather"))>GatherXP);
            TestEqual(TEXT("Wild crop gathers do not earn farming XP"),Mastery->GetExperience(TEXT("farm")),FarmXP);
        }
    }
    Pawn->ReleaseForLoad();
    GI->Shutdown();
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
