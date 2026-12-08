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
