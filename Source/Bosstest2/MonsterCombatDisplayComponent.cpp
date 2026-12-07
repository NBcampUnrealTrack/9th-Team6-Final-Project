#include "MonsterCombatDisplayComponent.h"

#include "OrdinaryMonsterCharacter.h"
#include "SemiBossCharacter.h"
#include "FinalBossCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

UMonsterCombatDisplayComponent::UMonsterCombatDisplayComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UMonsterCombatDisplayComponent::BeginPlay()
{
    Super::BeginPlay();
    if (!GetOwner() || GetNetMode() == NM_DedicatedServer) return;

    StatusText = NewObject<UTextRenderComponent>(GetOwner(), NAME_None, RF_Transient);
    StatusText->SetupAttachment(GetOwner()->GetRootComponent());
    StatusText->SetMobility(EComponentMobility::Movable);
    StatusText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    StatusText->SetCanEverAffectNavigation(false);
    StatusText->SetHorizontalAlignment(EHTA_Center);
    StatusText->SetVerticalAlignment(EVRTA_TextCenter);
    StatusText->SetWorldSize(TextSize);
    StatusText->SetCastShadow(false);
    StatusText->RegisterComponent();
}

void UMonsterCombatDisplayComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (StatusText) StatusText->DestroyComponent();
    Super::EndPlay(EndPlayReason);
}

void UMonsterCombatDisplayComponent::SetDisplayState(const FMonsterCombatDisplayState& State)
{
    CurrentState = State;
}

void UMonsterCombatDisplayComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    AActor* Owner = GetOwner();
    UWorld* World = GetWorld();
    if (!Owner || !World || GetNetMode() == NM_DedicatedServer) return;

    if (const AOrdinaryMonsterCharacter* Monster = Cast<AOrdinaryMonsterCharacter>(Owner))
    {
        CurrentState = Monster->GetCombatDisplayState();
    }

    if (const ASemiBossCharacter* SemiBoss = Cast<ASemiBossCharacter>(Owner))
    {
        CurrentState = SemiBoss->GetCombatDisplayState();
    }

    FColor Color = FColor(80, 210, 255);
    FString Stage = TEXT("IDLE");
    switch (CurrentState.Stage)
    {
    case EMonsterCombatStage::Unconfigured: Stage = TEXT("NO ATTACK CONFIGURED"); Color = FColor::Silver; break;
    case EMonsterCombatStage::Windup: Stage = TEXT("WINDUP"); Color = FColor::Yellow; break;
    case EMonsterCombatStage::DamageCheck: Stage = TEXT("DAMAGE CHECK"); Color = FColor::Red; break;
    case EMonsterCombatStage::Recovery: Stage = TEXT("RECOVERY"); Color = FColor(255, 145, 40); break;
    case EMonsterCombatStage::Active: Stage = TEXT("ACTIVE"); Color = FColor::Red; break;
    case EMonsterCombatStage::PhaseTransition: Stage = TEXT("INVULNERABLE - PHASE CHANGE"); Color = CurrentState.PhaseColor.ToFColor(true); break;
    case EMonsterCombatStage::Dead: Stage = TEXT("DEAD"); Color = FColor::Silver; break;
    default: break;
    }

    if(CurrentState.bUsePhaseColor && CurrentState.Stage==EMonsterCombatStage::Idle) Color=CurrentState.PhaseColor.ToFColor(true);

    const bool bShowCountdown = bShowWindupTiming && CurrentState.Stage == EMonsterCombatStage::Windup &&
        CurrentState.WindupDurationSeconds > KINDA_SMALL_NUMBER;
    const float WindupProgress = bShowCountdown ? FMath::Clamp(1.0f - CurrentState.WindupRemainingSeconds /
        CurrentState.WindupDurationSeconds, 0.0f, 1.0f) : 0.0f;
    if (bShowCountdown)
    {
        Color = FLinearColor::LerpUsingHSV(FLinearColor(FColor::Yellow),
            FLinearColor(FColor(255, 65, 0)), WindupProgress).ToFColor(true);
    }

    const bool bHasRange = CurrentState.Stage != EMonsterCombatStage::Unconfigured &&
        CurrentState.Stage != EMonsterCombatStage::Dead && CurrentState.MaxRange > 0.0f;
    if (bShowAttackRange)
    {
        TArray<FMonsterCombatDisplayState> Telegraphs;
        if(const AFinalBossCharacter* Boss=Cast<AFinalBossCharacter>(Owner)) Telegraphs=Boss->GetAttackTelegraphs();
        else Telegraphs.Add(CurrentState);
        for(const FMonsterCombatDisplayState& DrawState:Telegraphs)
        {
            if(DrawState.MaxRange<=0 || DrawState.Stage==EMonsterCombatStage::Dead || DrawState.Stage==EMonsterCombatStage::Unconfigured) continue;
            const bool bDrawCountdown=bShowWindupTiming && DrawState.Stage==EMonsterCombatStage::Windup && DrawState.WindupDurationSeconds>KINDA_SMALL_NUMBER;
            const float DrawProgress=bDrawCountdown ? FMath::Clamp(1-DrawState.WindupRemainingSeconds/DrawState.WindupDurationSeconds,0.0f,1.0f) : 0;
            const FColor RangeColor=bDrawCountdown ? FLinearColor::LerpUsingHSV(FLinearColor(FColor::Yellow),FLinearColor(FColor(255,65,0)),DrawProgress).ToFColor(true) :
                (DrawState.Stage==EMonsterCombatStage::Active || DrawState.Stage==EMonsterCombatStage::DamageCheck) ? FColor::Red :
                DrawState.Stage==EMonsterCombatStage::Recovery ? FColor(255,145,40) : FColor(80,210,255);
        // Damage uses planar center distance, so rings deliberately use world centimeters, not actor scale.
        const FVector Location = DrawState.bUseFixedCenter ? DrawState.Center : Owner->GetActorLocation();
        FHitResult GroundHit;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(MonsterAttackRange), false, Owner);
        const bool bFoundGround = World->LineTraceSingleByChannel(GroundHit, Location,
            Location - FVector(0, 0, 3000), ECC_Visibility, Params);
        const FVector Center = (bFoundGround ? GroundHit.ImpactPoint : Location) + FVector(0, 0, 6);
        const FVector Forward=DrawState.Facing.GetSafeNormal2D();
        const float Yaw=Forward.Rotation().Yaw;
        auto Arc=[&](const FVector& Origin,float Radius,float From,float To,float Thickness=4.0f)
        {
            FVector Previous;
            for (int32 Index=0;Index<=64;++Index)
            {
                const float Angle=FMath::DegreesToRadians(Yaw+FMath::Lerp(From,To,Index/64.0f));
                const FVector Point=Origin+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*Radius;
                if (Index) DrawDebugLine(World,Previous,Point,RangeColor,false,-1,0,Thickness);
                Previous=Point;
            }
        };
        if (DrawState.Shape==EMonsterAttackDisplayShape::Lane)
        {
            const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward)*DrawState.LaneHalfWidth;
            const FVector End=Center+Forward*DrawState.MaxRange;
            DrawDebugLine(World,Center+Right,End+Right,RangeColor,false,-1,0,4);
            DrawDebugLine(World,Center-Right,End-Right,RangeColor,false,-1,0,4);
            Arc(Center,DrawState.LaneHalfWidth,90,270);
            Arc(End,DrawState.LaneHalfWidth,-90,90);
        }
        else if (DrawState.Shape==EMonsterAttackDisplayShape::Sector)
        {
            Arc(Center,DrawState.MaxRange,-DrawState.HalfAngleDegrees,DrawState.HalfAngleDegrees);
            if (DrawState.MinRange>0) Arc(Center,DrawState.MinRange,-DrawState.HalfAngleDegrees,DrawState.HalfAngleDegrees);
            for (const float Sign:{-1.0f,1.0f})
            {
                const FVector Edge=Forward.RotateAngleAxis(DrawState.HalfAngleDegrees*Sign,FVector::UpVector);
                DrawDebugLine(World,Center+Edge*DrawState.MinRange,Center+Edge*DrawState.MaxRange,RangeColor,false,-1,0,4);
            }
        }
        else
        {
            DrawDebugCircle(World,Center,DrawState.MaxRange,96,RangeColor,false,-1,0,4,FVector::ForwardVector,FVector::RightVector,false);
            if (DrawState.MinRange>0) DrawDebugCircle(World,Center,DrawState.MinRange,64,RangeColor,false,-1,0,3,FVector::ForwardVector,FVector::RightVector,false);
        }

        // Fill follows the authoritative impact clock; it never advances on a separate UI timer.
        if (bDrawCountdown && DrawProgress > 0.0f)
        {
            if (DrawState.Shape == EMonsterAttackDisplayShape::Lane)
            {
                const float Width = DrawState.LaneHalfWidth;
                const float End = -Width + (DrawState.MaxRange + 2.0f * Width) * DrawProgress;
                const FVector Right = FVector::CrossProduct(FVector::UpVector,Forward);
                auto CrossBar = [&](float Along)
                {
                    const float CapDistance = Along < 0 ? -Along : FMath::Max(0.0f,Along-DrawState.MaxRange);
                    const float HalfSpan = FMath::Sqrt(FMath::Max(0.0f,Width*Width-CapDistance*CapDistance));
                    const FVector Mid = Center + Forward*Along;
                    DrawDebugLine(World,Mid-Right*HalfSpan,Mid+Right*HalfSpan,RangeColor,false,-1,0,2);
                };
                const float Spacing = FMath::Max(40.0f,(DrawState.MaxRange+2*Width)/24.0f);
                for (float Along=-Width+Spacing;Along<End;Along+=Spacing) CrossBar(Along);
                CrossBar(End);
            }
            else
            {
                const float Inner = FMath::Max(0.0f,DrawState.MinRange);
                const float Radius = FMath::Lerp(Inner,DrawState.MaxRange,DrawProgress);
                const float HalfAngle = DrawState.Shape == EMonsterAttackDisplayShape::Sector ? DrawState.HalfAngleDegrees : 180.0f;
                const float Spacing = FMath::Max(30.0f,(DrawState.MaxRange-Inner)/18.0f);
                for (float Ring=Inner+Spacing;Ring<Radius;Ring+=Spacing) Arc(Center,Ring,-HalfAngle,HalfAngle,2);
                Arc(Center,Radius,-HalfAngle,HalfAngle,3);
            }
        }
        }
    }

    if (!StatusText) return;
    StatusText->SetVisibility(bShowAttackName || bShowCountdown);
    if (!bShowAttackName && !bShowCountdown) return;
    FString Label = Stage;
    if (bShowAttackName && CurrentState.Stage != EMonsterCombatStage::Idle && !CurrentState.AttackName.IsEmpty())
    {
        Label = CurrentState.AttackName.ToString() + TEXT("\n") + Stage;
    }
    if(bShowAttackName && !CurrentState.StatusLine.IsEmpty()) Label=CurrentState.StatusLine.ToString()+TEXT("\n")+Label;
    if (bHasRange)
    {
        Label += FString::Printf(TEXT("\nRange %.1f - %.1f m"), CurrentState.MinRange / 100.0f, CurrentState.MaxRange / 100.0f);
    }
    if (bShowCountdown)
    {
        // Round upward so the label never reads zero while the hit is still pending.
        const float Remaining = FMath::CeilToFloat(CurrentState.WindupRemainingSeconds*10.0f)/10.0f;
        const int32 Filled = FMath::Clamp(FMath::FloorToInt(WindupProgress*20),0,20);
        const FString Bar = FString::ChrN(Filled,TEXT('#')) + FString::ChrN(20-Filled,TEXT('-'));
        Label += FString::Printf(TEXT("\nIMPACT IN %.1f s\n[%s] %d%%"),Remaining,*Bar,FMath::FloorToInt(WindupProgress*100));
    }
    if (Label != LastText)
    {
        LastText = Label;
        StatusText->SetText(FText::FromString(Label));
    }
    StatusText->SetTextRenderColor(Color);
    StatusText->SetWorldSize(TextSize);
    float HeadZ = Owner->GetActorLocation().Z + 230.0f;
    if (const ACharacter* Character = Cast<ACharacter>(Owner))
    {
        HeadZ = Character->GetActorLocation().Z + Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if (Character->GetMesh()) HeadZ = FMath::Max(HeadZ, Character->GetMesh()->Bounds.GetBox().Max.Z);
    }
    const FVector TextLocation(Owner->GetActorLocation().X, Owner->GetActorLocation().Y, HeadZ + 80.0f);
    StatusText->SetWorldLocation(TextLocation);
    StatusText->SetWorldScale3D(FVector::OneVector);
    if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(World, 0))
    {
        StatusText->SetWorldRotation((Camera->GetCameraLocation() - TextLocation).Rotation());
    }
}


