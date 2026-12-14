// 낚시할 수 있는 실제 수역 영역을 월드에 표시하고 판정합니다.
// 카메라가 가리킨 점이 수역 안인지 검사하고 해당 영역의 물고기 설정으로 연결합니다.

#include "Life/World/ICFishingWaterArea.h"

#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Life/ICFishingPointRow.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "LandscapeProxy.h"
#include "Player/Character/ICPlayerCharacter.h"

namespace
{
    constexpr double LandingTolerance = 12.0;
}

double FICFishingWaterPatch::HeightAt(FVector2D Point) const
{
    return Outline.IsEmpty() ? SurfaceHeight : SurfaceHeight + FVector2D::DotProduct(Point - Outline[0], SurfaceGradient);
}

bool FICFishingWaterPatch::Contains(FVector2D Point) const
{
    bool bInside = false;
    for (int32 Index = 0; Index < Outline.Num(); ++Index)
    {
        const FVector2D A = Outline[Index];
        const FVector2D B = Outline[(Index + 1) % Outline.Num()];
        if ((A.Y > Point.Y) == (B.Y > Point.Y)) continue;
        if (Point.X < A.X + (B.X - A.X) * (Point.Y - A.Y) / (B.Y - A.Y)) bInside = !bInside;
    }
    return bInside;
}

AICFishingWaterArea::AICFishingWaterArea()
{
    LifeType = EICDefinitionType::FishingPoint;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    SetActorEnableCollision(false);
}

void AICFishingWaterArea::BeginPlay()
{
    Super::BeginPlay();
    auto* Instance = GetGameInstance();
    if (auto* Definitions = Instance ? Instance->GetSubsystem<UICDefinitionSubsystem>() : nullptr)
    {
        FICDefinitionResult Result;
        if (const auto* Row = Definitions->Find<FICFishingPointRow>(DefinitionID, Result))
        {
            DamagePerSecond = Row->EnvironmentalDamagePerSecond;
            bHasCatchTable = !Row->FishSelections.IsEmpty();
        }
    }
    SetActorTickEnabled(HasAuthority() && DamagePerSecond > 0);
}

bool AICFishingWaterArea::IsOverWater(const FICFishingWaterPatch& Patch, const FVector& Point) const
{
    if (!Patch.Contains(FVector2D(Point))) return false;
    if (!Patch.bClipToLandscape) return true;

    FCollisionObjectQueryParams Objects(ECC_WorldStatic);
    TArray<FHitResult> Hits;
    GetWorld()->LineTraceMultiByObjectType(Hits, Point + FVector(0, 0, 30000), Point - FVector(0, 0, 300), Objects);
    for (const FHitResult& Hit : Hits)
    {
        if (Cast<ALandscapeProxy>(Hit.GetActor()) && Hit.ImpactPoint.Z >= Point.Z - 8) return false;
    }
    return true;
}

bool AICFishingWaterArea::ContainsFishingLanding(FVector Point) const
{
    for (const auto& Patch : Patches)
    {
        const double Height = Patch.HeightAt(FVector2D(Point));
        if (FMath::Abs(Point.Z - Height) <= LandingTolerance && IsOverWater(Patch, FVector(Point.X, Point.Y, Height)))
            return true;
    }
    return false;
}

void AICFishingWaterArea::GetFishingSurface(FVector& Center, FVector& Normal) const
{
    Center = GetActorLocation();
    Normal = FVector::UpVector;
    if (Patches.IsEmpty()) return;
    Center.Z = Patches[0].HeightAt(FVector2D(Center));
    Normal = FVector(-Patches[0].SurfaceGradient.X, -Patches[0].SurfaceGradient.Y, 1).GetSafeNormal();
}

void AICFishingWaterArea::GetFishingGuideSamples(const FVector& Origin, TArray<FVector>& Samples) const
{
    Samples.Reset();
    for (const auto& Patch : Patches)
    {
        if (Patch.Outline.Num() < 3) continue;
        FVector2D Center = FVector2D::ZeroVector;
        for (const FVector2D& Vertex : Patch.Outline) Center += Vertex;
        Center /= Patch.Outline.Num();
        Samples.Emplace(Center.X, Center.Y, Patch.HeightAt(Center));
        for (int32 Index = 0; Index < Patch.Outline.Num(); ++Index)
        {
            const FVector2D Edge = (Patch.Outline[Index] + Patch.Outline[(Index + 1) % Patch.Outline.Num()]) * 0.5;
            const FVector2D Inside = FMath::Lerp(Edge, Center, 0.06);
            Samples.Emplace(Inside.X, Inside.Y, Patch.HeightAt(Inside));
        }
    }
}

bool AICFishingWaterArea::ResolveFishingLanding(const FVector& Origin, const FVector& Direction, FVector& Landing) const
{
    double Closest = MAX_dbl;
    for (const auto& Patch : Patches)
    {
        const double Slope = Direction.Z - FVector2D::DotProduct(FVector2D(Direction), Patch.SurfaceGradient);
        if (Slope >= -0.01) continue;
        const double Distance = (Patch.HeightAt(FVector2D(Origin)) - Origin.Z) / Slope;
        if (Distance <= 0 || Distance >= Closest) continue;
        const FVector Point = Origin + Direction * Distance;
        if (!IsOverWater(Patch, Point)) continue;
        Closest = Distance;
        Landing = Point;
    }
    return Closest != MAX_dbl;
}

void AICFishingWaterArea::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        const auto* Controller = It->Get();
        const auto* Player = Controller ? Cast<AICPlayerCharacter>(Controller->GetPawn()) : nullptr;
        auto* Ability = Player ? Player->GetICAbilitySystem() : nullptr;
        if (!Ability || !Ability->IsAlive()) continue;

        const FVector Position = Player->GetActorLocation();
        const double Feet = Position.Z - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        for (const auto& Patch : Patches)
        {
            const double Surface = Patch.HeightAt(FVector2D(Position));
            if (Feet > Surface + 5 || Position.Z < Surface - 1500) continue;
            if (!IsOverWater(Patch, FVector(Position.X, Position.Y, Surface))) continue;
            Ability->ChangeResource(TEXT("HP"), -DamagePerSecond * DeltaSeconds);
            break;
        }
    }
}
