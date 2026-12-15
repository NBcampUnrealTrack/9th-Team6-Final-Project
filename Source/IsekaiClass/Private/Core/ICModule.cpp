// Unreal이 이 프로젝트의 주 모듈을 발견하고 시작할 수 있도록 등록합니다.
// 모듈은 한 덩어리로 빌드되고 엔진에서 함께 불러오는 코드입니다.



#include "Core/ICModule.h"
#include "Debug/ICLog.h"
#include "Modules/ModuleManager.h"

#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "EngineUtils.h"
#if !WITH_EDITOR
#include "RHI.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Serialization/PackageStore.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeHash.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "Shader.h"
#include "ShaderCodeLibrary.h"
#include "Containers/Ticker.h"
#endif
#if WITH_EDITOR
#include "GameDelegates.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"
#endif

namespace
{
#if WITH_EDITOR
// 문자열로 읽는 에셋은 쿠커가 참조를 따라갈 수 없습니다. 샘플 팩 전체 대신 실제 사용하는 파일만 넣습니다.
void IncludeRuntimeAssets(TConstArrayView<const ITargetPlatform*>, TArray<FName>& Packages, TArray<FName>&)
{
    TArray<FString> RuntimeAssets;
    GConfig->GetArray(TEXT("IC.RuntimeAssets"), TEXT("Package"), RuntimeAssets, GGameIni);
    for (const FString& Path : RuntimeAssets)
    {
        if (!FPackageName::DoesPackageExist(Path))
        {
            UE_LOG(LogICCore, Error, TEXT("Missing required runtime package: %s"), *Path);
            continue;
        }
        Packages.AddUnique(FName(*Path));
    }
}
#endif

// 높이 안개는 맵 전체에 영향을 줍니다. 포함된 보스 맵의 안개가 먼저 등록돼도 마을 하늘을 가리지 않게 합니다.
void ConfigureOpenWorld(const UWorld::FActorsInitializedParams& Params)
{
    UWorld* World = Params.World;
    if (!World || !World->IsGameWorld() || !World->GetMapName().EndsWith(TEXT("L_NewOpenWorld_WP"))) return;

    // R04 전환 중 절차형 메시가 광선 추적 목록에서 빠지지 않도록 8GB급 이상만 여유를 둡니다.
    // 드라이버 예약분 때문에 8GB 카드도 7899MiB로 보고될 수 있습니다. 더 높은 개별 설정은 유지합니다.
#if !WITH_EDITOR
    if (!IsRunningDedicatedServer() && GRHIGlobals.GpuInfo.DedicatedVideoMemory >= 7680ull * 1024 * 1024)
    {
        if (auto* Pool = IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing.ResidentGeometryMemoryPoolSizeInMB")))
        {
            if (Pool->GetInt() == 400 && (Pool->GetFlags() & ECVF_SetByMask) == ECVF_SetByConstructor)
                Pool->Set(768, ECVF_SetByProjectSetting);
            UE_LOG(LogICCore, Log, TEXT("Open world ray tracing pool = %d MiB"), Pool->GetInt());
        }
    }
#endif
    // 편집 중 안개를 옮겨도 유지되도록 위치 대신 WP의 고유 액터 이름으로 찾습니다.
    // 기준 액터가 사라졌다면 임의로 전체 안개를 끄지 않습니다.
    static const FName MainFogName(TEXT("ExponentialHeightFog_3"));
    AExponentialHeightFog* MainFog = nullptr;
    TArray<AExponentialHeightFog*> Fogs;
    for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
    {
        Fogs.Add(*It);
        if (It->GetFName() == MainFogName) MainFog = *It;
    }
    if (!MainFog)
    {
        UE_LOG(LogICCore, Warning, TEXT("World fog actor %s is missing"), *MainFogName.ToString());
        return;
    }
    for (AExponentialHeightFog* Fog : Fogs)
    {
        Fog->GetComponent()->SetVisibility(Fog == MainFog);
    }
    UE_LOG(LogICCore, Log, TEXT("World fog %s selected from %d actors"), *MainFog->GetName(), Fogs.Num());
}
}

#if !WITH_EDITOR
// 타이틀 화면에서 IoStore의 머티리얼과 효과에 연결된 셰이더 코드만 미리 요청합니다.
// 텍스처, 모델, 액터를 로드하지 않으며 동일한 셰이더는 한 번만 읽습니다.
class FICShaderWarmup
{
    TArray<FShaderHash> Pending;
    TArray<TRefCountPtr<FShaderMapResource>> Loaded;
    FTSTicker::FDelegateHandle Timer;
    bool bStarted=false;
    bool bWorldQueued=false;
    TSet<FShaderHash> Requested;
public:
    void Start(const UWorld::FActorsInitializedParams& Params)
    {
        UWorld* World=Params.World;
        if(!World || !World->IsGameWorld() || !FApp::CanEverRender() || !FShaderCodeLibrary::IsEnabled()
            || !FShaderCodeLibrary::AreShaderMapsPreloadedAtLoadTime()
            || FParse::Param(FCommandLine::Get(),TEXT("ICNoShaderWarmup")))return;

        TArray<FName> Packages;
        if(!bStarted && World->GetMapName().EndsWith(TEXT("L_Title")))
        {
            bStarted=true;
            IAssetRegistry& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
            TArray<FAssetData> Materials;
            FARFilter Filter;
            Filter.ClassPaths.Add(UMaterial::StaticClass()->GetClassPathName());
            Filter.ClassPaths.Add(UMaterialInstanceConstant::StaticClass()->GetClassPathName());
            // 맵 자체에 저장된 셰이더는 월드 초기화보다 한 단계 앞서 요청해야 합니다.
            Filter.ClassPaths.Add(UWorld::StaticClass()->GetClassPathName());
            Filter.ClassPaths.Add(FTopLevelAssetPath(TEXT("/Script/Niagara"),TEXT("NiagaraSystem")));
            Filter.bIncludeOnlyOnDiskAssets=true;
            Registry.GetAssets(Filter,Materials);
            for(const auto& Asset:Materials)Packages.Add(Asset.PackageName);
        }
        else if(!bWorldQueued && World->GetMapName().EndsWith(TEXT("L_NewOpenWorld_WP")))
        {
            // 랜드스케이프 재질 일부는 독립 에셋이 아니라 WP 셀 안에 저장됩니다.
            // 셀을 강제 로드하지 않고 패키지 목차에서 해당 셰이더의 키만 확인합니다.
            bWorldQueued=true;
            if(const auto* Partition=World->GetWorldPartition(); Partition && Partition->RuntimeHash)
            {
                const UWorldPartitionRuntimeHash* Hash=Partition->RuntimeHash;
                Hash->ForEachStreamingCells([&Packages](const UWorldPartitionRuntimeCell* Cell)
                {
                    if(Cell)Packages.Add(Cell->GetLevelPackageName());
                    return true;
                });
            }
        }
        else return;

        const bool bRunning=!Pending.IsEmpty();
        {
            auto& Store=FPackageStore::Get();
            FPackageStoreReadScope Read(Store);
            for(FName Name:Packages)
            {
                if(Name.IsNone())continue;
                FPackageStoreEntry Entry;
                if(Store.GetPackageStoreEntry(FPackageId::FromName(Name),Name,Entry)!=EPackageStoreEntryStatus::Ok)continue;
                for(const auto& Hash:Entry.ShaderMapHashes)
                {
                    bool bKnown=false;
                    Requested.Add(Hash,&bKnown);
                    if(!bKnown)Pending.Add(Hash);
                }
            }
        }
        UE_LOG(LogICCore,Log,TEXT("ShaderWarmup packages=%d pending=%d"),Packages.Num(),Pending.Num());
        if(!bRunning && !Pending.IsEmpty())
            Timer=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this,&FICShaderWarmup::Tick));
    }
    bool Tick(float)
    {
        // 한 프레임에 32건까지, 요청 발행 시간이 1ms에 도달하면 다음 프레임으로 넘깁니다.
        const double End=FPlatformTime::Seconds()+.001;
        for(int32 I=0; I<32 && Pending.Num() && FPlatformTime::Seconds()<End; ++I)
        {
            auto Resource=FShaderCodeLibrary::LoadResource(Pending.Pop(EAllowShrinking::No),nullptr);
            if (Resource)
            {
                // 일반 셰이더 맵처럼 초기화해야 미사용 리소스도 종료 시 ReleaseRHI를 거친다.
                BeginInitResource(Resource.GetReference());
                Loaded.Add(MoveTemp(Resource));
            }
        }
        if(Pending.Num())return true;
        UE_LOG(LogICCore,Log,TEXT("ShaderWarmup requested=%d"),Loaded.Num());
        return false;
    }
    void Stop()
    {
        FTSTicker::GetCoreTicker().RemoveTicker(Timer);
        Timer.Reset();
        Requested.Reset();
        Pending.Reset();
        Loaded.Reset();
    }
};
#endif


class FICGameModule final : public FDefaultGameModuleImpl
{
    FDelegateHandle FogHandle, CookHandle;
#if !WITH_EDITOR
    FICShaderWarmup Warmup;
    FDelegateHandle TitleHandle, ExitHandle;
#endif
public:
    virtual void StartupModule() override
    {
        IC_TRACE_FUNCTION();
        FDefaultGameModuleImpl::StartupModule();
        FogHandle = FWorldDelegates::OnWorldInitializedActors.AddStatic(&ConfigureOpenWorld);
#if WITH_EDITOR
        CookHandle = FGameDelegates::Get().GetModifyCookDelegate().AddStatic(&IncludeRuntimeAssets);
#else
        // 패키지에서만 가려진 인스턴스를 제외합니다. 거리와 디테일, 해상도는 변경하지 않습니다.
        if (FPlatformProperties::RequiresCookedData() && !IsRunningDedicatedServer())
        {
            TitleHandle=FWorldDelegates::OnWorldInitializedActors.AddRaw(&Warmup,&FICShaderWarmup::Start);
            ExitHandle=FCoreDelegates::OnEnginePreExit.AddRaw(&Warmup,&FICShaderWarmup::Stop);
            if (auto* Culling = IConsoleManager::Get().FindConsoleVariable(TEXT("r.InstanceCulling.OcclusionCull")))
            {
                Culling->Set(1, ECVF_SetByProjectSetting);
                UE_LOG(LogICCore, Log, TEXT("Packaged instance occlusion = %d"), Culling->GetInt());
            }
        }
#endif
        UE_LOG(LogICCore, Log, TEXT("[Module.Start] IsekaiClass 모듈 시작. 기능별 로그는 LogIC 카테고리로 확인하세요."));
    }
    virtual void ShutdownModule() override
    {
        IC_TRACE_FUNCTION();
        UE_LOG(LogICCore, Log, TEXT("[Module.Stop] IsekaiClass 모듈 종료"));
        FWorldDelegates::OnWorldInitializedActors.Remove(FogHandle);
#if WITH_EDITOR
        FGameDelegates::Get().GetModifyCookDelegate().Remove(CookHandle);
#else
        FWorldDelegates::OnWorldInitializedActors.Remove(TitleHandle);
        FCoreDelegates::OnEnginePreExit.Remove(ExitHandle);
        Warmup.Stop();
#endif
        FDefaultGameModuleImpl::ShutdownModule();
    }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FICGameModule, IsekaiClass, "IsekaiClass");
