#include "Combat/Actors/ICWeaponActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Data/Rows/Items/ICItemRows.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Character/Animation/ICCharacterAnimationProfile.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Materials/MaterialInstanceDynamic.h"

AICWeaponActor::AICWeaponActor()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    Grip = CreateDefaultSubobject<USceneComponent>(TEXT("Grip")); RootComponent = Grip;
    Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual")); Visual->SetupAttachment(Grip);
    Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle")); Muzzle->SetupAttachment(Grip);
}
void AICWeaponActor::OnConstruction(const FTransform& Transform) { Super::OnConstruction(Transform); RefreshGeometry(); }
void AICWeaponActor::Configure(const FICEquipmentRow& Definition, bool bUseBlueprintGeometry)
{
    if (auto* Mesh = Definition.WeaponMesh.LoadSynchronous()) Visual->SetStaticMesh(Mesh);
    if(Definition.bOverrideWeaponGeometry&&!bUseBlueprintGeometry){Visual->SetRelativeTransform(Definition.WeaponVisualTransform);LengthAxis=Definition.WeaponLengthAxis;}
    BowStringMaterial = nullptr;
    BowStringOffset = FVector::ZeroVector;
    ReleasedBowMontage = INDEX_NONE;
    SetActorTickEnabled(false);
    if (auto* Player = Cast<AICPlayerCharacter>(GetOwner()); Player && Definition.WeaponFamily == EICWeaponFamily::Bow)
    {
        const auto* String = BowStrings.Find(Visual->GetStaticMesh());
        if (String && String->Material)
        {
            BowStringRestCenter = String->RestCenter;
            BowStringMaterial = Visual->CreateDynamicMaterialInstance(0, String->Material);
            Visual->SetEvaluateWorldPositionOffset(true);
            Visual->SetBoundsScale(3.f);
            const FVector Axis = Visual->GetRelativeTransform().TransformVectorNoScale(LengthAxis).GetSafeNormal();
            FTransform Attachment = Definition.AttachmentTransform;
            Attachment.SetRotation((Attachment.GetRotation() * FQuat(Axis, FMath::DegreesToRadians(String->GripRollDegrees))).GetNormalized());
            // Seat the visible handle in the hand socket after applying the mesh scale and grip roll.
            const FVector HandleInGrip = Visual->GetRelativeTransform().TransformPosition(String->HandleCenter);
            Attachment.AddToTranslation(-Attachment.TransformVector(HandleInGrip));
            SetActorRelativeTransform(Attachment);
            AddTickPrerequisiteComponent(Player->GetMesh());
            SetActorTickEnabled(BowStringMaterial != nullptr);
        }
    }
    RefreshGeometry();
}

FVector AICWeaponActor::GetBowStringCenter() const
{
    return Visual->GetComponentTransform().TransformPosition(BowStringRestCenter) + BowStringOffset;
}

bool AICWeaponActor::TryGetArrowRest(FVector& OutLocation) const
{
    const auto* Calibration = BowStrings.Find(Visual->GetStaticMesh());
    if (!BowStringMaterial || !Calibration) return false;
    const FTransform& Pose = Visual->GetComponentTransform();
    // The shaft leaves the bow just above the gripping fingers.
    OutLocation = Pose.TransformPosition(Calibration->HandleCenter)
        + Pose.TransformVector(LengthAxis).GetSafeNormal() * 3.;
    return true;
}

void AICWeaponActor::ReleaseBowString()
{
    const auto* Player = Cast<AICPlayerCharacter>(GetOwner());
    auto* Anim = Player && Player->GetMesh() ? Player->GetMesh()->GetAnimInstance() : nullptr;
    auto* Montage = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
    const auto* Instance = Montage ? Anim->GetActiveInstanceForMontage(Montage) : nullptr;
    if (Instance) ReleasedBowMontage = Instance->GetInstanceID();
}

void AICWeaponActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!BowStringMaterial) return;
    auto* Player = Cast<AICPlayerCharacter>(GetOwner());
    auto* Mesh = Player ? Player->GetMesh() : nullptr;
    auto* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    auto* Montage = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
    const auto* Instance = Montage ? Anim->GetActiveInstanceForMontage(Montage) : nullptr;
    const auto* Profile = Player ? Player->GetAnimationProfile() : nullptr;
    const auto* Set = Profile ? Profile->FindSet(EICWeaponFamily::Bow) : nullptr;
    const bool Drawing = !IsHidden() && Instance && Set && Instance->GetInstanceID() != ReleasedBowMontage
        && (Montage == Set->Attack || Set->AttackCombo.Contains(Montage) || Montage == Set->Skill);
    // The wrist socket supplies the grip position. Its retargeted rotation can
    // turn the bow sideways, so orient the limbs and string about that grip.
    if (Mesh && !IsHidden())
    {
        const auto* Calibration = BowStrings.Find(Visual->GetStaticMesh());
        if (Calibration)
        {
            FVector GripPosition = Mesh->GetSocketLocation(TEXT("weapon_grip_bow"));
            const FVector Up = Player->GetActorUpVector();
            // Attack start aligns the player with the shot. Finger motion only draws the string.
            const FVector Inward = -Player->GetActorForwardVector();
            FVector GripUp = Up;
            if (Mesh->DoesSocketExist(TEXT("J_Bip_L_Middle3")) && Mesh->DoesSocketExist(TEXT("J_Bip_L_Ring3")))
            {
                // Seat the shaft inside the two curled fingers, using this frame's evaluated pose.
                const FVector Middle = (Mesh->GetSocketLocation(TEXT("J_Bip_L_Middle1")) +
                    Mesh->GetSocketLocation(TEXT("J_Bip_L_Middle2")) + Mesh->GetSocketLocation(TEXT("J_Bip_L_Middle3"))) / 3.;
                const FVector Ring = (Mesh->GetSocketLocation(TEXT("J_Bip_L_Ring1")) +
                    Mesh->GetSocketLocation(TEXT("J_Bip_L_Ring2")) + Mesh->GetSocketLocation(TEXT("J_Bip_L_Ring3"))) / 3.;
                GripPosition = (Middle + Ring) * .5;
                if (Mesh->DoesSocketExist(TEXT("J_Bip_L_Thumb3")))
                {
                    // The thumb opposes the curled fingers across the handle.
                    GripPosition = FMath::Lerp(GripPosition, Mesh->GetSocketLocation(TEXT("J_Bip_L_Thumb3")), .3);
                }
                // Follow the wrist's lateral lean while keeping the shooting plane facing forward.
                const FVector AcrossGrip = FVector::VectorPlaneProject(Middle - Ring, Inward).GetSafeNormal();
                const FVector Right = Player->GetActorRightVector();
                const double Lean = FMath::Clamp(FVector::DotProduct(AcrossGrip, Right), -.42, .42);
                GripUp = (Up + Right * Lean).GetSafeNormal();
            }
            const FTransform VisualInGrip = Visual->GetRelativeTransform();
            const FVector Limb = VisualInGrip.TransformVector(LengthAxis);
            const FVector StringSide = VisualInGrip.TransformVector(Calibration->RestCenter - Calibration->HandleCenter);
            const FQuat LocalAxes = FRotationMatrix::MakeFromZX(Limb, StringSide).ToQuat();
            const FQuat AimAxes = FRotationMatrix::MakeFromZX(GripUp, Inward).ToQuat();
            // Across the knuckles is the axis of a shaft held in the fist.
            // Keep the string on the torso side as the wrist rolls in recovery.
            const FVector Knuckles = Mesh->GetSocketLocation(TEXT("J_Bip_L_Index1")) - Mesh->GetSocketLocation(TEXT("J_Bip_L_Little1"));
            const FVector HandAxis = Knuckles.GetSafeNormal(UE_SMALL_NUMBER, Mesh->GetSocketQuaternion(TEXT("weapon_grip_bow")).GetAxisZ());
            const FVector ToBody = FVector::VectorPlaneProject(Player->GetActorLocation() - GripPosition, Up);
            FVector InnerSide = FVector::VectorPlaneProject(ToBody, HandAxis);
            if (!InnerSide.Normalize())
                InnerSide = FVector::VectorPlaneProject(Inward, HandAxis).GetSafeNormal();
            const FQuat HandAxes = FRotationMatrix::MakeFromZX(HandAxis, InnerSide).ToQuat();
            const float Raise = Drawing ? FMath::SmoothStep(0.f, .15f, Anim->Montage_GetPosition(Montage)) : 0.f;
            const FQuat Rotation = FQuat::Slerp(HandAxes, AimAxes, Raise) * LocalAxes.Inverse();
            const FVector Handle = VisualInGrip.TransformPosition(Calibration->HandleCenter) * GetActorScale3D();
            SetActorLocationAndRotation(GripPosition - Rotation.RotateVector(Handle), Rotation);
        }
    }
    FVector Offset = FVector::ZeroVector;
    if (Drawing && Mesh->DoesSocketExist(TEXT("J_Bip_R_Index2")) && Mesh->DoesSocketExist(TEXT("J_Bip_R_Middle2")))
    {
        const FVector Fingers = (Mesh->GetSocketLocation(TEXT("J_Bip_R_Index2")) + Mesh->GetSocketLocation(TEXT("J_Bip_R_Middle2"))) * .5;
        const FVector Rest = Visual->GetComponentTransform().TransformPosition(BowStringRestCenter);
        Offset = (Fingers - Rest).GetClampedToMaxSize(120.) * FMath::Clamp(Anim->Montage_GetPosition(Montage) / .08f, 0.f, 1.f);
    }
    // Follow evaluated fingers while drawing; release/cancellation restores the string.
    BowStringOffset = Drawing ? Offset : FMath::VInterpTo(BowStringOffset, FVector::ZeroVector, DeltaSeconds, 60.f);
    BowStringMaterial->SetVectorParameterValue(TEXT("BowDrawOffset"), FLinearColor(BowStringOffset.X, BowStringOffset.Y, BowStringOffset.Z, 0));
}
void AICWeaponActor::GetBladeTrace(FVector& Start, FVector& End) const
{
    const UStaticMesh* Mesh = Visual->GetStaticMesh();
    if (!Mesh) { Start = End = Visual->GetComponentLocation(); return; }
    const FBox Box = Mesh->GetBoundingBox();
    const FVector Axis = LengthAxis.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
    const float HalfLength = FVector::DotProduct(Axis.GetAbs(), Box.GetExtent());
    const FVector Base = Box.GetCenter() - Axis * HalfLength;
    Start = Visual->GetComponentTransform().TransformPosition(Base + Axis * (2.f * HalfLength * HandleFraction));
    End = Visual->GetComponentTransform().TransformPosition(Box.GetCenter() + Axis * HalfLength);
}
float AICWeaponActor::GetScaledLengthCm() const
{
    const UStaticMesh* Mesh = Visual->GetStaticMesh(); if (!Mesh) return 0;
    const FVector Axis = LengthAxis.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
    return 2.f * FVector::DotProduct(Axis.GetAbs(), Mesh->GetBoundingBox().GetExtent())
        * Visual->GetComponentTransform().TransformVector(Axis).Length();
}
float AICWeaponActor::GetMeleeReachCm() const { return GetScaledLengthCm() + MeleeReachAllowanceCm; }
FVector AICWeaponActor::GetMuzzleLocation() const
{
    if(bAutoMuzzleAtTip && Visual->GetStaticMesh()){FVector Start,End;GetBladeTrace(Start,End);return End;}
    return Muzzle->GetComponentLocation();
}
void AICWeaponActor::RefreshGeometry()
{
    if (bAutoMuzzleAtTip && Visual->GetStaticMesh())
    {
        FVector Start, End; GetBladeTrace(Start, End);
        Muzzle->SetWorldLocation(End);
    }
}
