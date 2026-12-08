#include "Combat/GAS/Cues/ICCombatCueNotify.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Combat/VFX/ICCombatVFX.h"
#include "Audio/ICBGMSubsystem.h"
#include "NiagaraComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"

bool UICCombatCueNotify::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
    const auto* Payload = Cast<UICCombatCuePayload>(Parameters.SourceObject.Get());
    // Gameplay cues may be dispatched after their source world begins unloading.
    // Do not create visual components in a world whose actors are being torn down.
    if (!Payload || !IsValid(MyTarget) || MyTarget->IsActorBeingDestroyed()) return false;
    const UWorld* CueWorld=MyTarget->GetWorld();
    if (!IsValid(CueWorld) || CueWorld->bIsTearingDown || CueWorld->IsCleanedUp() || !UICBGMSubsystem::CanPlayEffects(CueWorld)) return false;
    const FVector Location = Parameters.Location.IsNearlyZero() ? MyTarget->GetActorLocation() : FVector(Parameters.Location);
    const auto& ChosenVisual = Payload->bImpact ? Payload->Presentation.ImpactVFX : Payload->Presentation.CastVFX;
    const auto& ChosenSound = Payload->bImpact ? Payload->Presentation.ImpactSound : Payload->Presentation.CastSound;
    const auto Visual = ChosenVisual.IsNull() && !Payload->Presentation.bSuppressDefaultVFX ? DefaultVFX : ChosenVisual;
    const auto& Sound = ChosenSound.IsNull() ? DefaultSound : ChosenSound;
    if(const auto* Config=ICCombatVFX::Resolve(Payload->Presentation))
    {
        auto* Follow=Payload->bImpact&&Config->bImpactFollowsTarget?MyTarget->GetRootComponent():nullptr;
        FVector VisualLocation=Location;
        if (Payload->bImpact && Config->bImpactAtFeet)
        {
            VisualLocation=MyTarget->GetActorLocation();
            if (const auto* Character=Cast<ACharacter>(MyTarget))
            {
                if (const auto* Capsule=Character->GetCapsuleComponent())
                    VisualLocation.Z-=Capsule->GetScaledCapsuleHalfHeight();
            }
        }
        FRotator VisualRotation=MyTarget->GetActorRotation();
        float CompactScale=1.f;
        if (Payload->bImpact && Config->bCompactNearbyImpact)
        {
            if (const auto* Source=Parameters.Instigator.Get(); Source && Source!=MyTarget)
            {
                const FVector Separation=VisualLocation-Source->GetActorLocation();
                CompactScale=FMath::GetMappedRangeValueClamped(FVector2D(65.,300.),FVector2D(.60,1.),Separation.Size2D());
                if (!Separation.IsNearlyZero()) VisualRotation=FRotator(0,Separation.Rotation().Yaw,0);
            }
        }
        const FTransform Transform(VisualRotation,VisualLocation);
        const auto Spawn=[&](const FICNiagaraEffect& Authored)
        {
            FICNiagaraEffect Layer=Authored;
            Layer.Scale*=CompactScale;
            ICCombatVFX::Spawn(MyTarget->GetWorld(),Transform,Layer,.5f,Follow);
        };
        Spawn(Payload->bImpact?Config->Impact:Config->Cast);
        const auto& Layers=Payload->bImpact?Config->ImpactLayers:Config->CastLayers;
        for(const auto& Layer:Layers)Spawn(Layer);
    }
    else if (auto* System = Visual.LoadSynchronous())
    {
        auto* Component=UNiagaraFunctionLibrary::SpawnSystemAtLocation(MyTarget,System,Location);
        if (Component && Payload->Presentation.MaxVFXLifetimeSeconds>0)
        {
            TWeakObjectPtr<UNiagaraComponent> WeakComponent=Component;
            FTimerHandle Handle;
            MyTarget->GetWorld()->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateLambda([WeakComponent]()
            {
                // DeactivateImmediate may auto-destroy and invalidate a weak pointer.
                // Destroy once using a single validated lookup instead.
                if (UNiagaraComponent* LiveComponent=WeakComponent.Get()) LiveComponent->DestroyComponent();
            }),Payload->Presentation.MaxVFXLifetimeSeconds,false);
        }
    }
    if (auto* Audio = Sound.LoadSynchronous()) UGameplayStatics::PlaySoundAtLocation(MyTarget, Audio, Location);
    return true;
}
