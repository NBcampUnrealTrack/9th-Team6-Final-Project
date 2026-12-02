#include "Life/Production/ICLifeMasterySubsystem.h"

#include "Engine/GameInstance.h"
#include "World/State/ICWorldStateSubsystem.h"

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

void UICLifeMasterySubsystem::Award(FICWorldState& State, FName Track) const
{
    const FICLifeMasteryRow Current = Resolve(State, Track);
    if (Current.Track.IsNone()) return;
    const FName CountKey(*(TEXT("Life.Actions.") + Track.ToString()));
    const int32 Count = State.ProgressionStages.FindRef(CountKey);
    State.ProgressionStages.Add(CountKey,Count<MAX_int32?Count+1:Count);
    if (Current.Level >= 10 || Current.GrantedXP <= 0) return;
    const FName Key = KeyFor(Track);
    const int64 Updated = int64(State.ProgressionStages.FindRef(Key)) + Current.GrantedXP;
    State.ProgressionStages.Add(Key, int32(FMath::Min<int64>(Updated, MAX_int32)));
}
