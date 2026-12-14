// 손에 붙는 무기 모델과 그 무기에서 시작하는 공격 위치를 관리합니다.
// 장착 데이터로 외형과 길이를 정하고, 활은 손잡이 중심·활시위·화살이 출발할 위치를 계산합니다.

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
// 장비 데이터에 적힌 모델과 크기·각도·손잡이 위치를 무기 오브젝트에 적용합니다.
// 활시위가 움직이는 재질과 활의 손잡이를 따라가는 기능을 따로 준비합니다.
void AICWeaponActor::Configure(const FICEquipmentRow& Definition, bool bUseBlueprintGeometry)
{
    if (auto* Mesh = Definition.WeaponMesh.LoadSynchronous()) Visual->SetStaticMesh(Mesh);
    if(Definition.bOverrideWeaponGeometry&&!bUseBlueprintGeometry){Visual->SetRelativeTransform(Definition.WeaponVisualTransform);LengthAxis=Definition.WeaponLengthAxis;}
    BowStringMaterial = nullptr;
    bTrackBowGrip = false;
    BowStringOffset = FVector::ZeroVector;
    ReleasedBowMontage = INDEX_NONE;
    SetActorTickEnabled(false);
    if (auto* Player = Cast<AICPlayerCharacter>(GetOwner()); Player && Definition.WeaponFamily == EICWeaponFamily::Bow)
    {
        const auto* String = BowStrings.Find(Visual->GetStaticMesh());
        const bool bAuthoredGrip = !Definition.BowStringAnchor.IsNearlyZero();
        if (bAuthoredGrip || String)
        {
            const FTransform VisualInGrip = Visual->GetRelativeTransform();
            BowHandleCenter = bAuthoredGrip ? VisualInGrip.InverseTransformPosition(FVector::ZeroVector) : String->HandleCenter;
            BowStringRestCenter = bAuthoredGrip ? Definition.BowStringAnchor : String->RestCenter;
            FTransform Attachment = Definition.AttachmentTransform;
            if (!bAuthoredGrip)
            {
                // Older bow Blueprints store grip roll and handle centre separately from the visual transform.
                const FVector Axis = VisualInGrip.TransformVectorNoScale(LengthAxis).GetSafeNormal();
                Attachment.SetRotation((Attachment.GetRotation() * FQuat(Axis, FMath::DegreesToRadians(String->GripRollDegrees))).GetNormalized());
                Attachment.AddToTranslation(-Attachment.TransformVector(VisualInGrip.TransformPosition(BowHandleCenter)));
            }
            SetActorRelativeTransform(Attachment);
            if (String && String->Material)
            {
                BowStringMaterial = Visual->CreateDynamicMaterialInstance(0, String->Material);
                Visual->SetEvaluateWorldPositionOffset(true);
                Visual->SetBoundsScale(3.f);
            }
            // Grip tracking uses the mesh anchors. The optional material only bends the string.
            bTrackBowGrip = true;
            AddTickPrerequisiteComponent(Player->GetMesh());
            SetActorTickEnabled(true);
        }
    }
    RefreshGeometry();
}

FVector AICWeaponActor::GetBowStringCenter() const
{
    return Visual->GetComponentTransform().TransformPosition(BowStringRestCenter) + BowStringOffset;
}

// 활을 쏠 때 화살이 시작할 지점을 요청받는 함수입니다.
// 조절된 손잡이 중심과 활의 긴 방향으로 실제 장착 위치에 맞는 점을 반환합니다.
bool AICWeaponActor::TryGetArrowRest(FVector& OutLocation) const
{
    if (!bTrackBowGrip) return false;
    const FTransform& Pose = Visual->GetComponentTransform();
    // The shaft leaves the bow just above the gripping fingers.
    OutLocation = Pose.TransformPosition(BowHandleCenter)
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

// 손과 활의 자세를 프레임마다 맞추는 경로입니다.
// 조준 중에는 쏘는 방향을 따르고, 평소에는 손에 든 자세를 따르며, 지원되는 활은 오른손 방향으로 시위를 당깁니다.
void AICWeaponActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bTrackBowGrip) return;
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
        const FVector StringOffset = BowStringRestCenter - BowHandleCenter;
        if (!StringOffset.IsNearlyZero())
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
            const FVector StringSide = VisualInGrip.TransformVector(StringOffset);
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
            const FVector Handle = VisualInGrip.TransformPosition(BowHandleCenter) * GetActorScale3D();
            SetActorLocationAndRotation(GripPosition - Rotation.RotateVector(Handle), Rotation);
        }
    }
    if (!BowStringMaterial) return;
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
// 검의 어느 부분을 타격 판정에 사용할지 시작점과 끝점으로 계산합니다.
// 모델 크기와 방향을 적용하며 손잡이 부분은 칼날 판정 범위에서 제외합니다.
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
