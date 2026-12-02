#include "Combat/VFX/ICAnimNotifySkillPresentation.h"
#include "Combat/VFX/ICCombatVFX.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Audio/ICBGMSubsystem.h"
#include "Character/Base/ICCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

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

    const FTransform Basis = Mesh->DoesSocketExist(Beat.Socket) ? Mesh->GetSocketTransform(Beat.Socket)
        : Mesh->GetComponentTransform();
    const FRotator Facing(0, Actor ? Actor->GetActorRotation().Yaw
        : Mesh->GetComponentRotation().Yaw, 0);
    const FVector Position = Basis.GetLocation() + Facing.RotateVector(Beat.Offset);
    FVector Direction = Facing.Vector();
    float Distance = Beat.TravelDistance;
    float TravelSeconds = Beat.TravelSeconds;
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
        auto* System = Effect.System.LoadSynchronous();
        if (!Effect.bEnabled || !System) continue;
        if (ICCombatVFX::UsesAuthoredSpline(System))
        {
            FICNiagaraEffect Path=Effect;
            Path.Offset=FVector::ZeroVector;
            Path.Rotation=FRotator::ZeroRotator;
            ICCombatVFX::Spawn(Mesh->GetWorld(), FTransform(Facing+Effect.Rotation,
                Position+Facing.RotateVector(Effect.Offset)), Path, Effect.Duration);
            continue;
        }
        auto* FX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(Mesh, System,
            Position + Facing.RotateVector(Effect.Offset), Direction.Rotation() + Effect.Rotation,
            Effect.bUseComponentScale ? Effect.Scale : FVector::OneVector, true, false,
            ENCPoolMethod::None, false);
        if (!FX) continue;
        FX->SetVariableLinearColor(TEXT("User.IC_Color"), Effect.Color * Effect.Intensity);
        FX->SetVariableVec3(TEXT("User.IC_Scale"), Effect.Scale);
        FX->SetVariableFloat(TEXT("User.IC_Duration"), Effect.Duration);
        FX->Activate(true);
        const TWeakObjectPtr<UNiagaraComponent> WeakFX(FX);
        if (Distance > 0.f && TravelSeconds > 0.f)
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
            if (auto* Component = WeakFX.Get()) Component->DestroyComponent();
        }), FMath::Max(.05f, Effect.Duration), false);
    }
    if (bPreview || UICBGMSubsystem::CanPlayEffects(Mesh->GetWorld()))
        if (auto* Sound = Beat.Sound.LoadSynchronous())
            UGameplayStatics::PlaySoundAtLocation(Mesh, Sound, Position, Beat.Volume, Beat.Pitch);
}
