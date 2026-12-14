// 가구·건축을 배치할 수 있는 수량이나 공간 조건을 계산합니다.
// 새 배치를 시작하거나 확정하기 전에 집에 남은 여유를 판단합니다.

#include "Life/Production/ICConstructionCapacity.h"
#include "World/State/ICWorldStateTypes.h"
#include "Data/Rows/Life/ICRecipeRow.h"
#include "Engine/DataTable.h"

int32 ICConstructionCapacity::PendingCount(const FICWorldState& State,FName Variant,FGuid IgnoreJob)
{
    const auto* Recipes=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Recipes/DT_IC_Recipe.DT_IC_Recipe"));
    const bool bFarm=FICHouseBuildState::IsFarmVariant(Variant);
    int64 Count=0;
    if(Recipes)for(const auto& Pair:State.ProductionJobs)
    {
        const auto& Job=Pair.Value;
        if(Pair.Key==IgnoreJob || (Job.Status!=EICProductionJobStatus::Running && Job.Status!=EICProductionJobStatus::Ready))continue;
        const auto* Recipe=Recipes->FindRow<FICRecipeRow>(Job.RecipeID,TEXT("Construction reservation"),false);
        if(!Recipe||Recipe->ResultKind!=EICProductionResultKind::HousingPart)continue;
        if(Recipe->HousingVariant==Variant || (bFarm&&FICHouseBuildState::IsFarmVariant(Recipe->HousingVariant)))
            Count+=FMath::Max(0,Recipe->HousingCount);
    }
    return int32(FMath::Min<int64>(MAX_int32,Count));
}
bool ICConstructionCapacity::CanAdd(const FICWorldState& State,FName Variant,int32 Count,FGuid IgnoreJob)
{
    return State.PlayerHouse.CanAddStock(Variant,Count,PendingCount(State,Variant,IgnoreJob));
}
