// 아틀라스에 표시되는 설정과 게임 프로젝트의 실제 실행 경로가 맞는지 검사합니다.
// 아이템·작업·관련 연결을 테스트 데이터와 비교해 반영 상태를 확인합니다.

#include "Misc/AutomationTest.h"
#include "Life/Production/ICAtlasAchievementLibrary.h"
#include "Data/Rows/Life/ICLifeAchievementRow.h"
#include "World/State/ICWorldStateTypes.h"
#include "Engine/DataTable.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Life/Production/ICConstructionCapacity.h"
#include "Life/World/ICHouseStyleRow.h"
#include "Data/Rows/Life/ICRecipeRow.h"
#include "Data/Rows/Combat/ICStatusEffectRow.h"
#include "Data/Rows/NPC/ICServiceRow.h"
#include "Data/Rows/World/ICHomeRow.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICAtlasFarmContract,"IsekaiClass.Atlas.ConstructionFarmCapacity",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICAtlasFarmContract::RunTest(const FString&)
{
    const FName Farm=TEXT("ATLAS_FARM_PLOT"),RecipeID=TEXT("RCP_ATLAS_H_ATLAS_FARM_PLOT");
    const auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Recipes/DT_IC_Recipe.DT_IC_Recipe"));
    const auto* Recipe=Table?Table->FindRow<FICRecipeRow>(RecipeID,TEXT("Farm contract"),false):nullptr;
    if(!TestNotNull(TEXT("Farm recipe exists"),Recipe))return false;
    TestEqual(TEXT("Farm crafted at construction bench"),Recipe->StationType,FName(TEXT("BUILD")));
    TestEqual(TEXT("Tier one access"),Recipe->StationTier,1);
    TestEqual(TEXT("One plot per job"),Recipe->HousingCount,1);
    TestFalse(TEXT("Farm has no quality roll"),Recipe->bRollResultGrade);
    FICHousePiece Piece;Piece.Kind=EICHousePiece::FarmPlot;Piece.Variant=Farm;
    const auto* Style=FICHouseStyleRow::Find(Piece);
    if(!TestNotNull(TEXT("Farm construction style exists"),Style))return false;
    TestEqual(TEXT("DT and runtime capacity agree"),Style->MaximumOwnedCount,FICHouseBuildState::MaxFarmPlots);
    Piece.SetPlacementSize();
    FICWorldState State;State.PlayerHouse.PlotTier=3;State.PlayerHouse.LayoutVersion=FICHouseBuildState::CurrentLayoutVersion;
    Piece.ID=FGuid::NewGuid();Piece.Cell=FIntPoint(0,0);
    TestTrue(TEXT("Authored 1 by 1 farm footprint can be placed"),State.PlayerHouse.CanPlace(Piece));
    for(int32 I=0;I<28;++I){Piece.ID=FGuid::NewGuid();Piece.Cell=FIntPoint(I%10,I/10);Piece.FootprintCells=1;State.PlayerHouse.Pieces.Add(Piece);}
    State.PlayerHouse.ConstructionStock.Add(TEXT("FarmPlot"),1); // Old no-variant plot stock shares the cap.
    TestEqual(TEXT("Placed and legacy inventory share ownership"),State.PlayerHouse.OwnedFarmCount(),29);
    TestTrue(TEXT("The thirtieth farm is craftable"),ICConstructionCapacity::CanAdd(State,Farm,1));
    FICProductionJobState Job;Job.JobID=FGuid::NewGuid();Job.RecipeID=RecipeID;Job.Status=EICProductionJobStatus::Running;State.ProductionJobs.Add(Job.JobID,Job);
    TestFalse(TEXT("Another bench cannot create plot thirty-one"),ICConstructionCapacity::CanAdd(State,Farm,1));
    TestTrue(TEXT("Collecting own job does not count it twice"),ICConstructionCapacity::CanAdd(State,Farm,1,Job.JobID));
    State.ProductionJobs[Job.JobID].Status=EICProductionJobStatus::Ready;
    TestFalse(TEXT("Ready output still holds capacity"),ICConstructionCapacity::CanAdd(State,Farm,1));
    State.ProductionJobs[Job.JobID].Status=EICProductionJobStatus::Cancelled;
    TestTrue(TEXT("Cancelled job releases capacity"),ICConstructionCapacity::CanAdd(State,Farm,1));
    const auto Before=State.PlayerHouse;auto Recovered=Before;Recovered.Remove(Before.Pieces[0].ID);
    TestTrue(TEXT("Recovering an empty plot returns construction stock"),Recovered.ApplyStockDelta(Before));
    TestEqual(TEXT("Recovery cannot create extra ownership"),Recovered.OwnedFarmCount(),Before.OwnedFarmCount());
    auto Full=State.PlayerHouse;Full.ConstructionStock.Reset();
    for(int32 I=28;I<30;++I){Piece.ID=FGuid::NewGuid();Piece.Cell=FIntPoint(I%10,I/10);Full.Pieces.Add(Piece);}
    Piece.ID=FGuid::NewGuid();Piece.Cell=FIntPoint(0,4);
    TestFalse(TEXT("Thirty-one installed farms rejected"),Full.CanPlace(Piece));
    TestTrue(TEXT("Legacy layouts remain readable"),Full.IsValid());
    TestTrue(TEXT("Ordinary construction retains its separate 999 limit"),State.PlayerHouse.CanAddStock(TEXT("BASE_FloorWood"),999));
    const auto* Homes=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/World/DT_IC_Home.DT_IC_Home"));
    const auto* Home=Homes?Homes->FindRow<FICHomeRow>(TEXT("HOME_PLAYER_001"),TEXT("Farm contract"),false):nullptr;
    TestTrue(TEXT("No predetermined farm anchors"),Home&&Home->FarmPlotAnchorIDs.IsEmpty());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICAtlasCorrectionsContract,"IsekaiClass.Atlas.ExistingDataCorrections",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICAtlasCorrectionsContract::RunTest(const FString&)
{
    const auto* Effects=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_StatusEffect.DT_IC_StatusEffect"));
    const auto* Services=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/NPC/DT_IC_Service.DT_IC_Service"));
    if(!TestNotNull(TEXT("Effects table"),Effects)||!TestNotNull(TEXT("Services table"),Services))return false;
    for(FName ID:{FName(TEXT("STE_NPC_R01_009")),FName(TEXT("STE_NPC_R01_010")),FName(TEXT("STE_MON_R17_FURY")),FName(TEXT("STE_MON_R17_BURN"))})
    {
        const auto* Row=Effects->FindRow<FICStatusEffectRow>(ID,TEXT("Corrections"),false);
        TestTrue(*ID.ToString(),Row&&Row->RewardGoldMultiplier==1.0);
    }
    for(FName ID:Effects->GetRowNames())
    {
        const auto* Row=Effects->FindRow<FICStatusEffectRow>(ID,TEXT("Corrections"),false);
        if(Row&&!Row->bDeprecated&&Row->bHarmful)TestTrue(*ID.ToString(),Row->bRemovedByLivingTargetSleep);
    }
    for(FName ID:{FName(TEXT("SRV_MERCHANT_SHOP")),FName(TEXT("SRV_R01_006_SHOP"))})
    {
        const auto* Row=Services->FindRow<FICServiceRow>(ID,TEXT("Corrections"),false);
        TestTrue(*ID.ToString(),Row&&Row->HomeID.IsNone()&&Row->Type==EICServiceType::Shop);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICAtlasAchievementContract,"IsekaiClass.Atlas.AchievementReceipts",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICAtlasAchievementContract::RunTest(const FString&)
{
    auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_LifeAchievement.DT_IC_LifeAchievement"));
    if(!TestNotNull(TEXT("Achievement DT exists"),Table))return false;
    TestEqual(TEXT("Exactly 600 achievements"),Table->GetRowNames().Num(),600);
    TMap<FName,int32> Categories;
    for(FName ID:Table->GetRowNames())
    {
        const auto* Row=Table->FindRow<FICLifeAchievementRow>(ID,TEXT("Test"));if(!Row)return false;
        Categories.FindOrAdd(Row->Track)++;
        TSharedPtr<FJsonObject> Parsed;TestTrue(*ID.ToString(),FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Row->ConditionJSON),Parsed)&&Parsed.IsValid());
    }
    TestEqual(TEXT("12 categories"),Categories.Num(),12);
    for(const auto& Pair:Categories)TestEqual(*Pair.Key.ToString(),Pair.Value,50);
    FICWorldState State;
    const auto* Sum=Table->FindRow<FICLifeAchievementRow>(TEXT("ACH_V3_GATHER_18"),TEXT("Test"));
    const auto* Distinct=Table->FindRow<FICLifeAchievementRow>(TEXT("ACH_V3_GATHER_01"),TEXT("Test"));
    const auto* Chain=Table->FindRow<FICLifeAchievementRow>(TEXT("ACH_V3_GATHER_41"),TEXT("Test"));
    const auto* Streak=Table->FindRow<FICLifeAchievementRow>(TEXT("ACH_V3_FISH_38"),TEXT("Test"));
    if(!Sum||!Distinct||!Chain||!Streak)return false;
    auto Gather=UICAtlasAchievementLibrary::Make(FGuid::NewGuid(),TEXT("resource_collected"),TEXT("RES_R01_GATHER_07"),TEXT("R01"),7,0,600);
    UICAtlasAchievementLibrary::Record(State,Gather);UICAtlasAchievementLibrary::Record(State,Gather);
    TestEqual(TEXT("Replayed receipt cannot duplicate harvested quantity"),UICAtlasAchievementLibrary::Progress(*Sum,State).X,7);
    Gather.ActionID=FGuid::NewGuid();UICAtlasAchievementLibrary::Record(State,Gather);
    TestEqual(TEXT("Second real harvest is credited"),UICAtlasAchievementLibrary::Progress(*Sum,State).X,14);
    TestEqual(TEXT("Same species is one discovery"),UICAtlasAchievementLibrary::Progress(*Distinct,State).X,1);
    TestEqual(TEXT("Gather/cook chain remains incomplete"),UICAtlasAchievementLibrary::Progress(*Chain,State).X,1);
    auto Cook=UICAtlasAchievementLibrary::Make(FGuid::NewGuid(),TEXT("recipe_completed"),TEXT("PLAN_PROCESS_0"),NAME_None,1,0,610);
    UICAtlasAchievementLibrary::Record(State,Cook);
    TestEqual(TEXT("Gather followed by cooking completes both clauses"),UICAtlasAchievementLibrary::Progress(*Chain,State).X,2);
    for(int32 I=0;I<2;++I)UICAtlasAchievementLibrary::Record(State,UICAtlasAchievementLibrary::Make(FGuid::NewGuid(),TEXT("fish_caught"),TEXT("FSH_NEW_R01_01"),TEXT("R01"),1,0,620));
    TestEqual(TEXT("Two successful catches"),UICAtlasAchievementLibrary::Progress(*Streak,State).X,2);
    auto Failed=UICAtlasAchievementLibrary::Make(FGuid::NewGuid(),TEXT("fish_caught"),TEXT("FSH_NEW_R01_01"),TEXT("R01"),0,0,621);Failed.bSuccess=false;
    UICAtlasAchievementLibrary::Record(State,Failed);
    TestEqual(TEXT("Failed cast resets streak"),UICAtlasAchievementLibrary::Progress(*Streak,State).X,0);
    for(int32 I=0;I<3;++I)UICAtlasAchievementLibrary::Record(State,UICAtlasAchievementLibrary::Make(FGuid::NewGuid(),TEXT("fish_caught"),TEXT("FSH_NEW_R01_01"),TEXT("R01"),1,0,622));
    UICAtlasAchievementLibrary::Record(State,Failed);
    TestEqual(TEXT("Completed achievement never rolls back"),UICAtlasAchievementLibrary::Progress(*Streak,State).X,3);
    return true;
}
#endif
