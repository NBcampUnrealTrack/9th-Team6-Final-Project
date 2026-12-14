// 집에서 가구나 건축물을 배치할 때 보는 카메라를 다룹니다.
// 일반 플레이 시점과 배치 조작 시점 사이의 전환을 컨트롤러에서 관리합니다.

#include "Core/Controller/ICPlayerController.h"

#include "Camera/CameraActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Life/World/ICPlayerHouse.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "World/Warp/Settings/ICGameUserSettings.h"

bool AICPlayerController::BeginHouseCamera()
{
    auto* PawnCharacter = Cast<AICPlayerCharacter>(GetPawn());
    if (!PawnCharacter || !IsValid(ActiveHouse) || HouseCamera) return false;

    FActorSpawnParameters Spawn;
    Spawn.ObjectFlags = RF_Transient;
    Spawn.Owner = this;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    HouseCamera = GetWorld()->SpawnActor<ACameraActor>(Spawn);
    if (!HouseCamera) return false;

    const FTransform Plot = ActiveHouse->GetPlotTransform();
    const double Cell = FICHouseBuildState::CellSize;
    const FIntRect Bounds = ActiveHouse->GetBuildBounds();
    HouseCameraFocus = Plot.TransformPosition({Bounds.Min.X * Cell + 1200, (Bounds.Min.Y + Bounds.Max.Y) * Cell / 2, 100});
    const FVector ToPlot = HouseCameraFocus - PawnCharacter->GetActorLocation();
    HouseCameraRotation = FRotator(-16, ToPlot.Rotation().Yaw, 0);
    HouseCameraZoomTarget = HouseCameraDistance = 1450;
    const auto* Layout = ActiveHouse->GetHouseState();
    const auto* Entrance = Layout ? Layout->Pieces.FindByPredicate([](const FICHousePiece& Piece)
    {
        return Piece.Storey == 0 && Piece.Variant == TEXT("STARTER_CottageDoor");
    }) : nullptr;
    if (Entrance)
    {
        const FIntPoint Size = Entrance->FootprintSize();
        const FRotator Outward(0, Entrance->Rotation*90., 0);
        const FVector DoorCenter((Entrance->Cell.X+Size.X*.5)*Cell, (Entrance->Cell.Y+Size.Y*.5)*Cell, 560);
        HouseCameraFocus = Plot.TransformPosition(DoorCenter+Outward.Vector()*(Entrance->Span()*Cell/2+100));
        HouseCameraRotation = FRotator(-24, Plot.Rotator().Yaw+Outward.Yaw+145, 0);
        HouseCameraZoomTarget = HouseCameraDistance = 2600;
    }
    HouseCameraPan = FVector2D::ZeroVector;

    HouseCameraPawn = PawnCharacter;
    auto* Movement = PawnCharacter->GetCharacterMovement();
    HousePreviousMovement = Movement->MovementMode;
    HousePreviousCustomMovement = Movement->CustomMovementMode;
    PawnCharacter->ConsumeMovementInputVector();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetIgnoreMoveInput(true);
    UpdateHouseCamera(0);
    SetViewTarget(HouseCamera);
    return true;
}

void AICPlayerController::EndHouseCamera()
{
    if (!HouseCameraPawn.IsExplicitlyNull())
    {
        if (auto* FrozenPawn = HouseCameraPawn.Get(); IsValid(FrozenPawn) && !bDead)
            if (auto* Movement = FrozenPawn->GetCharacterMovement(); Movement->MovementMode == MOVE_None)
                Movement->SetMovementMode(static_cast<EMovementMode>(HousePreviousMovement), HousePreviousCustomMovement);
        SetIgnoreMoveInput(false);
    }
    HouseCameraPawn.Reset();
    HouseCameraPan = FVector2D::ZeroVector;
    if (IsValid(HouseCamera))
    {
        if (GetViewTarget() == HouseCamera && GetPawn()) SetViewTarget(GetPawn());
        HouseCamera->Destroy();
    }
    HouseCamera = nullptr;
}

void AICPlayerController::MoveDuringHouseBuild(const FVector2D& Axis)
{
    if (IsAimingHouseBuild()) HouseCameraPan = Axis.GetClampedToMaxSize(1);
}

void AICPlayerController::RotateHouseCamera(const FVector2D& MouseDelta)
{
    if (!IsAimingHouseBuild()) return;
    const auto* Preferences = UICGameUserSettings::Get();
    HouseCameraRotation.Yaw = FRotator::NormalizeAxis(HouseCameraRotation.Yaw + MouseDelta.X * .24 *
        (Preferences->bInvertCameraX ? -1 : 1));
    HouseCameraRotation.Pitch = FMath::Clamp(HouseCameraRotation.Pitch - MouseDelta.Y * .24 *
        (Preferences->bInvertCameraY ? -1 : 1), -82.0, -12.0);
    UpdateHouseCamera(0);
}

void AICPlayerController::ZoomHouseCamera(float WheelDelta)
{
    if (IsAimingHouseBuild())
        HouseCameraZoomTarget = FMath::Clamp(HouseCameraZoomTarget - WheelDelta * 260.f, 350.f, 4300.f);
}

void AICPlayerController::UpdateHouseCamera(float DeltaSeconds)
{
    if (!IsValid(ActiveHouse) || !IsValid(HouseCamera)) return;
    const FTransform Plot = ActiveHouse->GetPlotTransform();
    const FRotator Yaw(0, HouseCameraRotation.Yaw, 0);
    const FVector Movement = Yaw.RotateVector({HouseCameraPan.Y, HouseCameraPan.X, 0});
    const float PanSpeed = FMath::Clamp(HouseCameraDistance * .8f, 600.f, 2400.f);
    FVector Local = Plot.InverseTransformPosition(HouseCameraFocus + Movement * (PanSpeed * DeltaSeconds));
    constexpr double Margin = 650;
    constexpr double Cell = FICHouseBuildState::CellSize;
    Local.X = FMath::Clamp(Local.X, -Margin, FICHouseBuildState::GridWidth * Cell + Margin);
    Local.Y = FMath::Clamp(Local.Y, FICHouseBuildState::FirstRow * Cell - Margin, FICHouseBuildState::LastRow * Cell + Margin);
    HouseCameraFocus = Plot.TransformPosition(Local);
    if (DeltaSeconds > 0)
        HouseCameraDistance = FMath::FInterpTo(HouseCameraDistance, HouseCameraZoomTarget, DeltaSeconds, 11.f);

    FVector Position = HouseCameraFocus - HouseCameraRotation.Vector() * HouseCameraDistance;
    FHitResult Obstruction;
    const FCollisionQueryParams Probe(SCENE_QUERY_STAT(HouseCamera), false, HouseCameraPawn.Get());
    if (GetWorld()->SweepSingleByChannel(Obstruction, HouseCameraFocus, Position, FQuat::Identity,
        ECC_Camera, FCollisionShape::MakeSphere(18), Probe) && !Obstruction.bStartPenetrating)
        Position = Obstruction.Location;
    HouseCamera->SetActorLocationAndRotation(Position, HouseCameraRotation);
}
