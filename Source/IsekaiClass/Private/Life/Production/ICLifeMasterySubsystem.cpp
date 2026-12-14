// 생활 활동에서 얻는 숙련 경험치와 품질 보너스를 관리합니다.
// 작업에 성공한 기록과 현재 숙련도를 읽어 적용할 혜택을 계산합니다.

#include "Life/Production/ICLifeMasterySubsystem.h"

#include "Engine/GameInstance.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Combat/ICStatusEffectRow.h"
#include "Life/Production/ICLifeSkillBonuses.h"
#include "Time/ICTimeSubsystem.h"

namespace
{
FName KeyFor(FName Track)
{
    return FName(*(TEXT("Life.Mastery.") + Track.ToString()));
}
}

void UICLifeMasterySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Collection.InitializeDependency<UICWorldStateSubsystem>();
    Rules = LoadObject<UDataTable>(nullptr,
        TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_LifeMastery.DT_IC_LifeMastery"));
}

int32 UICLifeMasterySubsystem::GetExperience(FName Track) const
{
    const auto* WorldState = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    return WorldState->ExportState().ProgressionStages.FindRef(KeyFor(Track));
}

FICLifeMasteryRow UICLifeMasterySubsystem::GetMastery(FName Track) const
{
    return Resolve(GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState(), Track);
}

FICLifeMasteryRow UICLifeMasterySubsystem::Resolve(const FICWorldState& State, FName Track) const
{
    FICLifeMasteryRow Result;
    if (!Rules || Rules->GetRowStruct() != FICLifeMasteryRow::StaticStruct()) return Result;
    const int32 XP = State.ProgressionStages.FindRef(KeyFor(Track));
    for (int32 Level = 10; Level >= 1; --Level)
    {
        const FName RowName(*FString::Printf(TEXT("%s_%02d"), *Track.ToString(), Level));
        const auto* Row = Rules->FindRow<FICLifeMasteryRow>(RowName, TEXT("Life mastery"), false);
        if (Row && XP >= Row->RequiresXP) return *Row;
    }
    return Result;
}

int32 UICLifeMasterySubsystem::RollMaterialGrade(const FICLifeMasteryRow& Row,double Uniform01)
{
    if(Row.RanchGradeWeights.Num()!=5||!FMath::IsFinite(Uniform01))return 0;
    double Total=0;
    for(double Weight:Row.RanchGradeWeights){if(!FMath::IsFinite(Weight)||Weight<0)return 0;Total+=Weight;}
    if(!FMath::IsFinite(Total)||Total<=0)return 0;
    double Roll=FMath::Clamp(Uniform01,0.,1.-UE_DOUBLE_SMALL_NUMBER)*Total;
    for(int32 Grade=0;Grade<5;++Grade){Roll-=Row.RanchGradeWeights[Grade];if(Roll<0)return Grade;}
    return 4;
}

int32 UICLifeMasterySubsystem::AwardAmount(const FICLifeMasteryRow& Row, int32 RecipeXP)
{
    if (Row.Level >= 10) return 0;
    return FMath::Max(0, RecipeXP > 0 ? RecipeXP : Row.GrantedXP);
}

void UICLifeMasterySubsystem::Award(FICWorldState& State, FName Track, int32 RecipeXP) const
{
    const FICLifeMasteryRow Current = Resolve(State, Track);
    if (Current.Track.IsNone()) return;
    const FName CountKey(*(TEXT("Life.Actions.") + Track.ToString()));
    const int32 Count = State.ProgressionStages.FindRef(CountKey);
    State.ProgressionStages.Add(CountKey,Count<MAX_int32?Count+1:Count);
    const auto* Time=GetGameInstance()->GetSubsystem<UICTimeSubsystem>();
    const double Bonus=Time?FICLifeSkillBonuses::Resolve(State,GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>(),Time->GetClock().PlaySecond).MasteryXP.FindRef(Track):0.;
    const int32 GrantedXP = FMath::FloorToInt(AwardAmount(Current, RecipeXP)*(1+FMath::Clamp(Bonus,0.,1.)));
    if (GrantedXP <= 0) return;
    const FName Key = KeyFor(Track);
    const int64 Updated = int64(State.ProgressionStages.FindRef(Key)) + GrantedXP;
    State.ProgressionStages.Add(Key, int32(FMath::Min<int64>(Updated, MAX_int32)));
}

void UICLifeMasterySubsystem::ConsumeActionBonus(FICWorldState& State,FName Track,double Now,double& SPCost,double& Duration) const
{
    auto* Player=State.Characters.Find(UICWorldStateSubsystem::PlayerId());
    auto* Definitions=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    if(!Player||!Definitions)return;
    for(int32 Index=Player->Combat.Effects.Num()-1;Index>=0;--Index)
    {
        const auto& Effect=Player->Combat.Effects[Index];FICDefinitionResult Result;
        const auto* Rule=Definitions->Find<FICStatusEffectRow>(Effect.EffectID,Result);
        if(!Rule||Rule->LifeActionTrack.IsNone()||Rule->LifeActionTrack!=Track||(!Rule->bPermanent&&Effect.ExpiresAtPlaySecond<=Now))continue;
        SPCost=FMath::Max(0.,SPCost-FMath::Min(FMath::Max(0.,Rule->LifeSPDiscountCap),SPCost*FMath::Clamp(Rule->LifeSPDiscountRatio,0.,1.)));
        Duration*=FMath::Clamp(Rule->LifeDurationMultiplier,.1,1.);
        Player->Combat.Effects.RemoveAt(Index);
        break;
    }
    if (Track == TEXT("gather")) SPCost = FMath::RoundToDouble(SPCost);
}
