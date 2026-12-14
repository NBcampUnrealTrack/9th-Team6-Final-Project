// 기존 맵을 새 월드 파티션 맵으로 전환하는 에디터용 명령입니다.
// 검색·보고 단계와 실제 에셋 저장 단계를 구분하며 원본 및 변환 대상 맵 경로가 중요합니다.

#include "ICWorldPartitionConvertCommandlet.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "LandscapeProxy.h"
#include "LandscapeInfo.h"
#include "World/Anchors/ICWorldAnchor.h"
#include "World/Warp/ICWarpStone.h"
#include "NavMesh/RecastNavMesh.h"
#include "UObject/UnrealType.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "HAL/FileManager.h"
#include "UObject/GarbageCollection.h"
#include "Editor.h"
#include "Components/ChildActorComponent.h"
#include "WorldPartition/WorldPartitionRuntimeSpatialHash.h"
#include "WorldPartition/WorldPartitionEditorSpatialHash.h"

UICWorldPartitionConvertCommandlet::UICWorldPartitionConvertCommandlet(const FObjectInitializer& O) : Super(O)
{
    EditorHashClass = UWorldPartitionEditorSpatialHash::StaticClass();
    RuntimeHashClass = UWorldPartitionRuntimeSpatialHash::StaticClass();
}

int32 UICWorldPartitionConvertCommandlet::Main(const FString& Params)
{
    // Never allow an accidental in-place conversion with this project tool.
    if (!FParse::Param(*Params, TEXT("ConversionSuffix")) || FParse::Param(*Params, TEXT("DeleteSourceLevels")))
    {
        UE_LOG(LogWorldPartitionConvertCommandlet, Error, TEXT("IC converter requires -ConversionSuffix and forbids -DeleteSourceLevels."));
        return 1;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("NullRHI")) && !FParse::Param(*Params, TEXT("ReportOnly")))
    {
        UE_LOG(LogWorldPartitionConvertCommandlet, Error, TEXT("IC landscape conversion requires a real RHI. Use -AllowCommandletRendering -RenderOffscreen, never -NullRHI for a saved conversion."));
        return 1;
    }
    const FDelegateHandle GCReport = FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([this]()
    {
        for (const auto& Entry : ConversionActorNames)
            if (!Entry.Key.IsValid()) UE_LOG(LogWorldPartitionConvertCommandlet, Display, TEXT("IC GC released: %s"), *Entry.Value);
    });
    const int32 Result=Super::Main(Params);
    FCoreUObjectDelegates::GetPostGarbageCollect().Remove(GCReport);
    if (bOwnPhysicsScene && ConversionWorld)
        GEditor->CleanupPhysicsSceneThatWasInitializedForSave(ConversionWorld, bForceInitializedWorld);
    ConversionWorld = nullptr;
    ConversionActors.Reset();
    ConversionActorNames.Reset();
    return Result;
}

bool UICWorldPartitionConvertCommandlet::PrepareStreamingLevelForConversion(ULevelStreaming* StreamingLevel)
{
    // Legacy levels are all AlwaysLoaded. Carrying that setting to every tree,
    // NPC anchor and building defeats spatial streaming. Keep actor flags here;
    // global actors are selected explicitly in PerformAdditionalActorChanges.
    return StreamingLevel && StreamingLevel->GetLoadedLevel();
}

bool UICWorldPartitionConvertCommandlet::GetAdditionalLevelsToConvert(ULevel* Level, TArray<ULevel*>& SubLevels)
{
    int32 Moved = 0;
    for (ULevel* SubLevel : SubLevels)
    {
        const auto Actors = SubLevel->Actors;
        for (AActor* Actor : Actors)
        {
            if (IsValid(Actor) && Actor->IsA<ALandscapeProxy>())
            {
                const FTransform Before = Actor->GetActorTransform();
                ChangeObjectOuter(Actor, Level);
                if (Actor->GetLevel() != Level || !Actor->GetActorTransform().Equals(Before))
                {
                    UE_LOG(LogWorldPartitionConvertCommandlet, Error, TEXT("Landscape reparent failed: %s"), *Actor->GetPathName());
                    return false;
                }
                ++Moved;
            }
        }
    }
    ULandscapeInfo::RecreateLandscapeInfo(Level->GetWorld(), false);
    UE_LOG(LogWorldPartitionConvertCommandlet, Display, TEXT("IC: moved %d landscape actors to persistent ownership without changing transforms."), Moved);
    return true;
}

void UICWorldPartitionConvertCommandlet::PerformAdditionalActorChanges(AActor* Actor) const
{
    if (!bPreparedSavePackages)
    {
        auto* Self = const_cast<UICWorldPartitionConvertCommandlet*>(this);
        Self->bPreparedSavePackages = true;
        // Embedded foliage shared by several source levels can enqueue the same
        // package more than once. SAVE_Async would concurrently truncate/write it.
        TSet<FName> Seen;
        const int32 Duplicates = Self->PackagesToSave.RemoveAll([&Seen](UPackage* Package)
        {
            if (!Package) return true;
            const FName Name = Package->GetFName();
            if (Seen.Contains(Name)) return true;
            Seen.Add(Name);return false;
        });
        UE_LOG(LogWorldPartitionConvertCommandlet, Display, TEXT("IC: removed %d duplicate package writes."), Duplicates);
    }
    // Child actors belong to their component, not to a separate external package.
    // Restore the current instances after the base commandlet's raw snapshot/GC.
    TInlineComponentArray<UChildActorComponent*> Children(Actor);
    for (UChildActorComponent* Component : Children)
        if (AActor* Child = Component->GetChildActor(); IsValid(Child))
            Child->GetLevel()->Actors.AddUnique(Child);
    if (auto* Nav = Cast<ARecastNavMesh>(Actor))
    {
        Nav->bIsWorldPartitioned = true;
        Nav->bFixedTilePoolSize = true;
        // 워프 중 출발지와 목적지의 지형 타일이 잠시 함께 상주합니다.
        Nav->TilePoolSize = 131072;
        if (auto* Mode = FindFProperty<FEnumProperty>(Nav->GetClass(), TEXT("RuntimeGeneration")))
            Mode->GetUnderlyingProperty()->SetIntPropertyValue(Mode->ContainerPtrToValuePtr<void>(Nav), static_cast<uint64>(ERuntimeGenerationType::Dynamic));
    }
    if (!Actor || !Actor->CanChangeIsSpatiallyLoadedFlag()) return;
    const FString Class = Actor->GetClass()->GetName();
    const auto* Anchor = Cast<AICWorldAnchor>(Actor);
    const bool Global = Actor->IsA<APlayerStart>() || Class.Contains(TEXT("Sky")) || Class.Contains(TEXT("DirectionalLight"))
        || Class.Contains(TEXT("HeightFog")) || Class.Contains(TEXT("PostProcess")) || Class.Contains(TEXT("DayNight"))
        || Class.Contains(TEXT("RecastNavMesh")) || Class.Contains(TEXT("NavMeshBounds")) || Class.Contains(TEXT("WorldSettings"))
        || Actor->IsA<AICWarpStone>() || (Anchor && Anchor->AnchorID.ToString().Contains(TEXT("WRP_")));
    Actor->SetIsSpatiallyLoaded(!Global);
}

void UICWorldPartitionConvertCommandlet::PerformAdditionalWorldCleanup(UWorld* World) const
{
    auto* Self = const_cast<UICWorldPartitionConvertCommandlet*>(this);
    Self->ConversionWorld = World;
    Self->bOwnPhysicsScene = GEditor->InitializePhysicsSceneForSaveIfNecessary(World, Self->bForceInitializedWorld);
    // The base commandlet snapshots raw actor pointers before its first GC.
    // Release obsolete sublevel/editor actors now, before that snapshot exists.
    // Do not resurrect garbage actors: their owning components recreate transient
    // helpers as needed. The authored placement manifest is checked separately.
    TArray<TPair<TWeakObjectPtr<AActor>, FString>> BeforeGC;
    for (AActor* Actor : World->PersistentLevel->Actors)
        if (IsValid(Actor))
        {
            BeforeGC.Emplace(Actor, FString::Printf(TEXT("%s %s Transient=%d Child=%d"),
                *Actor->GetName(), *Actor->GetClass()->GetName(), Actor->HasAnyFlags(RF_Transient), Actor->GetParentActor()!=nullptr));
            const_cast<UICWorldPartitionConvertCommandlet*>(this)->ConversionActorNames.Add(Actor, BeforeGC.Last().Value);
            const_cast<UICWorldPartitionConvertCommandlet*>(this)->ConversionActors.Add(Actor);
        }
    if (!bReportOnly)
    {
        CollectGarbage(RF_Standalone);
        for (const auto& Entry : BeforeGC)
            if (!Entry.Key.IsValid())
                UE_LOG(LogWorldPartitionConvertCommandlet, Display, TEXT("IC pre-snapshot cleanup: %s"), *Entry.Value);
        // UE 5.8 retains obsolete child pointers in the converter's raw ActorList
        // when their parent changes packaging. Leave components/class/templates
        // intact and let the parent serialize/recreate its child. They are added
        // back by PerformAdditionalActorChanges after that raw list's GC pass.
        const int32 ChildrenRemoved = World->PersistentLevel->Actors.RemoveAll([](const TObjectPtr<AActor>& Actor)
        { return IsValid(Actor) && Actor->GetParentComponent() != nullptr; });
        UE_LOG(LogWorldPartitionConvertCommandlet, Display, TEXT("IC: deferred %d component-owned children; classes and transforms unchanged."), ChildrenRemoved);
    }
    FString Rows=TEXT("Name\tClass\tX\tY\tZ\tGUID\n");
    for (const AActor* Actor : World->PersistentLevel->Actors)
        if (IsValid(Actor))
        {
            const_cast<UICWorldPartitionConvertCommandlet*>(this)->ConversionActors.Add(const_cast<AActor*>(Actor));
            const FVector P=Actor->GetActorLocation();
            Rows+=FString::Printf(TEXT("%s\t%s\t%.6f\t%.6f\t%.6f\t%s\n"),*Actor->GetName(),*Actor->GetClass()->GetName(),P.X,P.Y,P.Z,*Actor->GetActorGuid().ToString());
        }
    const FString Directory=TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/WorldPartition_20261207");
    IFileManager::Get().MakeDirectory(*Directory,true);
    FFileHelper::SaveStringToFile(Rows,*(Directory/TEXT("ConvertedActors.tsv")),FFileHelper::EEncodingOptions::ForceUTF8);
}
