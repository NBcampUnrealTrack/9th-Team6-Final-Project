// 스킬 애니메이션의 지정 프레임에서 보여 줄 연출을 요청합니다.
// 애니메이션 알림은 제작자가 타임라인에 찍어 두는 표시로, 효과가 재생되는 시점을 알려 줍니다.

#include "Combat/VFX/ICAnimNotifySkillPresentation.h"
#include "Combat/VFX/ICCombatVFX.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Audio/ICBGMSubsystem.h"
#include "Character/Base/ICCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Combat/VFX/ICCombatAssetCache.h"

FString UICAnimNotifySkillPresentation::GetNotifyName_Implementation() const
{
    return Beat.Label.ToString();
}

void UICAnimNotifySkillPresentation::Notify(USkeletalMeshComponent* Mesh, UAnimSequenceBase*,
    const FAnimNotifyEventReference&)
{
    if (!Mesh || !Mesh->GetWorld()) return;
    const auto* Actor = Mesh->GetOwner();
    const bool bPreview = Mesh->GetWorld()->WorldType == EWorldType::EditorPreview
        || (Actor && Actor->ActorHasTag(TEXT("IC.SkillPresentationPreview")));
    if (!bPreview && (!Beat.bPlayDuringGameplay || Mesh->GetNetMode() == NM_DedicatedServer)) return;

    if (!bPreview && Mesh->GetWorld()->IsGameWorld())
    {
        TArray<FSoftObjectPath> Missing;
        for (const auto& Effect : Beat.Effects)
            if (Effect.bEnabled && !Effect.System.IsNull() && !Effect.System.IsValid())
                Missing.AddUnique(Effect.System.ToSoftObjectPath());
        if (Beat.PathLifetimeSeconds>0 && !Beat.PathEffectBlueprint.IsNull() && !Beat.PathEffectBlueprint.IsValid())
            Missing.AddUnique(Beat.PathEffectBlueprint.ToSoftObjectPath());
        if (!Beat.Sound.IsNull() && !Beat.Sound.IsValid()) Missing.AddUnique(Beat.Sound.ToSoftObjectPath());
        if (!Missing.IsEmpty())
        {
            TWeakObjectPtr<USkeletalMeshComponent> WeakMesh(Mesh);
            TWeakObjectPtr<UICAnimNotifySkillPresentation> WeakNotify(this);
            UICCombatAssetCache::Request(Mesh->GetWorld(), MoveTemp(Missing), [WeakNotify, WeakMesh]()
            {
                if (WeakNotify.IsValid() && WeakMesh.IsValid() && WeakMesh->IsRegistered())
                    WeakNotify->PlayLoadedBeat(WeakMesh.Get(), false);
            });
            return;
        }
    }
    PlayLoadedBeat(Mesh, bPreview);
}

void UICAnimNotifySkillPresentation::PlayLoadedBeat(USkeletalMeshComponent* Mesh, bool bPreview)
{
    if (!Mesh || !Mesh->GetWorld() || Mesh->GetWorld()->bIsTearingDown) return;
    const auto* Actor = Mesh->GetOwner();
    const FTransform Basis = Mesh->DoesSocketExist(Beat.Socket) ? Mesh->GetSocketTransform(Beat.Socket)
        : Mesh->GetComponentTransform();
    const FRotator Facing(0, Actor ? Actor->GetActorRotation().Yaw
        : Mesh->GetComponentRotation().Yaw, 0);
    const FVector Position = Basis.GetLocation() + Facing.RotateVector(Beat.Offset);
    FVector Direction = Facing.Vector();
    float Distance = Beat.TravelDistance;
    float TravelSeconds = Beat.TravelSeconds;
    if (auto* PathClass = bPreview ? Beat.PathEffectBlueprint.LoadSynchronous() : Beat.PathEffectBlueprint.Get(); PathClass && Beat.PathLifetimeSeconds > 0.f)
    {
        UWorld* World = Mesh->GetWorld();
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const TArray<float> YawOffsets = Beat.PathYawOffsets.IsEmpty() ? TArray<float>{0.f} : Beat.PathYawOffsets;
        for (const float YawOffset : YawOffsets)
        if (AActor* Path = World->SpawnActor<AActor>(PathClass, Position, Facing + FRotator(0, YawOffset, 0), Params))
        {
            Path->SetLifeSpan(Beat.PathLifetimeSeconds);
            TWeakObjectPtr<AActor> WeakPath(Path);
            TWeakObjectPtr<USkeletalMeshComponent> WeakMesh(Mesh);
            const FName Socket = Beat.Socket;
            const FVector Offset = Beat.Offset;
            const float Maximum = FMath::Max(1.f, Beat.PathMaximumDistance);
            const FVector Aim = (Facing + FRotator(0, YawOffset, 0)).Vector();
            FVector End = Actor ? Actor->GetActorLocation()+Aim*Maximum : Position+Aim*Maximum;
            if (const auto* Caster=Cast<AICCharacterBase>(Actor))
                if (const auto* ASC=Caster->GetICAbilitySystem())
                    if (const auto* Target=ASC->GetActionTarget(); Target && Caster->IsHostileTo(Target))
                        End.Z=Target->GetActorLocation().Z;
            const auto Handle = MakeShared<FTimerHandle>();
            const TWeakObjectPtr<UWorld> WeakWorld(World);
            auto UpdatePath = [WeakPath, WeakMesh, WeakWorld, Handle, Socket, Offset, End]()
            {
                UWorld* LiveWorld=WeakWorld.Get();
                AActor* LivePath=WeakPath.Get();
                USkeletalMeshComponent* LiveMesh=WeakMesh.Get();
                if (!LiveWorld) return;
                if (!LivePath || !LiveMesh || !LiveMesh->GetOwner())
                {
                    LiveWorld->GetTimerManager().ClearTimer(*Handle);
                    return;
                }
                AActor* Owner=LiveMesh->GetOwner();
                const FRotator Direction(0,Owner->GetActorRotation().Yaw,0);
                const FVector Start=(LiveMesh->DoesSocketExist(Socket)?LiveMesh->GetSocketLocation(Socket):LiveMesh->GetComponentLocation())+Direction.RotateVector(Offset);
                if (auto* Spline=LivePath->FindComponentByClass<USplineComponent>())
                {
                    const int32 Count=Spline->GetNumberOfSplinePoints();
                    for (int32 Index=0; Index<Count; ++Index)
                    {
                        const float Alpha=Count>1?float(Index)/float(Count-1):0.f;
                        Spline->SetLocationAtSplinePoint(Index,FMath::Lerp(Start,End,Alpha),ESplineCoordinateSpace::World,false);
                    }
                    Spline->UpdateSpline();
                }
            };
            UpdatePath();
            TArray<UNiagaraComponent*> PathComponents;
            Path->GetComponents<UNiagaraComponent>(PathComponents);
            for (UNiagaraComponent* Component : PathComponents) if (Component) Component->Activate(true);
            World->GetTimerManager().SetTimer(*Handle,FTimerDelegate::CreateLambda(UpdatePath),1.f/60.f,true);
        }
    }
    if (!bPreview && Distance > 0.f && TravelSeconds > 0.f)
    {
        const auto* Caster = Cast<AICCharacterBase>(Actor);
        const auto* ASC = Caster ? Caster->GetICAbilitySystem() : nullptr;
        const auto* Target = ASC ? ASC->GetActionTarget() : nullptr;
        if (Target && Caster->IsHostileTo(Target))
        {
            const FVector Delta = Target->GetActorLocation() - Position;
            const double TargetDistance = Delta.Size();
            if (TargetDistance > 10. && TargetDistance < Distance + 90.)
            {
                Direction = Delta / TargetDistance;
                const float Shorter = FMath::Min(Distance, FMath::Max(12.f, static_cast<float>(TargetDistance - 26.)));
                TravelSeconds *= FMath::Clamp(Shorter / Distance, .32f, 1.f);
                Distance = Shorter;
            }
        }
    }
    for (const auto& Effect : Beat.Effects)
    {
        if (!Effect.bEnabled) continue;
        auto* System = bPreview ? Effect.System.LoadSynchronous() : Effect.System.Get();
        if (!System) continue;
        if (ICCombatVFX::UsesAuthoredSpline(System))
        {
            FICNiagaraEffect Path=Effect;
            Path.Offset=FVector::ZeroVector;
            Path.Rotation=FRotator::ZeroRotator;
            ICCombatVFX::Spawn(Mesh->GetWorld(), FTransform(Facing+Effect.Rotation,
                Position+Facing.RotateVector(Effect.Offset)), Path, Effect.Duration);
            continue;
        }
        // 고정 위치 런타임 연출은 이동 타이머가 없으므로 수명이 끝나면 풀에 되돌릴 수 있습니다.
        const bool bTravelingEffect = Distance > 0.f && TravelSeconds > 0.f;
        const auto Pooling = !bPreview && !bTravelingEffect ? ENCPoolMethod::ManualRelease : ENCPoolMethod::None;
        auto* FX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(Mesh, System,
            Position + Facing.RotateVector(Effect.Offset), Direction.Rotation() + Effect.Rotation,
            Effect.bUseComponentScale ? Effect.Scale : FVector::OneVector, true, false,
            Pooling, false);
        if (!FX) continue;
        FX->SetVariableLinearColor(TEXT("User.IC_Color"), Effect.Color * Effect.Intensity);
        FX->SetVariableVec3(TEXT("User.IC_Scale"), Effect.Scale);
        FX->SetVariableFloat(TEXT("User.IC_Duration"), Effect.Duration);
        FX->Activate(true);
        const TWeakObjectPtr<UNiagaraComponent> WeakFX(FX);
        if (bTravelingEffect)
        {
            TWeakObjectPtr<UWorld> World(Mesh->GetWorld());
            const auto Handle = MakeShared<FTimerHandle>();
            const FVector Start = FX->GetComponentLocation();
            const FVector End = Start + Direction * Distance;
            const double Started = World->GetTimeSeconds();
            const double TravelTime = TravelSeconds;
            World->GetTimerManager().SetTimer(*Handle, FTimerDelegate::CreateLambda(
                [World, WeakFX, Handle, Start, End, Started, TravelTime]()
                {
                    if (!World.IsValid()) return;
                    const double Alpha = FMath::Clamp((World->GetTimeSeconds() - Started) / TravelTime, 0., 1.);
                    if (auto* Live = WeakFX.Get()) Live->SetWorldLocation(FMath::Lerp(Start, End, Alpha));
                    if (!WeakFX.IsValid() || Alpha >= 1.) World->GetTimerManager().ClearTimer(*Handle);
                }), 1.f / 60.f, true);
        }
        // Several sample emitters loop, so Persona cannot rely on their auto-destroy.
        FTimerHandle Lifetime;
        Mesh->GetWorld()->GetTimerManager().SetTimer(Lifetime, FTimerDelegate::CreateLambda([WeakFX]()
        {
            if (auto* Component = WeakFX.Get())
            {
                if (Component->PoolingMethod == ENCPoolMethod::ManualRelease)
                {
                    Component->DeactivateImmediate();
                    Component->ReleaseToPool();
                }
                else Component->DestroyComponent();
            }
        }), FMath::Max(.05f, Effect.Duration), false);
    }
    if (bPreview || UICBGMSubsystem::CanPlayEffects(Mesh->GetWorld()))
        if (auto* Sound = bPreview ? Beat.Sound.LoadSynchronous() : Beat.Sound.Get())
            UGameplayStatics::PlaySoundAtLocation(Mesh, Sound, Position, Beat.Volume, Beat.Pitch);
}
