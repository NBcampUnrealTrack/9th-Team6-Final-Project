// 캐릭터의 스킬에 따라 생활 작업에 적용될 보너스를 계산합니다.
// 생활 행동별 규칙이 사용 가능한 스킬과 수치를 일관되게 읽도록 합니다.

#include "Life/Production/ICLifeSkillBonuses.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Combat/ICStatusEffectRow.h"
#include "Data/Rows/Life/ICRecipeRow.h"
#include "World/State/ICWorldStateSubsystem.h"

namespace
{
void Merge(TMap<FName,double>& Into,const TMap<FName,double>& From,double Min,double Max,bool Lower=false)
{
    for(const auto& Pair:From)
    {
        if(Pair.Key.IsNone()||!FMath::IsFinite(Pair.Value))continue;
        double& Value=Into.FindOrAdd(Pair.Key,Lower?1.:0.);
        const double Bounded=FMath::Clamp(Pair.Value,Min,Max);
        Value=Lower?FMath::Min(Value,Bounded):FMath::Max(Value,Bounded);
    }
}
double Bounded(double Value,double Min,double Max,double Fallback)
{return FMath::IsFinite(Value)?FMath::Clamp(Value,Min,Max):Fallback;}
FName StationTrack(const FICRecipeRow& R)
{return FName(*R.StationType.ToString().ToLower());}
}

void FICLifeSkillBonuses::Include(const FICStatusEffectRow& Row)
{
    Merge(Duration,Row.LifeDurationMultipliers,.5,1,true);
    Merge(Quality,Row.LifeQualityUpgradeChances,0,.25);
    Merge(ExtraYield,Row.LifeExtraYieldChances,0,1);
    Merge(RareYield,Row.LifeRareYieldBonus,0,.1);
    Merge(MasteryXP,Row.MasteryXPBonus,0,1);
    FoodDuration=FMath::Max(FoodDuration,Bounded(Row.FoodDurationMultiplier,1,1.5,1));
    FoodPotency=FMath::Max(FoodPotency,Bounded(Row.FoodPotencyMultiplier,1,1.25,1));
    Sell=FMath::Max(Sell,Bounded(Row.ShopSellMultiplier,1,1.15,1));
    Buy=FMath::Min(Buy,Bounded(Row.ShopBuyMultiplier,.85,1,1));
    Loot=FMath::Max(Loot,Bounded(Row.LootChanceMultiplier,1,1.25,1));
}
double FICLifeSkillBonuses::WorkDuration(FName Track) const
{const double* Value=Duration.Find(Track);return Value?*Value:1.;}
double FICLifeSkillBonuses::RecipeDuration(const FICRecipeRow& Recipe) const
{return FMath::Min(WorkDuration(Recipe.MasteryTrack),WorkDuration(StationTrack(Recipe)));}
double FICLifeSkillBonuses::RecipeQuality(const FICRecipeRow& Recipe) const
{return FMath::Max(Quality.FindRef(Recipe.MasteryTrack),Quality.FindRef(StationTrack(Recipe)));}
int32 FICLifeSkillBonuses::UpgradeGrade(int32 Grade,FName Track,double Roll) const
{return FMath::Clamp(Grade+(FMath::IsFinite(Roll)&&Roll>=0&&Roll<Quality.FindRef(Track)?1:0),0,4);}
int32 FICLifeSkillBonuses::BonusYield(FName Track,double Roll) const
{return FMath::IsFinite(Roll)&&Roll>=0&&Roll<ExtraYield.FindRef(Track)?1:0;}
int32 FICLifeSkillBonuses::PurchasePrice(int32 BasePrice,int32 BaseSellPrice,double AffinityDiscount) const
{
    if(BasePrice<=0)return 0;
    const double Factor=FMath::Min(Buy,1.-Bounded(AffinityDiscount,0,1,0));
    // Buying and immediately reselling cannot mint gold, even with two trade skills.
    const int64 Floor=int64(FMath::CeilToDouble(FMath::Max(0,BaseSellPrice)*1.15))+1;
    return int32(FMath::Clamp<int64>(FMath::Max<int64>(Floor,int64(FMath::FloorToDouble(BasePrice*Factor))),1,MAX_int32));
}
FICLifeSkillBonuses FICLifeSkillBonuses::ResolveCharacter(const FICCharacterState& C,UICDefinitionSubsystem* D,double Now)
{
    FICLifeSkillBonuses Result;
    if(!D||C.IsDowned()||C.HP<=0||!FMath::IsFinite(Now))return Result;
    FICDefinitionResult Lookup;
    for(const auto& E:C.Combat.Effects)
        if(!E.bHarmful&&(E.bInfinite||E.ExpiresAtPlaySecond>Now))
            if(const auto* Row=D->Find<FICStatusEffectRow>(E.EffectID,Lookup);Row&&!Row->bHarmful&&!Row->bDeprecated)
                Result.Include(*Row);
    return Result;
}
FICLifeSkillBonuses FICLifeSkillBonuses::Resolve(const FICWorldState& State,UICDefinitionSubsystem* D,double Now)
{
    const auto* Player=State.Characters.Find(UICWorldStateSubsystem::PlayerId());
    return Player?ResolveCharacter(*Player,D,Now):FICLifeSkillBonuses();
}
