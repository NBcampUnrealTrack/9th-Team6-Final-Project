#include "Life/Production/ICPlayerLifeComponent.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Core/Controller/ICPlayerController.h"
#include "Character/Animation/ICCharacterAnimationProfile.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/Actors/ICWeaponActor.h"
#include "Data/Rows/Life/ICProductionRow.h"
#include "UI/Life/ICLifeWidgets.h"
#include "Life/World/ICPlayerHomeActors.h"
#include "Life/World/ICFishingLine.h"
#include "Life/World/ICFishingWaterArea.h"
#include "Life/World/ICLifeActor.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NPC/LifeObject/ICLifeObjectSubsystem.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Engine/World.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/DataTable.h"

UICPlayerLifeComponent::UICPlayerLifeComponent()
{
    PrimaryComponentTick.bCanEverTick=true;PrimaryComponentTick.bStartWithTickEnabled=false;
    FishingLineClass=TSoftClassPtr<AICFishingLine>(FSoftObjectPath(TEXT("/Game/IsekaiClass/Life/Fishing/Blueprints/FishingPole/BP_IC_FishingLine.BP_IC_FishingLine_C")));
    SleepPresentationTable=TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_SleepPresentation.DT_IC_SleepPresentation")));
}
AICLifeActor* UICPlayerLifeComponent::ResolveFishingCast(FVector& Landing) const
{
    Landing=FVector::ZeroVector;
    const auto* Player=Cast<AICPlayerCharacter>(GetOwner());if(!Player||!GetWorld()||!Player->Camera)return nullptr;
    const FVector Origin=Player->Camera->GetComponentLocation(),Direction=Player->Camera->GetForwardVector();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FishingCast),false);Query.AddIgnoredActor(Player);
    // The visible water plane defines the zone; its old small interaction cube is irrelevant to casting.
    for(TActorIterator<AICLifeActor> It(GetWorld());It;++It)if(It->LifeType==EICDefinitionType::FishingPoint)Query.AddIgnoredActor(*It);
    AICLifeActor* Best=nullptr;double BestDistance=MAX_dbl;
    for(TActorIterator<AICLifeActor> It(GetWorld());It;++It)
    {
        if(It->LifeType!=EICDefinitionType::FishingPoint)continue;
        const auto* Area = Cast<AICFishingWaterArea>(*It);
        if (Area && !Area->HasCatchTable()) continue;
        FVector Point;if(!It->ResolveFishingLanding(Origin,Direction,Point))continue;
        FHitResult Hit;
        if(GetWorld()->LineTraceSingleByChannel(Hit,Origin,Point,ECC_Visibility,Query))
        {
            // A shallow cast can hit the real water well before the authored plane.
            // Accept only an upward-facing surface within the zone's water-height tolerance.
            if(Hit.ImpactNormal.Z<.5f||!It->ContainsFishingLanding(Hit.ImpactPoint))continue;
            Point=Hit.ImpactPoint;
        }
        const double Distance = FVector::Distance(Origin, Point);
        const auto* BestArea = Cast<AICFishingWaterArea>(Best);
        if (FMath::IsNearlyEqual(Distance, BestDistance, 20.0))
        {
            const int32 Priority = Area ? Area->WaterPriority : -1;
            const int32 BestPriority = BestArea ? BestArea->WaterPriority : -1;
            if (Priority < BestPriority || (Priority == BestPriority && Distance >= BestDistance)) continue;
        }
        else if (Distance >= BestDistance) continue;
        if(FVector::DistSquared(Player->GetActorLocation(),Point)>FMath::Square(FishingCastRangeCm))continue;
        Best=*It;BestDistance=Distance;Landing=Point;
    }
    return Best;
}
bool UICPlayerLifeComponent::AttachFishingLine(AICLifeActor* Zone,const FVector& Landing)
{
    auto* Rod=Cast<AICWeaponActor>(Tool);if(!bWorking||!Rod||!IsValid(Zone)||!Zone->ContainsFishingLanding(Landing))return false;
    auto* Type=FishingLineClass.LoadSynchronous();
    FActorSpawnParameters Params;Params.Owner=GetOwner();Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    FishingLine=GetWorld()->SpawnActor<AICFishingLine>(Type?Type:AICFishingLine::StaticClass(),FTransform::Identity,Params);
    if(!FishingLine)return false;
    const int32 StartSection=WorkMontage?WorkMontage->GetSectionIndex(TEXT("Start")):INDEX_NONE;
    const double ReleaseDelay=StartSection!=INDEX_NONE
        ? WorkMontage->GetSectionLength(StartSection)*.565/FMath::Max(.01f, WorkMontage->RateScale)
        : .8;
    FishingLine->InitializeLine(Rod,Zone,Landing,ReleaseDelay);
    return FishingLine->HasValidLanding();
}

bool UICPlayerLifeComponent::HasWorkHandGrip(bool bLeft) const
{
    return (bWorking || bFishingRodEquipped) && IsValid(Tool) && (WorkActivity==EICLifeActivity::Woodcutting || WorkActivity==EICLifeActivity::Mining
        || (WorkActivity==EICLifeActivity::Fishing && (!bLeft || (FishingLine && FishingLine->IsReeling()))));
}

float UICPlayerLifeComponent::BeginFishingReel(const FICFishRow* Fish)
{
    auto* Player=Cast<AICPlayerCharacter>(GetOwner());
    if (!Player || !IsValid(FishingLine) || !FishingLine->HasLanded()) return 0.f;
    constexpr float Duration=1.7f;
    const auto* Profile=Player->GetAnimationProfile();
    if (auto* Anim=Player->GetMesh()->GetAnimInstance(); Anim && Profile && Profile->FishingReel)
    {
        if (WorkMontage) Anim->Montage_Stop(.09f,WorkMontage);
        WorkMontage=Profile->FishingReel;
        const float Rate=WorkMontage->GetPlayLength()/Duration/FMath::Max(.01f,WorkMontage->RateScale);
        Anim->Montage_Play(WorkMontage,Rate);
    }
    FishingLine->BeginReeling(Fish);
    return Duration;
}

void UICPlayerLifeComponent::RefreshHeldTool(const AICPlayerCharacter& Player)
{
    if (!HasWorkHandGrip(false)) return;
    const auto* Mesh=Player.GetMesh();
    const FTransform Hand=Mesh->GetSocketTransform(TEXT("weapon_r"));
    const FVector Forward=Player.GetActorForwardVector();
    FQuat Orientation;
    if (WorkActivity==EICLifeActivity::Mining || FishingDrawRemaining>0.f)
    {
        // The tool follows the animated wrist during the pick swing / rod draw.
        Orientation=Hand.GetRotation();
    }
    else if (WorkActivity==EICLifeActivity::Woodcutting)
    {
        const FVector SocketAxis=Hand.GetUnitAxis(EAxis::Z);
        const FVector OtherHand=Mesh->GetSocketLocation(TEXT("weapon_l"))-Hand.GetLocation();
        const FVector BetweenHands=OtherHand.GetSafeNormal();
        const double Alignment=FVector::DotProduct(BetweenHands,SocketAxis);
        const FVector Shaft=BetweenHands*FMath::Sign(Alignment);
        // Keep the swing stable as the guiding hand slides in toward the grip.
        const double GuideWeight=FMath::SmoothStep(5.,22.,OtherHand.Length())
            * FMath::SmoothStep(.1,.6,FMath::Abs(Alignment));
        const FVector Axis=FMath::Lerp(SocketAxis,Shaft,GuideWeight);
        Orientation=FRotationMatrix::MakeFromZX(Axis,-Forward).ToQuat();
    }
    else
    {
        const double Windup=FishingLine?FishingLine->GetWindupProgress():0.;
        double Pitch=Windup<.86
            ? FMath::Lerp(14.,110.,FMath::SmoothStep(.43,.86,Windup))
            : FMath::Lerp(110.,14.,FMath::SmoothStep(.86,1.,Windup));
        if (FishingLine && FishingLine->IsReeling())
        {
            const double Pull=FishingLine->GetReelProgress();
            Pitch=FMath::Lerp(14.,101.,FMath::SmoothStep(0.,.32,Pull))
                - FMath::Lerp(0.,45.,FMath::SmoothStep(.38,.92,Pull));
        }
        const double Angle=FMath::DegreesToRadians(Pitch);
        const FVector Axis=Forward*FMath::Cos(Angle)+FVector::UpVector*FMath::Sin(Angle);
        const FVector ReelUp=FVector::UpVector*FMath::Cos(Angle)-Forward*FMath::Sin(Angle);
        Orientation=FRotationMatrix::MakeFromZX(Axis,ReelUp).ToQuat();
    }
    Tool->SetActorLocationAndRotation(Hand.GetLocation(),Orientation);
}

bool UICPlayerLifeComponent::BeginWork(EICLifeActivity Activity,const FICProductionRow* Production,AActor* Focus,UAnimMontage* SpecificMontage)
{
    auto* Player=Cast<AICPlayerCharacter>(GetOwner());if(!Player||bWorking||bSleeping||IsSeated())return false;
    if(Activity==EICLifeActivity::Fishing && !IsFishingRodReady())return false;
    if(Activity!=EICLifeActivity::Fishing && bFishingRodEquipped)EndWork();
    if(auto* ASC=Player->GetICAbilitySystem())ASC->CancelAction();
    Player->CancelWeaponTransition();Player->GetCharacterMovement()->StopMovementImmediately();
    if(Focus){const FVector Direction=(Focus->GetActorLocation()-Player->GetActorLocation()).GetSafeNormal2D();if(!Direction.IsNearlyZero())Player->SetActorRotation(Direction.Rotation());}
    WorkActivity=Activity;
    bWorking=true;SetComponentTickEnabled(true);
    AddTickPrerequisiteComponent(Player->GetMesh());
    const auto* Profile=Player->GetAnimationProfile();
    WorkMontage=SpecificMontage;
    if(!WorkMontage&&Profile)WorkMontage=Profile->LifeActions.FindRef(Activity);
    if(!WorkMontage&&Production)WorkMontage=Production->WorkMontage.LoadSynchronous();
    if(auto* Anim=Player->GetMesh()->GetAnimInstance();Anim&&WorkMontage)Anim->Montage_Play(WorkMontage);
    if(!Tool && !SpawnWorkTool(Activity,Production)){EndWork();return false;}
    if(Tool)Tool->SetActorHiddenInGame(false);
    if(Player->EquippedWeaponActor)Player->EquippedWeaponActor->SetActorHiddenInGame(true);
    return true;
}
bool UICPlayerLifeComponent::SpawnWorkTool(EICLifeActivity Activity,const FICProductionRow* Production)
{
    auto* Player=Cast<AICPlayerCharacter>(GetOwner());if(!Player)return false;
    UClass* Type=Production?Production->WorkToolClass.LoadSynchronous():nullptr;
    const TCHAR* Fallback=Activity==EICLifeActivity::Mining?TEXT("/Game/IsekaiClass/Life/Mining/Blueprints/BP_IC_Pickaxe.BP_IC_Pickaxe_C"):
        Activity==EICLifeActivity::Fishing?TEXT("/Game/IsekaiClass/Life/Fishing/Blueprints/FishingPole/BP_IC_FishingPole.BP_IC_FishingPole_C"):nullptr;
    if(!Type && Fallback)Type=LoadClass<AActor>(nullptr,Fallback);
    if(!Type)return Fallback==nullptr;
    FActorSpawnParameters Params;Params.Owner=Player;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Tool=GetWorld()->SpawnActor<AActor>(Type,Player->GetActorTransform(),Params);if(!Tool)return false;
    FName Socket=Production?Production->WorkToolSocket:NAME_None;
    if(Socket.IsNone() || !Player->GetMesh()->DoesSocketExist(Socket))Socket=TEXT("weapon_r");
    Tool->SetActorEnableCollision(false);Tool->SetActorHiddenInGame(false);
    Tool->AttachToComponent(Player->GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,Socket);
    Tool->SetActorRelativeTransform(Production?Production->WorkToolTransform:FTransform::Identity);
    RefreshHeldTool(*Player);return true;
}
bool UICPlayerLifeComponent::ToggleFishingRod()
{
    auto* Player=Cast<AICPlayerCharacter>(GetOwner());auto* PC=Player?Cast<AICPlayerController>(Player->GetController()):nullptr;
    if(!PC || !PC->CanHandleGameplayInput() || bWorking || bSleeping || IsSeated())return false;
    if(bFishingRodEquipped){EndWork();return true;}
    auto* ASC=Player->GetICAbilitySystem();
    if(!ASC || !ASC->CanAcceptInteractionInput() || ASC->HasRecentCombat() || PC->bInCombat
        || PC->bInDialogue || PC->bInEvent || Player->IsSwitchingWeapon())return false;
    const auto* Profile=Player->GetAnimationProfile();auto* Anim=Player->GetMesh()->GetAnimInstance();
    if(!Profile || !Profile->FishingDraw || !Anim)return false;
    ASC->CancelAction();Player->CancelWeaponTransition();Player->GetCharacterMovement()->StopMovementImmediately();
    WorkActivity=EICLifeActivity::Fishing;bFishingRodEquipped=true;
    if(!SpawnWorkTool(WorkActivity,nullptr)){bFishingRodEquipped=false;return false;}
    WorkMontage=Profile->FishingDraw;
    if(Anim->Montage_Play(WorkMontage)<=0.f){EndWork();return false;}
    FishingDrawDuration=WorkMontage->GetPlayLength()/FMath::Max(.01f,WorkMontage->RateScale);
    FishingDrawRemaining=FishingDrawDuration;Tool->SetActorHiddenInGame(true);
    AddTickPrerequisiteComponent(Player->GetMesh());SetComponentTickEnabled(true);
    if(Player->EquippedWeaponActor)Player->EquippedWeaponActor->SetActorHiddenInGame(true);
    return true;
}
void UICPlayerLifeComponent::EndWork(bool bKeepFishingRod)
{
    auto* Player=Cast<AICPlayerCharacter>(GetOwner());
    const bool KeepRod=bKeepFishingRod && bFishingRodEquipped && IsValid(Tool) && WorkActivity==EICLifeActivity::Fishing;
    if (Player && !KeepRod) RemoveTickPrerequisiteComponent(Player->GetMesh());
    if(Player&&WorkMontage)if(auto* Anim=Player->GetMesh()->GetAnimInstance())Anim->Montage_Stop(.15f,WorkMontage);
    WorkMontage=nullptr;if(Tool && !KeepRod)Tool->Destroy();if(!KeepRod)Tool=nullptr;bWorking=false;
    bFishingRodEquipped=KeepRod;FishingDrawRemaining=0.f;
    if(KeepRod)Tool->SetActorHiddenInGame(false);
    if(FishingLine)FishingLine->Destroy();FishingLine=nullptr;
    if(Fade)Fade->RemoveFromParent();Fade=nullptr;
    PendingSleepSummary.Reset();
    if(bSleeping&&Player)
    {
        if(bSleepPoseActive)SetSleepPresentation(false);
        if(auto* PC=Cast<AICPlayerController>(Player->GetController()))PC->bInEvent=false;
        Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        if(SleepingLifeBed.IsValid())if(auto* Life=UICLifeObjectSubsystem::Get(SleepingLifeBed.Get()))Life->UnlockForPlayer(*SleepingLifeBed);
    }
    SleepingLifeBed.Reset();
    bSleeping=bSleepPoseActive=false;SetComponentTickEnabled(KeepRod);
    if(SleepCamera)
    {
        if(Player)if(auto* PC=Cast<AICPlayerController>(Player->GetController()))
        {
            PC->SetViewTarget(SleepPreviousViewTarget.IsValid()?SleepPreviousViewTarget.Get():Player);
            if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        SleepCamera->Destroy();SleepCamera=nullptr;SleepPreviousViewTarget.Reset();
    }
    if(Player && !KeepRod)Player->RefreshWeaponAppearance();
}
bool UICPlayerLifeComponent::CanSleepAt(AActor* Bed) const
{
    const auto* Player = Cast<AICPlayerCharacter>(GetOwner());
    const auto* PC = Player ? Cast<AICPlayerController>(Player->GetController()) : nullptr;
    return PC && IsValid(Bed) && !bWorking && !bSleeping && !IsSeated() && PC->bCreated &&
        !PC->bDead && !PC->bInCombat && !PC->bInDialogue && !PC->bInEvent && PC->Menu.IsEmpty() &&
        FVector::DistSquared(Player->GetActorLocation(), Bed->GetActorLocation()) <= FMath::Square(350.f);
}

bool UICPlayerLifeComponent::BeginSleep(AActor* Bed)
{
    if (SleepChoiceWidget.IsValid() || !CanSleepAt(Bed)) return false;
    auto* PC = CastChecked<AICPlayerController>(CastChecked<AICPlayerCharacter>(GetOwner())->GetController());
    SleepChoiceWidget = UICSleepChoiceWidget::Open(*PC,
        [WeakThis = TWeakObjectPtr<UICPlayerLifeComponent>(this), WeakBed = TWeakObjectPtr<AActor>(Bed)](int32 Minutes)
        {
            auto* Life = WeakThis.Get();
            if (Life) Life->SleepChoiceWidget.Reset();
            if (Life && Minutes > 0 && Life->CanSleepAt(WeakBed.Get()))
                Life->StartSleep(WeakBed.Get(), Minutes);
            else if (auto* LifeBed = Cast<AICLifeObjectActor>(WeakBed.Get()))
                if (auto* Objects = UICLifeObjectSubsystem::Get(LifeBed)) Objects->UnlockForPlayer(*LifeBed);
        });
    return SleepChoiceWidget.IsValid();
}

void UICPlayerLifeComponent::StartSleep(AActor* Bed, int32 Minutes)
{
    auto* Player = CastChecked<AICPlayerCharacter>(GetOwner());
    auto* PC = CastChecked<AICPlayerController>(Player->GetController());
    SleepGameMinutes = Minutes;
    if(bFishingRodEquipped)EndWork();
    if (auto* Summary = SleepSummaryWidget.Get()) Summary->RemoveFromParent();
    SleepSummaryWidget.Reset();
    if(auto* ASC=Player->GetICAbilitySystem())ASC->CancelAction();Player->CancelWeaponTransition();
    if(auto* Anim=Player->GetMesh()->GetAnimInstance())Anim->StopAllMontages(.1f);
    WakeRotation=Player->GetActorRotation();
    BedTransform=Bed->GetActorTransform();BedTransform.SetScale3D(FVector::OneVector);
    WakePosition=BedTransform.TransformPosition(FVector(-160,0,0));
    if(const auto* PlayerBed=Cast<AICPlayerBed>(Bed))BedTransform=PlayerBed->SleepPoseOffset*BedTransform;
    if(auto* LifeBed=Cast<AICLifeObjectActor>(Bed))
    {SleepingLifeBed=LifeBed;WakePosition=LifeBed->GetActorTransform().TransformPosition(LifeBed->PlayerWakeOffset);BedTransform=LifeBed->PlayerSleepPoseOffset*BedTransform;}
    Player->GetCharacterMovement()->StopMovementImmediately();Player->GetCharacterMovement()->DisableMovement();
    PC->bInEvent=true;bSleeping=true;bSleepPoseActive=false;SleepElapsed=0;bSleepCommitted=false;SetComponentTickEnabled(true);
    SleepRules=FICSleepPresentationRow();if(auto* Table=SleepPresentationTable.LoadSynchronous())if(const auto* Row=Table->FindRow<FICSleepPresentationRow>(TEXT("Default"),TEXT("Sleep"),false))SleepRules=*Row;
    SleepPreviousViewTarget=PC->GetViewTarget();
    const FVector Focus=BedTransform.TransformPosition(SleepRules.CameraFocusOffset),Position=BedTransform.TransformPosition(SleepRules.CameraOffset);
    FActorSpawnParameters Params;Params.Owner=Player;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    SleepCamera=GetWorld()->SpawnActor<ACameraActor>(Position,(Focus-Position).Rotation(),Params);
    if(SleepCamera)
    {
        auto* Camera=SleepCamera->GetCameraComponent();Camera->SetFieldOfView(FMath::Clamp(SleepRules.FieldOfView,30.f,100.f));Camera->bConstrainAspectRatio=false;
        Camera->PostProcessSettings.bOverride_MotionBlurAmount=true;Camera->PostProcessSettings.MotionBlurAmount=0;
    }
    auto* Type=LoadClass<UICSleepFadeWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_SleepFade.WBP_IC_SleepFade_C"));
    Fade=CreateWidget<UUserWidget>(PC,Type);
    if(Fade){Fade->SetVisibility(ESlateVisibility::HitTestInvisible);Fade->SetRenderOpacity(0);Fade->AddToViewport(1000);}
}

bool UICPlayerLifeComponent::BeginSeat(AICLifeObjectActor& Seat)
{
    auto* Player = Cast<AICPlayerCharacter>(GetOwner());
    auto* Controller = Player ? Cast<AICPlayerController>(Player->GetController()) : nullptr;
    if (!Controller || !Controller->bCreated || Controller->bDead || Controller->bInCombat ||
        Controller->bInDialogue || Controller->bInEvent || !Controller->Menu.IsEmpty() ||
        bWorking || bSleeping || IsSeated() || Seat.GetSlotCount() != 1 ||
        !Player->GetCharacterMovement()->IsMovingOnGround() ||
        FVector::DistSquared(Player->GetActorLocation(), Seat.GetActorLocation()) > FMath::Square(250.f))
        return false;

    if(bFishingRodEquipped)EndWork();
    auto* Montage = Seat.ResolveSeatMontage(*Player);
    auto* Life = UICLifeObjectSubsystem::Get(&Seat);
    FTransform Slot;
    if (!Montage || !Life || !Seat.GetSlotTransform(0, Slot)) return false;
    auto* Capsule = Player->GetCapsuleComponent();
    const FVector SeatCenter = Slot.GetLocation() + FVector(0, 0, Capsule->GetScaledCapsuleHalfHeight() + 2.0);
    const FRotator Facing(0, Slot.Rotator().Yaw, 0);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(BeginSharedSeat), false, Player);
    Query.AddIgnoredActor(&Seat);
    if (GetWorld()->OverlapBlockingTestByProfile(SeatCenter, Facing.Quaternion(),
        Capsule->GetCollisionProfileName(), Capsule->GetCollisionShape(), Query)) return false;

    FText Failure;
    if (!Life->TryLockForPlayer(Seat, Player, Failure)) return false;
    if (auto* Ability = Player->GetICAbilitySystem()) Ability->CancelAction();
    Player->CancelWeaponTransition();
    if (Player->PlayAnimMontage(Montage) <= 0.f)
    {
        Life->UnlockForPlayer(Seat);
        return false;
    }

    ActiveSeat = &Seat;
    SeatMontage = Montage;
    bSeatStanding = false;
    SeatEntryPosition = Player->GetActorLocation();
    SeatStartPosition = SeatCenter;
    Player->bSprintHeld = false;
    Player->MovementIntent = FVector::ZeroVector;
    Capsule->IgnoreActorWhenMoving(&Seat, true);
    Player->GetCharacterMovement()->StopMovementImmediately();
    Player->GetCharacterMovement()->DisableMovement();
    Player->SetActorLocationAndRotation(SeatCenter, Facing, false, nullptr, ETeleportType::TeleportPhysics);
    Controller->bInEvent = true;
    SetComponentTickEnabled(true);
    return true;
}

void UICPlayerLifeComponent::RequestStandFromSeat()
{
    if (!IsSeated() || bSeatStanding) return;
    auto* Player = Cast<AICPlayerCharacter>(GetOwner());
    auto* Anim = Player ? Player->GetMesh()->GetAnimInstance() : nullptr;
    const int32 EndSection = SeatMontage->GetSectionIndex(TEXT("End"));
    if (!Anim || EndSection == INDEX_NONE)
    {
        FinishSeat(true);
        return;
    }
    SeatStandSecondsRemaining = SeatMontage->GetSectionLength(EndSection) + .35f;
    if (Anim->Montage_GetCurrentSection(SeatMontage) == TEXT("Start"))
    {
        SeatStandSecondsRemaining += SeatMontage->GetSectionLength(SeatMontage->GetSectionIndex(TEXT("Start")));
        Anim->Montage_SetNextSection(TEXT("Start"), TEXT("End"), SeatMontage);
    }
    else
        Anim->Montage_JumpToSection(TEXT("End"), SeatMontage);
    Anim->Montage_SetNextSection(TEXT("End"), NAME_None, SeatMontage);
    bSeatStanding = true;
}

void UICPlayerLifeComponent::FinishSeat(bool bUseExit)
{
    auto* Seat = ActiveSeat.Get();
    auto* Player = Cast<AICPlayerCharacter>(GetOwner());
    if (Player)
    {
        auto* Capsule = Player->GetCapsuleComponent();
        if (bUseExit && FVector::DistSquared(Player->GetActorLocation(), SeatStartPosition) < FMath::Square(60.f))
        {
            FCollisionQueryParams Query(SCENE_QUERY_STAT(LeaveSharedSeat), false, Player);
            const FVector Side = Player->GetActorRightVector() * 90.0;
            for (const FVector& Exit : { SeatStartPosition + Side, SeatStartPosition - Side, SeatEntryPosition })
            {
                if (GetWorld()->OverlapBlockingTestByProfile(Exit, FQuat::Identity,
                    Capsule->GetCollisionProfileName(), Capsule->GetCollisionShape(), Query)) continue;
                Player->SetActorLocation(Exit, false, nullptr, ETeleportType::TeleportPhysics);
                break;
            }
        }
        if (Seat) Capsule->IgnoreActorWhenMoving(Seat, false);
        if (auto* Anim = Player->GetMesh()->GetAnimInstance(); Anim && SeatMontage) Anim->Montage_Stop(.14f, SeatMontage);
        if (Player->GetCharacterMovement()->MovementMode == MOVE_None)
            Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        if (auto* Controller = Cast<AICPlayerController>(Player->GetController())) Controller->bInEvent = false;
        Player->RefreshWeaponAppearance();
    }
    if (Seat)
        if (auto* Life = UICLifeObjectSubsystem::Get(Seat)) Life->UnlockForPlayer(*Seat);
    ActiveSeat.Reset();
    SeatMontage = nullptr;
    bSeatStanding = false;
    SeatStandSecondsRemaining = 0.f;
    SetComponentTickEnabled(false);
}

FTransform UICPlayerLifeComponent::GetSleepAnchor() const
{
    return BedTransform;
}
void UICPlayerLifeComponent::SetSleepPresentation(bool bInBed)
{
    auto* Player=Cast<AICPlayerCharacter>(GetOwner());if(!Player)return;
    auto* PC=Cast<AICPlayerController>(Player->GetController());
    bSleepPoseActive=bInBed;
    // Both pose and camera cuts occur under full black, never as a visible root-position blend.
    Player->SetActorLocationAndRotation(bInBed?BedTransform.GetLocation():WakePosition,bInBed?BedTransform.Rotator():WakeRotation,false,nullptr,ETeleportType::TeleportPhysics);
    Player->UpdatePresentationTransform(0.f,bInBed?&BedTransform:nullptr);
    if(PC)
    {
        AActor* Target=bInBed&&SleepCamera?SleepCamera.Get():SleepPreviousViewTarget.IsValid()?SleepPreviousViewTarget.Get():Player;
        PC->SetViewTarget(Target);
        if(PC->PlayerCameraManager){PC->PlayerCameraManager->SetGameCameraCutThisFrame();PC->PlayerCameraManager->UpdateCamera(0);}
    }
}
void UICPlayerLifeComponent::TickComponent(float Delta,ELevelTick TickType,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,TickType,Tick);auto* Player=Cast<AICPlayerCharacter>(GetOwner());if(!Player){EndWork();return;}
    if(bFishingRodEquipped && !bWorking)
    {
        const auto* PC=Cast<AICPlayerController>(Player->GetController());const auto* ASC=Player->GetICAbilitySystem();
        if(!PC || !PC->CanHandleGameplayInput() || PC->bInCombat || PC->bInDialogue || PC->bInEvent
            || !ASC || ASC->HasRecentCombat() || Player->IsSwitchingWeapon()) {EndWork();return;}
        FishingDrawRemaining=FMath::Max(0.f,FishingDrawRemaining-Delta);
        if(Tool && FishingDrawRemaining<=FishingDrawDuration*.65f)Tool->SetActorHiddenInGame(false);
        if(FishingDrawRemaining<=0.f)WorkMontage=nullptr;
        RefreshHeldTool(*Player);
    }
    if(Player->EquippedWeaponActor)Player->EquippedWeaponActor->SetActorHiddenInGame(true);
    if (IsSeated())
    {
        const auto* Controller = Cast<AICPlayerController>(Player->GetController());
        const auto* Anim = Player->GetMesh()->GetAnimInstance();
        if (bSeatStanding) SeatStandSecondsRemaining -= FMath::Max(0.f, Delta);
        if (!Controller || !Controller->bInEvent || Controller->bDead || Controller->bInCombat ||
            !ActiveSeat.IsValid() || !Anim || !Anim->Montage_IsPlaying(SeatMontage) ||
            (bSeatStanding && SeatStandSecondsRemaining <= 0.f)) FinishSeat(true);
        return;
    }
    if(bSleeping)
    {
        auto* PC=Cast<AICPlayerController>(Player->GetController());if(!PC||PC->bDead){EndWork();return;}
        SleepElapsed+=FMath::Max(0.f,Delta);
        const float Out=FMath::Max(.1f,SleepRules.FadeOutSeconds),In=FMath::Max(.1f,SleepRules.FadeInSeconds),Black=FMath::Max(0.f,SleepRules.BlackHoldSeconds);
        const float BedAt=Out,RevealBedAt=BedAt+Black,RestAt=RevealBedAt+In;
        const float FadeBedAt=RestAt+FMath::Max(.1f,SleepRules.EnterSeconds),WakeAt=FadeBedAt+Out,RevealAwakeAt=WakeAt+Black;
        const float Opacity=SleepElapsed<BedAt?SleepElapsed/Out:SleepElapsed<RevealBedAt?1.f:SleepElapsed<RestAt?1.f-(SleepElapsed-RevealBedAt)/In:SleepElapsed<FadeBedAt?0.f:SleepElapsed<WakeAt?(SleepElapsed-FadeBedAt)/Out:SleepElapsed<RevealAwakeAt?1.f:1.f-(SleepElapsed-RevealAwakeAt)/In;
        bool bPoseCut=false;
        if(!bSleepPoseActive&&!bSleepCommitted&&SleepElapsed>=BedAt)
        {
            if(Fade)Fade->SetRenderOpacity(1.f);
            SetSleepPresentation(true);
            bPoseCut=true;
        }
        if(!bSleepCommitted&&SleepElapsed>=WakeAt)
        {
            if(Fade)Fade->SetRenderOpacity(1.f);
            bSleepCommitted=true;
            SetSleepPresentation(false);
            bPoseCut=true;
            const auto* Time = PC->GetTime();
            const auto* Ability = Player->GetICAbilitySystem();
            const double BeforeMinute = Time ? Time->GetClock().GameMinute : 0.;
            const FICCharacterState Before = Ability ? Ability->Capture() : FICCharacterState();
            if(!PC->SleepForGameMinutes(SleepGameMinutes)){EndWork();return;}
            if (Time && Ability)
            {
                const auto After = Ability->Capture();
                PendingSleepSummary = FICSleepSummary{BeforeMinute, Time->GetClock().GameMinute,
                    FMath::Max(0.f, After.HP - Before.HP), FMath::Max(0.f, After.SP - Before.SP)};
            }
        }
        if(Fade)Fade->SetRenderOpacity(bPoseCut?1.f:FMath::Clamp(Opacity,0.f,1.f));
        if(SleepElapsed>=RevealAwakeAt+In)
        {
            const auto Summary = PendingSleepSummary;
            EndWork();
            if (Summary) SleepSummaryWidget = UICSleepSummaryWidget::Show(*PC, *Summary);
            if(PC->GetWorldState())PC->GetWorldState()->FlushParticipants();
            PC->AutoSavePlayer();
        }
    }
    else if (bWorking)
    {
        if (WorkMontage && !(FishingLine && FishingLine->IsReeling()))
            if (auto* Anim=Player->GetMesh()->GetAnimInstance(); Anim && !Anim->Montage_IsPlaying(WorkMontage))
                Anim->Montage_Play(WorkMontage);
        RefreshHeldTool(*Player);
    }
}
void UICPlayerLifeComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    if (IsSeated()) FinishSeat(false);
    if (auto* Choice = SleepChoiceWidget.Get()) Choice->Close();
    if (SleepingLifeBed.IsValid())
        if (auto* Life = UICLifeObjectSubsystem::Get(SleepingLifeBed.Get())) Life->UnlockForPlayer(*SleepingLifeBed);
    if (auto* Summary = SleepSummaryWidget.Get()) Summary->RemoveFromParent();
    if(SleepCamera)SleepCamera->Destroy();SleepCamera=nullptr;if(FishingLine)FishingLine->Destroy();FishingLine=nullptr;if(Tool)Tool->Destroy();Tool=nullptr;if(Fade)Fade->RemoveFromParent();Fade=nullptr;bWorking=bSleeping=false;Super::EndPlay(Reason);
}
