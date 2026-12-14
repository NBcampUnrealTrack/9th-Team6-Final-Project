// 보스 전투를 시험하는 플레이어 캐릭터를 구현합니다.
// 테스트 맵에서 이동과 공격을 사용할 수 있도록 기본 동작을 제공합니다.

#include "BossTestPlayerCharacter.h"

#include "BossTestProjectile.h"
#include "SemiBossCharacter.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimInstance.h"
#include "CombatMotionLibrary.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ABossTestPlayerCharacter::ABossTestPlayerCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = true;
    bUseControllerRotationRoll = false;

    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = 420.0f;
    GetCharacterMovement()->JumpZVelocity = 600.0f;
    GetCharacterMovement()->AirControl = 0.25f;

    static ConstructorHelpers::FObjectFinder<USkeletalMesh> PlayerMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    if(PlayerMesh.Succeeded()) GetMesh()->SetSkeletalMesh(PlayerMesh.Object);
    GetMesh()->SetRelativeLocation(FVector(0,0,-96));
    GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
    GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);

    CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    CameraArm->SetupAttachment(RootComponent);
    CameraArm->TargetArmLength = 360.0f;
    CameraArm->bUsePawnControlRotation = true;
    CameraArm->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
    Camera->bUsePawnControlRotation = false;

    ProjectileClass = ABossTestProjectile::StaticClass();

    static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> HitAsset(TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Lgt_01.MM_HitReact_Front_Lgt_01"));
    if(HitAsset.Succeeded()) HitReactionAnimation=HitAsset.Object;
}

void ABossTestPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();
    if(UClass* Class=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/BossTest/Animation/ABP_ResearchPlayer.ABP_ResearchPlayer_C")))
        if(GetMesh()->GetAnimClass()!=Class) GetMesh()->SetAnimInstanceClass(Class);
    bUseControllerRotationYaw=false;
    GetCharacterMovement()->bUseControllerDesiredRotation=true;
    GetCharacterMovement()->RotationRate=FRotator(0,540,0);
    GetCharacterMovement()->MaxAcceleration=1500;
    GetCharacterMovement()->BrakingDecelerationWalking=1400;
    CameraArm->bEnableCameraLag=true;CameraArm->CameraLagSpeed=14;CameraArm->CameraLagMaxDistance=55;
    PreviousOverlayMaterial=GetMesh()->GetOverlayMaterial();
    if(UMaterialInterface* Overlay=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BossTest/Combat/M_BossPhaseOverlay.M_BossPhaseOverlay")))
    {
        HitOverlayMaterial=UMaterialInstanceDynamic::Create(Overlay,this);
        HitOverlayMaterial->SetVectorParameterValue(TEXT("PhaseColor"),FLinearColor(1.0f,0.04f,0.025f));
        HitOverlayMaterial->SetScalarParameterValue(TEXT("Opacity"),0.5f);
    }
}

void ABossTestPlayerCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateDash();
    if(bHitOverlayVisible && GetWorld()->GetTimeSeconds()-LastHitTime>=0.18)
    {
        GetMesh()->SetOverlayMaterial(PreviousOverlayMaterial);bHitOverlayVisible=false;
    }
}

float ABossTestPlayerCharacter::TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer)
{
    if(!FMath::IsFinite(Amount) || Amount<=0) return 0;
    const float Applied=Super::TakeDamage(Amount,Event,EventInstigator,Causer);
    if(Applied<=0) return Applied;
    LastHitTime=GetWorld()->GetTimeSeconds();LastHitDamage=Applied;TotalDamageTaken+=Applied;++ReceivedHitCount;
    const ASemiBossCharacter* Enemy=Cast<ASemiBossCharacter>(Causer);
    LastHitLabel=Enemy ? Enemy->GetCombatDisplayState().AttackName.ToString() : TEXT("Incoming damage");
    if(LastHitLabel.IsEmpty()) LastHitLabel=TEXT("Incoming damage");
    if(HitOverlayMaterial) { GetMesh()->SetOverlayMaterial(HitOverlayMaterial);bHitOverlayVisible=true; }

    // Feedback never changes damageability or collision; an active dash continues through the hit.
    if(!bDashing && HitReactionAnimation)
        UCombatMotionLibrary::PlayAction(GetMesh(),HitReactionAnimation,
            FMath::Clamp(HitReactionAnimation->GetPlayLength()/0.36f,0.75f,1.6f),0.06f,0.16f,false,TEXT("ResearchUpperBody"));
    return Applied;
}

float ABossTestPlayerCharacter::GetHitFeedbackRemaining() const
{
    return GetWorld() ? FMath::Clamp(1.0f-static_cast<float>(GetWorld()->GetTimeSeconds()-LastHitTime),0.0f,1.0f) : 0.0f;
}

void ABossTestPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    check(PlayerInputComponent);

    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ABossTestPlayerCharacter::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ABossTestPlayerCharacter::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ABossTestPlayerCharacter::Turn);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ABossTestPlayerCharacter::LookUp);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ABossTestPlayerCharacter::StartJump);
    PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &ABossTestPlayerCharacter::FireProjectile);
    PlayerInputComponent->BindAction(TEXT("Dash"), IE_Pressed, this, &ABossTestPlayerCharacter::HandleDashInput);
}

void ABossTestPlayerCharacter::MoveForward(float Value)
{
    if (bDashing || !Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Value);
}

void ABossTestPlayerCharacter::MoveRight(float Value)
{
    if (bDashing || !Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Value);
}

void ABossTestPlayerCharacter::Turn(float Value)
{
    AddControllerYawInput(Value);
}

void ABossTestPlayerCharacter::LookUp(float Value)
{
    AddControllerPitchInput(Value);
}

void ABossTestPlayerCharacter::StartJump()
{
    Jump();
}

void ABossTestPlayerCharacter::FireProjectile()
{
    if (bDashing || !GetWorld() || !IsValid(ProjectileClass)) return;

    const double Now = GetWorld()->GetTimeSeconds();
    if (Now < NextFireTime) return;
    NextFireTime = Now + FireCooldown;

    if(RangedAttackAnimation)
        UCombatMotionLibrary::PlayAction(GetMesh(),RangedAttackAnimation,1,0.07f,0.14f,false,TEXT("ResearchUpperBody"));

    const FVector AimDirection = Controller
        ? Controller->GetControlRotation().Vector()
        : GetActorForwardVector();
    const FVector SpawnLocation = GetActorLocation()
        + FVector(0.0f, 0.0f, 65.0f)
        + AimDirection * 90.0f;
    const FRotator SpawnRotation = AimDirection.Rotation();

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.Instigator = this;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    GetWorld()->SpawnActor<ABossTestProjectile>(ProjectileClass, SpawnLocation, SpawnRotation, SpawnParams);
}

bool ABossTestPlayerCharacter::StartDash()
{
    if(!GetWorld() || !Controller || Controller->IsMoveInputIgnored() || bDashing ||
        !GetCharacterMovement()->IsMovingOnGround() || GetWorld()->GetTimeSeconds()<NextDashTime) return false;
    DashDirection=GetPendingMovementInputVector().GetSafeNormal2D();
    if(DashDirection.IsNearlyZero()) DashDirection=GetLastMovementInputVector().GetSafeNormal2D();
    if(DashDirection.IsNearlyZero()) DashDirection=GetActorForwardVector().GetSafeNormal2D();
    ConsumeMovementInputVector();
    const double Now=GetWorld()->GetTimeSeconds();
    DashEndTime=Now+FMath::Max(0.05f,DashDuration);
    NextDashTime=Now+FMath::Max(DashDuration,DashCooldown);
    SavedWalkSpeed=GetCharacterMovement()->MaxWalkSpeed;
    GetCharacterMovement()->MaxWalkSpeed=DashDistance/FMath::Max(0.05f,DashDuration);
    bDashing=true;
    UCombatMotionLibrary::StopAction(GetMesh(),0.06f,TEXT("ResearchUpperBody"));
    if(DashAnimation)
        UCombatMotionLibrary::PlayAction(GetMesh(),DashAnimation,DashAnimation->GetPlayLength()/FMath::Max(0.05f,DashDuration),0.04f,0.09f);
    UpdateDash();
    return true;
}

void ABossTestPlayerCharacter::UpdateDash()
{
    if(!bDashing) return;
    if(GetWorld()->GetTimeSeconds()>=DashEndTime) { FinishDash();return; }
    const float Speed=DashDistance/FMath::Max(0.05f,DashDuration);
    const float VerticalSpeed=GetCharacterMovement()->Velocity.Z;
    GetCharacterMovement()->Velocity=DashDirection*Speed+FVector(0,0,VerticalSpeed);
    AddMovementInput(DashDirection,1.0f,true);
    // CharacterMovement retains normal capsule sweeps, gravity and all damage/collision settings.
}

void ABossTestPlayerCharacter::FinishDash()
{
    bDashing=false;
    GetCharacterMovement()->MaxWalkSpeed=SavedWalkSpeed;
    const float VerticalSpeed=GetCharacterMovement()->Velocity.Z;
    GetCharacterMovement()->Velocity=FVector(0,0,VerticalSpeed);
    ConsumeMovementInputVector();
    UCombatMotionLibrary::StopAction(GetMesh(),0.10f);
}

float ABossTestPlayerCharacter::GetDashCooldownRemaining() const
{
    return GetWorld() ? FMath::Max(0.0f,static_cast<float>(NextDashTime-GetWorld()->GetTimeSeconds())) : 0.0f;
}
