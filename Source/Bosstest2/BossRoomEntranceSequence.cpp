#include "SemiBossCharacter.h"
#include "BossRoomEntranceSequence.h"

#include "Components/BoxComponent.h"
#include "Components/LightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "TimerManager.h"

ABossRoomEntranceSequence::ABossRoomEntranceSequence()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    EntranceTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("EntranceTrigger"));
    SetRootComponent(EntranceTrigger);
    EntranceTrigger->InitBoxExtent(FVector(400.f, 120.f, 250.f));
    EntranceTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    EntranceTrigger->SetCollisionObjectType(ECC_WorldDynamic);
    EntranceTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    EntranceTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    EntranceTrigger->SetGenerateOverlapEvents(true);
    EntranceTrigger->SetHiddenInGame(true);
    for (int32 Index = 1; Index <= 5; ++Index)
    {
        IgnitionOrder.Add(FName(*FString::Printf(TEXT("BossRoom.Intro.Group.%02d"), Index)));
    }
}

void ABossRoomEntranceSequence::BeginPlay()
{
    Super::BeginPlay();
    EntranceTrigger->OnComponentBeginOverlap.AddDynamic(this, &ABossRoomEntranceSequence::OnEntranceOverlap);
    CacheTargets();
    if (EncounterBoss) bEncounterWasDamageable = EncounterBoss->CanBeDamaged();
    ResetIntro();
    // Also handles a player spawned inside the trigger, after possession has completed.
    GetWorldTimerManager().SetTimer(PlayerCheckTimer, this,
        &ABossRoomEntranceSequence::CheckPlayerInside, 0.1f, true);
}

void ABossRoomEntranceSequence::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    GetWorldTimerManager().ClearTimer(PlayerCheckTimer);
    Super::EndPlay(EndPlayReason);
}

void ABossRoomEntranceSequence::CacheTargets()
{
    Groups.SetNum(IgnitionOrder.Num());
    ManagedLightCount = 0;
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        AActor* Target = *It;
        FIgnitionGroup* Group = Target->ActorHasTag(RevealTag) ? &Reveal : nullptr;
        if (!Group)
        {
            for (int32 Index = 0; Index < IgnitionOrder.Num(); ++Index)
            {
                if (Target->ActorHasTag(IgnitionOrder[Index]))
                {
                    Group = &Groups[Index];
                    break;
                }
            }
        }
        if (!Group) continue;

        TInlineComponentArray<ULightComponent*> Lights(Target);
        for (ULightComponent* Light : Lights)
        {
            FLightTarget& Entry = Group->Lights.AddDefaulted_GetRef();
            Entry.Component = Light;
            Entry.Intensity = Light->Intensity;
            Entry.bVisible = Light->IsVisible();
            ++ManagedLightCount;
        }
        if (Target->ActorHasTag(FireTag))
        {
            FFireTarget& Entry = Group->Fires.AddDefaulted_GetRef();
            Entry.Actor = Target;
            Entry.bHidden = Target->IsHidden();
        }
    }
    bIntroReady = !Groups.IsEmpty() && ManagedLightCount > 0;
    for (int32 Index = 0; Index < Groups.Num(); ++Index)
    {
        if (Groups[Index].Lights.IsEmpty() || Groups[Index].Fires.IsEmpty())
        {
            bIntroReady = false;
            UE_LOG(LogTemp, Error, TEXT("Boss room entrance: missing light/fire group %s"), *IgnitionOrder[Index].ToString());
        }
    }
}

void ABossRoomEntranceSequence::SetGroupDark(FIgnitionGroup& Group)
{
    Group.bIgnited = false;
    for (FLightTarget& Target : Group.Lights)
    {
        if (ULightComponent* Light = Target.Component.Get())
        {
            Light->SetIntensity(0.f);
            Light->SetVisibility(false);
        }
    }
    for (FFireTarget& Target : Group.Fires)
    {
        if (AActor* Fire = Target.Actor.Get())
        {
            Fire->SetActorHiddenInGame(true);
            TInlineComponentArray<UFXSystemComponent*> Effects(Fire);
            for (UFXSystemComponent* Effect : Effects) Effect->DeactivateImmediate();
        }
    }
}

void ABossRoomEntranceSequence::ResetIntro()
{
    if (!GetWorld() || !GetWorld()->IsGameWorld()) return;
    SetActorTickEnabled(false);
    bIntroStarted = false;
    bIntroFinished = false;
    IgnitedGroupCount = 0;
    SequenceElapsed = 0.f;
    PauseEncounter();
    for (FIgnitionGroup& Group : Groups) SetGroupDark(Group);
    SetGroupDark(Reveal);
}

void ABossRoomEntranceSequence::PauseEncounter()
{
    bEncounterActivated = false;
    if (!IsValid(EncounterBoss)) return;
    EncounterBoss->SetCanBeDamaged(false);
    if(auto* Boss=Cast<ASemiBossCharacter>(EncounterBoss)) Boss->RefreshGASProtection();
    if (ACharacter* Character = Cast<ACharacter>(EncounterBoss))
        Character->GetCharacterMovement()->DisableMovement();
    if (AAIController* AI = Cast<AAIController>(EncounterBoss->GetController()))
    {
        AI->StopMovement();
        if (UBrainComponent* Brain = AI->GetBrainComponent()) Brain->StopLogic(TEXT("Waiting for room entrance reveal"));
    }
}

void ABossRoomEntranceSequence::ActivateEncounter()
{
    if (bEncounterActivated || !IsValid(EncounterBoss)) return;
    EncounterBoss->SetCanBeDamaged(bEncounterWasDamageable);
    if(auto* Boss=Cast<ASemiBossCharacter>(EncounterBoss)) Boss->RefreshGASProtection();
    if (ACharacter* Character = Cast<ACharacter>(EncounterBoss))
        Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    if (!EncounterBoss->GetController()) EncounterBoss->SpawnDefaultController();
    if (AAIController* AI = Cast<AAIController>(EncounterBoss->GetController()))
    {
        if (UBrainComponent* Brain = AI->GetBrainComponent())
            if (!Brain->IsRunning()) Brain->RestartLogic();
        bEncounterActivated = true;
        EncounterBoss->Tags.Remove(TEXT("AwaitingIntroActivation"));
        UE_LOG(LogTemp, Display, TEXT("Boss room encounter activated: %s"), *EncounterBoss->GetName());
    }
    else UE_LOG(LogTemp, Error, TEXT("Boss room entrance: encounter pawn has no AI controller"));
}

bool ABossRoomEntranceSequence::StartIntro()
{
    if (!HasActorBegunPlay() || !bIntroReady || bIntroStarted) return false;
    bIntroStarted = true;
    GetWorldTimerManager().ClearTimer(PlayerCheckTimer);
    UpdateSequence();
    SetActorTickEnabled(true);
    OnSequenceStarted.Broadcast();
    return true;
}

void ABossRoomEntranceSequence::CheckPlayerInside()
{
    TArray<AActor*> Overlaps;
    EntranceTrigger->GetOverlappingActors(Overlaps, APawn::StaticClass());
    for (AActor* Actor : Overlaps)
    {
        const APawn* Pawn = Cast<APawn>(Actor);
        if (Pawn && Pawn->IsPlayerControlled())
        {
            StartIntro();
            return;
        }
    }
}

void ABossRoomEntranceSequence::OnEntranceOverlap(UPrimitiveComponent*, AActor* OtherActor,
    UPrimitiveComponent*, int32, bool, const FHitResult&)
{
    const APawn* Pawn = Cast<APawn>(OtherActor);
    if (Pawn && Pawn->IsPlayerControlled()) StartIntro();
}

void ABossRoomEntranceSequence::UpdateGroup(FIgnitionGroup& Group, float Age, float FadeDuration)
{
    if (Age < 0.f) return;
    if (!Group.bIgnited)
    {
        Group.bIgnited = true;
        for (FFireTarget& Target : Group.Fires)
        {
            if (AActor* Fire = Target.Actor.Get())
            {
                Fire->SetActorHiddenInGame(Target.bHidden);
                if (!Target.bHidden)
                {
                    TInlineComponentArray<UFXSystemComponent*> Effects(Fire);
                    for (UFXSystemComponent* Effect : Effects) Effect->Activate(true);
                }
            }
        }
    }
    const float Linear = FMath::Clamp(Age / FMath::Max(FadeDuration, 0.05f), 0.f, 1.f);
    const float Alpha = Linear * Linear * (3.f - 2.f * Linear);
    for (FLightTarget& Target : Group.Lights)
    {
        if (ULightComponent* Light = Target.Component.Get())
        {
            Light->SetVisibility(Target.bVisible);
            Light->SetIntensity(Target.Intensity * Alpha);
        }
    }
}

void ABossRoomEntranceSequence::UpdateSequence()
{
    IgnitedGroupCount = 0;
    const float Interval = FMath::Max(GroupInterval, 0.05f);
    for (int32 Index = 0; Index < Groups.Num(); ++Index)
    {
        UpdateGroup(Groups[Index], SequenceElapsed - Index * Interval, LightFadeDuration);
        if (Groups[Index].bIgnited) ++IgnitedGroupCount;
    }
    const float RevealStart = FMath::Max(0, Groups.Num() - 1) * Interval
        + FMath::Max(LightFadeDuration, 0.05f) + FMath::Max(RevealDelay, 0.f);
    UpdateGroup(Reveal, SequenceElapsed - RevealStart, RevealFadeDuration);
    if (SequenceElapsed >= RevealStart + FMath::Max(RevealFadeDuration, 0.05f))
    {
        bIntroFinished = true;
        SetActorTickEnabled(false);
        ActivateEncounter();
        OnSequenceFinished.Broadcast();
    }
}

void ABossRoomEntranceSequence::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    SequenceElapsed += DeltaSeconds;
    UpdateSequence();
}
