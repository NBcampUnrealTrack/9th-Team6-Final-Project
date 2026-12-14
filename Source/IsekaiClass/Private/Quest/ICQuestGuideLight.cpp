// 퀘스트 목표나 안내 경로에 보이는 빛 연출을 관리합니다.
// 이동 안내가 끝났거나 목표가 달라졌을 때 이전 표시를 정리합니다.

#include "Quest/ICQuestGuideLight.h"

#include "Components/SceneComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "Time/ICTimeSubsystem.h"

namespace
{
    constexpr double GroundSampleSpacing = 25.;
    constexpr double MaxGroundStep = 45.;
}

AICQuestGuideLight::AICQuestGuideLight()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bTickEvenWhenPaused = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    bReplicates = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("GuideRoot"));
    TrailEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TrailEffect"));
    TrailEffect->SetupAttachment(RootComponent);
    TrailEffect->SetAutoActivate(false);
    TrailEffect->SetAutoDestroy(false);
    TrailEffect->SetCanEverAffectNavigation(false);
    TrailEffect->AddTickPrerequisiteActor(this);
    SetActorHiddenInGame(true);
}

void AICQuestGuideLight::PlayPath(const TArray<FVector>& Points, float MaxDistance, float Speed, float Height, bool bAutoDestroy)
{
    Stop();
    bDestroyOnFinish = bAutoDestroy;
    if (Points.Num() < 2 || !FMath::IsFinite(MaxDistance) || MaxDistance <= 0
        || !FMath::IsFinite(Speed) || Speed <= 0 || !FMath::IsFinite(Height)) { FinishPlayback(); return; }
    for (const FVector& Point : Points) if (Point.ContainsNaN()) { FinishPlayback(); return; }
    PathPoints.Add(Points[0]);
    PathDistances.Add(0.f);
    float Remaining = MaxDistance;
    for (int32 Index = 1; Index < Points.Num() && Remaining > UE_KINDA_SMALL_NUMBER; ++Index)
    {
        const FVector Segment = Points[Index] - PathPoints.Last();
        const float Length = Segment.Size();
        if (Length <= UE_KINDA_SMALL_NUMBER) continue;
        const float Advance = FMath::Min(Length, Remaining);
        PathPoints.Add(PathPoints.Last() + Segment * (Advance / Length));
        PulseDistance += Advance;
        PathDistances.Add(PulseDistance);
        Remaining -= Advance;
    }
    if (PathPoints.Num() < 2 || PulseDistance <= UE_KINDA_SMALL_NUMBER) { FinishPlayback(); return; }
    TravelSpeed = Speed;
    HeightOffset = FMath::Max(0.f, Height);
    ConformPathToGround(MaxDistance);
    if (PathPoints.Num() < 2 || PulseDistance <= UE_KINDA_SMALL_NUMBER) { FinishPlayback(); return; }
    DistanceRemaining = PulseDistance;
    SetActorLocation(PathPoints[0] + FVector(0, 0, HeightOffset));
    SetActorRotation((PathPoints[1] - PathPoints[0]).Rotation());
    TrailEffect->SetRelativeTransform(FTransform::Identity);
    const float Lifetime = FMath::IsFinite(TailLength) ? FMath::Max(.05f, TailLength / Speed) : .4f;
    TrailEffect->SetVariableFloat(TEXT("User.TrailLifetime"), Lifetime);
    if (!TrailMaterial && TrailBaseMaterial)
        TrailMaterial = UMaterialInstanceDynamic::Create(TrailBaseMaterial, this);
    if (TrailMaterial) TrailEffect->SetVariableMaterial(TEXT("User.TrailMaterial"), TrailMaterial);
    if (!CoreMaterial && CoreBaseMaterial)
        CoreMaterial = UMaterialInstanceDynamic::Create(CoreBaseMaterial, this);
    if (CoreMaterial) TrailEffect->SetVariableMaterial(TEXT("User.CoreMaterial"), CoreMaterial);
    SetVisualOpacity(FadeInDuration > 0.f ? 0.f : 1.f);
    SetActorHiddenInGame(false);
    TrailEffect->SetVisibility(true, true);
    TrailEffect->Activate(true);
    bPlaying = true;
    SetActorTickEnabled(true);
}

bool AICQuestGuideLight::FindGround(const FVector& Point, double ProbeUp, double ProbeDown, FVector& GroundPoint) const
{
    const UWorld* World = GetWorld();
    if (!World) return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(QuestGuideGround), false, GetOwner());
    Query.AddIgnoredActor(this);
    FHitResult Hit;
    if (!World->LineTraceSingleByObjectType(Hit, Point + FVector(0, 0, ProbeUp),
        Point - FVector(0, 0, ProbeDown), FCollisionObjectQueryParams(ECC_WorldStatic), Query)
        || Hit.ImpactNormal.Z < .45f) return false;
    GroundPoint = Hit.ImpactPoint;
    return true;
}

void AICQuestGuideLight::ConformPathToGround(float MaxDistance)
{
    UWorld* World = GetWorld();
    if (!World) return;
    const TArray<FVector> Route = MoveTemp(PathPoints);
    PathPoints.Reset();
    PathDistances.Reset();
    PulseDistance = 0.f;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(QuestGuideObstacle), false, GetOwner());
    Query.AddIgnoredActor(this);
    const FCollisionObjectQueryParams Objects(ECC_WorldStatic);
    FVector Previous;
    if (!FindGround(Route[0], 100., 200., Previous)) return;
    PathPoints.Add(Previous);
    PathDistances.Add(0.f);
    int32 Samples = 0;
    for (int32 Index = 1; Index < Route.Num(); ++Index)
    {
        const double Length = FVector::Distance(Route[Index - 1], Route[Index]);
        const int32 Steps = FMath::CeilToInt(FMath::Min(512., Length / GroundSampleSpacing));
        for (int32 Step = 1; Step <= Steps; ++Step)
        {
            if (++Samples > 512) return;
            FVector Probe = FMath::Lerp(Route[Index - 1], Route[Index], double(Step) / Steps);
            // Follow the same surface through slopes and shallow steps as the route height diverges.
            Probe.Z = Previous.Z;
            FVector Ground;
            if (!FindGround(Probe, MaxGroundStep, MaxGroundStep, Ground)) return;
            const double Distance = FVector::Distance(Previous, Ground);
            if (Distance <= UE_KINDA_SMALL_NUMBER) continue;
            const double Advance = FMath::Min(Distance, double(MaxDistance - PulseDistance));
            Ground = FMath::Lerp(Previous, Ground, Advance / Distance);
            FHitResult Hit;
            // Check above both samples so a step riser or a zero height setting
            // does not make the floor itself count as a wall.
            const double TraceZ = FMath::Max(Previous.Z, Ground.Z) + FMath::Max(1.f, HeightOffset);
            if (World->LineTraceSingleByObjectType(Hit, FVector(Previous.X, Previous.Y, TraceZ),
                FVector(Ground.X, Ground.Y, TraceZ), Objects, Query)) return;
            PulseDistance += Advance;
            PathPoints.Add(Ground);
            PathDistances.Add(PulseDistance);
            Previous = Ground;
            if (PulseDistance >= MaxDistance - UE_KINDA_SMALL_NUMBER) return;
        }
    }
}

void AICQuestGuideLight::SetVisualOpacity(float Opacity)
{
    VisualOpacity = FMath::Clamp(Opacity, 0.f, 1.f);
    const float Brightness = FMath::IsFinite(TrailBrightness) ? FMath::Max(0.f, TrailBrightness) : 2.f;
    for (UMaterialInstanceDynamic* Material : {TrailMaterial.Get(), CoreMaterial.Get()})
    {
        if (!Material) continue;
        Material->SetScalarParameterValue(TEXT("GuideOpacity"), VisualOpacity);
        Material->SetScalarParameterValue(TEXT("GuideBrightness"), Brightness);
        Material->SetVectorParameterValue(TEXT("GuideColor"), GuideColor);
    }
}

void AICQuestGuideLight::Stop()
{
    bPlaying = false;
    bFading = false;
    FadeElapsed = 0;
    PulseDistance = 0;
    DistanceRemaining = 0;
    SetActorTickEnabled(false);
    SetActorHiddenInGame(true);
    SetVisualOpacity(0.f);
    TrailEffect->DeactivateImmediate();
    PathPoints.Reset();
    PathDistances.Reset();
}

void AICQuestGuideLight::FadeOut()
{
    if (!bPlaying || bFading) return;
    bPlaying = false;
    bFading = true;
    FadeElapsed = 0;
    FadeStartOpacity = VisualOpacity;
    TrailEffect->Deactivate();
}

FVector AICQuestGuideLight::SampleRoute(float Distance) const
{
    for (int32 Index = 1; Index < PathPoints.Num(); ++Index)
    {
        if (Distance <= PathDistances[Index])
        {
            const float SegmentLength = PathDistances[Index] - PathDistances[Index - 1];
            return FMath::Lerp(PathPoints[Index - 1], PathPoints[Index],
                FMath::Clamp((Distance - PathDistances[Index - 1]) / SegmentLength, 0.f, 1.f));
        }
    }
    return PathPoints.Last();
}

void AICQuestGuideLight::FinishPlayback()
{
    Stop();
    if (bDestroyOnFinish) Destroy();
}

bool AICQuestGuideLight::IsRouteBehindPawn(const FVector& PawnLocation) const
{
    constexpr double PassTolerance = 125.;
    constexpr double RouteTolerance = 250.;
    double ClosestDistanceSq = TNumericLimits<double>::Max();
    double PawnProgress = 0.;
    for (int32 Index = 1; Index < PathPoints.Num(); ++Index)
    {
        const FVector& Start = PathPoints[Index - 1];
        const FVector Segment = PathPoints[Index] - Start;
        const double T = FMath::Clamp(FVector::DotProduct(PawnLocation - Start, Segment) / Segment.SizeSquared(), 0., 1.);
        const double DistanceSq = FVector::DistSquared(PawnLocation, Start + T * Segment);
        if (DistanceSq >= ClosestDistanceSq) continue;
        ClosestDistanceSq = DistanceSq;
        PawnProgress = FMath::Lerp(PathDistances[Index - 1], PathDistances[Index], T);
    }
    return ClosestDistanceSq > FMath::Square(RouteTolerance)
        || PawnProgress > PulseDistance - DistanceRemaining + PassTolerance;
}

void AICQuestGuideLight::UpdateFade(float DeltaSeconds)
{
    FadeElapsed += DeltaSeconds;
    const float Duration = FMath::IsFinite(FadeOutDuration) ? FMath::Max(.01f, FadeOutDuration) : .6f;
    const float T = FMath::Clamp(FadeElapsed / Duration, 0.f, 1.f);
    const float Opacity = FadeStartOpacity * (1.f - T * T * (3.f - 2.f * T));
    SetVisualOpacity(Opacity);
    if (T >= 1.f) FinishPlayback();
}

void AICQuestGuideLight::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!IsPlaying() || !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0) return;
    const UICTimeSubsystem* Time = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICTimeSubsystem>() : nullptr;
    if (Time && !Time->IsRunning()) { FinishPlayback(); return; }
    if (const APawn* Pawn = Cast<APawn>(GetOwner()); Pawn && IsRouteBehindPawn(Pawn->GetNavAgentLocation()))
    {
        FinishPlayback();
        return;
    }
    if (bFading) { UpdateFade(DeltaSeconds); return; }
    const float TimeToEnd = DistanceRemaining / TravelSpeed;
    DistanceRemaining = FMath::Max(0.f, DistanceRemaining - TravelSpeed * DeltaSeconds);
    const float Traveled = PulseDistance - DistanceRemaining;
    const FVector RoutePoint = SampleRoute(Traveled);
    FVector Ground;
    // Follow the actual surface between route samples, including step edges.
    if (!FindGround(RoutePoint, MaxGroundStep, MaxGroundStep, Ground)) { FadeOut(); return; }
    SetActorLocation(Ground + FVector(0, 0, HeightOffset));
    const float FadeIn = FMath::IsFinite(FadeInDuration) ? FMath::Max(0.f, FadeInDuration) : .12f;
    const float Appearance = FadeIn > 0.f ? FMath::Clamp(Traveled / TravelSpeed / FadeIn, 0.f, 1.f) : 1.f;
    SetVisualOpacity(Appearance * Appearance * (3.f - 2.f * Appearance));
    FVector Direction = SampleRoute(FMath::Min(PulseDistance, Traveled + 1.f)) - RoutePoint;
    if (Direction.IsNearlyZero()) Direction = RoutePoint - SampleRoute(FMath::Max(0.f, Traveled - 1.f));
    if (!Direction.IsNearlyZero()) SetActorRotation(Direction.Rotation());
    if (DistanceRemaining <= UE_KINDA_SMALL_NUMBER)
    {
        FadeOut();
        if (DeltaSeconds > TimeToEnd) UpdateFade(DeltaSeconds - TimeToEnd);
    }
}
