#include "Combat/VFX/ICCombatAssetCache.h"
#include "Combat/VFX/ICCombatVFX.h"
#include "Combat/VFX/ICAnimNotifySkillPresentation.h"
#include "Data/Rows/Combat/ICSkillRows.h"
#include "Animation/AnimMontage.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/World.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

#if WITH_EDITOR
void UICCombatAssetCache::PumpSystems()
{
    UWorld* World = GetWorld();
    if (!IsValid(World) || World->bIsTearingDown || World->IsCleanedUp())
    {
        PendingSystems.Reset();
        return;
    }
    const double Now = FPlatformTime::Seconds();
    for (auto It = PendingSystems.CreateIterator(); It; ++It)
    {
        auto* System = Cast<UNiagaraSystem>(It.Key().ResolveObject());
        if (It.Value() < Now || !IsValid(System) || !System->HasOutstandingCompilationRequests())
        {
            It.RemoveCurrent();
            continue;
        }
        if (System->PollForCompilationComplete()) It.RemoveCurrent();
        break;
    }
    if (!PendingSystems.IsEmpty())
        World->GetTimerManager().SetTimerForNextTick(this, &UICCombatAssetCache::PumpSystems);
}
#endif

void UICCombatAssetCache::Request(UWorld* World, TArray<FSoftObjectPath> Paths, TFunction<void()> Ready)
{
    if (!IsValid(World) || World->bIsTearingDown || World->IsCleanedUp() || World->GetNetMode()==NM_DedicatedServer) return;
    Paths.RemoveAll([](const FSoftObjectPath& P){return !P.IsValid();});
    if (Paths.IsEmpty()) return;
    auto* Cache = World->GetSubsystem<UICCombatAssetCache>();
    if (!Cache) return;
    // 대기 중인 작업은 매니저가 관리합니다. 완료한 요청의 최근 32묶음만 유지합니다.
#if WITH_EDITOR
    if (!Ready)
    {
        Ready = [Cache, Pending=Paths]() mutable
        {
            const bool bStart = Cache->PendingSystems.IsEmpty();
            const double Deadline = FPlatformTime::Seconds()+12.;
            for (const auto& Path : Pending)
                if (Cast<UNiagaraSystem>(Path.ResolveObject())) Cache->PendingSystems.Add(Path, Deadline);
            if (bStart && !Cache->PendingSystems.IsEmpty())
                Cache->GetWorld()->GetTimerManager().SetTimerForNextTick(Cache, &UICCombatAssetCache::PumpSystems);
        };
    }
#endif
    auto Handle = UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths),
        FStreamableDelegate::CreateWeakLambda(Cache, [Cache, Done=MoveTemp(Ready)]()
        {
            UWorld* Current = Cache->GetWorld();
            if (Done && IsValid(Current) && !Current->bIsTearingDown && !Current->IsCleanedUp()) Done();
        }));
    if (Handle)
    {
        if (Cache->Recent.Num()>=32) Cache->Recent.RemoveAt(0,1,EAllowShrinking::No);
        Cache->Recent.Add(MoveTemp(Handle));
    }
}

void UICCombatAssetCache::Prepare(UWorld* World, const FICCombatPresentation& Presentation, UAnimMontage* Montage)
{
    if (!World || !World->IsGameWorld()) return;
    TArray<FSoftObjectPath> Paths;
    const auto Add = [&Paths](const auto& Asset)
    {
        if (!Asset.IsNull() && !Asset.IsValid()) Paths.AddUnique(Asset.ToSoftObjectPath());
    };
    Add(Presentation.CastVFX); Add(Presentation.ImpactVFX);
    Add(Presentation.CastSound); Add(Presentation.ImpactSound);
    if (const auto* V = ICCombatVFX::Resolve(Presentation))
    {
        for (const auto* Layer : {&V->Slash,&V->Range,&V->Projectile,&V->Trail,&V->Cast,&V->Impact})
            if (Layer->bEnabled) Add(Layer->System);
        for (const auto& Layer : V->CastLayers) if (Layer.bEnabled) Add(Layer.System);
        for (const auto& Layer : V->ImpactLayers) if (Layer.bEnabled) Add(Layer.System);
    }
    if (Montage) for (const auto& Event : Montage->Notifies)
        if (const auto* N = Cast<UICAnimNotifySkillPresentation>(Event.Notify.Get()); N && N->Beat.bPlayDuringGameplay)
        {
            for (const auto& Layer : N->Beat.Effects) if (Layer.bEnabled) Add(Layer.System);
            Add(N->Beat.Sound); Add(N->Beat.PathEffectBlueprint);
        }
    if (!Paths.IsEmpty()) Request(World, MoveTemp(Paths));
}

void UICCombatAssetCache::PrepareSkill(UWorld* World, const FICSkillRow& Skill)
{
    if (!World || !World->IsGameWorld() || World->GetNetMode()==NM_DedicatedServer) return;
    Prepare(World, Skill.Presentation, Skill.Montage.Get());
    // 타격 행에서 스킬의 기본 이펙트를 덮어쓸 수 있으므로 두 종류를 모두 준비합니다.
    if (auto* GI = World->GetGameInstance())
        if (auto* Definitions = GI->GetSubsystem<UICDefinitionSubsystem>())
        {
            FICDefinitionResult Result;
            for (const auto& Hit : Skill.Hits)
                if (!Hit.EffectID.IsNone())
                    if (const auto* Row = Definitions->Find<FICSkillEffectRow>(Hit.EffectID, Result))
                        Prepare(World, Row->Presentation, nullptr);
        }
    if (!Skill.Montage.IsNull() && !Skill.Montage.IsValid())
    {
        Request(World, {Skill.Montage.ToSoftObjectPath()}, [World, Montage=Skill.Montage]()
        {
            if (Montage.IsValid()) Prepare(World, FICCombatPresentation{}, Montage.Get());
        });
    }
}
