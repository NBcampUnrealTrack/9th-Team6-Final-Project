// 아틀라스 자료와 관련된 폴리지 배치를 에디터에서 점검·정리합니다.
// 풀과 나무를 한꺼번에 배치하는 폴리지의 대상과 실제 위치를 비교할 때 사용합니다.

#include "Debug/ICAtlasFoliageCleanup.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#if WITH_EDITOR
#include "InstancedFoliageActor.h"
#include "InstancedFoliage.h"
#include "FoliageType.h"
#endif

TArray<FString> UICAtlasFoliageCleanup::InspectAtlasFoliage(UObject* WorldContext)
{
    TArray<FString> Result;
#if WITH_EDITOR
    UWorld* World=GEngine->GetWorldFromContextObject(WorldContext,EGetWorldErrorMode::ReturnNull);
    if(!World)return Result;
    for(TActorIterator<AInstancedFoliageActor> It(World);It;++It)
    {
        if(It->GetLevel()!=World->PersistentLevel)continue;
        It->ForEachFoliageInfo([&](UFoliageType* Type,FFoliageInfo& Info)
        {
            if(Type&&Type->GetPathName().StartsWith(TEXT("/Game/IsekaiClass/Life/Rebuild/AtlasFoliage/FT_")))
                Result.Add(FString::Printf(TEXT("%s|%d"),*Type->GetPathName(),Info.Instances.Num()));
            return true;
        });
    }
    Result.Sort();
#endif
    return Result;
}

bool UICAtlasFoliageCleanup::RemoveAtlasFoliage(UObject* WorldContext,const TArray<FString>& ExpectedPaths,int32 ExpectedInstances)
{
#if WITH_EDITOR
    UWorld* World=GEngine->GetWorldFromContextObject(WorldContext,EGetWorldErrorMode::ReturnNull);
    if(!World||ExpectedPaths.IsEmpty()||ExpectedInstances<0)return false;
    TSet<FString> Expected,Found;
    for(const FString& Path:ExpectedPaths)
    {
        if(!Path.StartsWith(TEXT("/Game/IsekaiClass/Life/Rebuild/AtlasFoliage/FT_")))return false;
        Expected.Add(Path);
    }
    if(Expected.Num()!=ExpectedPaths.Num())return false;
    int32 Count=0;
    TArray<TPair<AInstancedFoliageActor*,TArray<UFoliageType*>>> Pending;
    for(TActorIterator<AInstancedFoliageActor> It(World);It;++It)
    {
        if(It->GetLevel()!=World->PersistentLevel)continue;
        TArray<UFoliageType*> Types;
        It->ForEachFoliageInfo([&](UFoliageType* Type,FFoliageInfo& Info)
        {
            if(Type&&Expected.Contains(Type->GetPathName())){Types.Add(Type);Found.Add(Type->GetPathName());Count+=Info.Instances.Num();}
            return true;
        });
        if(!Types.IsEmpty())Pending.Emplace(*It,MoveTemp(Types));
    }
    if(Count!=ExpectedInstances||Found.Num()!=Expected.Num())return false;
    for(auto& Pair:Pending){Pair.Key->Modify();Pair.Key->RemoveFoliageType(Pair.Value.GetData(),Pair.Value.Num());Pair.Key->MarkPackageDirty();}
    return true;
#else
    return false;
#endif
}

bool UICAtlasFoliageCleanup::RemoveFoliageAt(AActor* Actor,const TArray<FVector>& Positions)
{
#if WITH_EDITOR
    auto* Foliage=Cast<AInstancedFoliageActor>(Actor);
    if(!Foliage||Positions.IsEmpty())return false;
    TMap<FFoliageInfo*,TArray<int32>> Pending;
    for(const FVector& Position:Positions)
    {
        FFoliageInfo* Match=nullptr;
        int32 Index=INDEX_NONE,Count=0;
        Foliage->ForEachFoliageInfo([&](UFoliageType*,FFoliageInfo& Info)
        {
            for(int32 I=0;I<Info.Instances.Num();++I)
                if(Info.Instances[I].Location.Equals(Position,1.0))
                {Match=&Info;Index=I;++Count;}
            return Count<2;
        });
        if(Count!=1)return false;
        auto& Indices=Pending.FindOrAdd(Match);
        if(Indices.Contains(Index))return false;
        Indices.Add(Index);
    }
    Foliage->Modify();
    for(auto& Pair:Pending)Pair.Key->RemoveInstances(Pair.Value,true);
    Foliage->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}
