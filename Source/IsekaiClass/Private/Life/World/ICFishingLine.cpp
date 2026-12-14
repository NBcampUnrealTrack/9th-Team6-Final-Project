// 낚싯줄과 찌가 시전되어 물에 닿고 회수되는 움직임을 담당합니다.
// 낚싯대 끝과 착수 지점을 연결하고 감아들이는 애니메이션에 맞게 표시합니다.

#include "Life/World/ICFishingLine.h"
#include "Combat/Actors/ICWeaponActor.h"
#include "Life/World/ICLifeActor.h"
#include "Data/Rows/Life/ICFishRow.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
FCollisionQueryParams FishingTrace(const AICFishingLine& Line, AICWeaponActor* Rod)
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FishingTether), false);
    Query.AddIgnoredActor(&Line);
    Query.AddIgnoredActor(Rod);
    Query.AddIgnoredActor(Line.GetOwner());
    for (TActorIterator<AICLifeActor> It(Line.GetWorld()); It; ++It)
        if (It->LifeType == EICDefinitionType::FishingPoint) Query.AddIgnoredActor(*It);
    return Query;
}
}

AICFishingLine::AICFishingLine()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    for(int32 Index=0;Index<20;++Index)
    {
        auto* Segment=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Line%02d"),Index));
        Segment->SetupAttachment(RootComponent);Segment->SetStaticMesh(Cylinder);
        Segment->SetCollisionEnabled(ECollisionEnabled::NoCollision);Segment->SetCastShadow(false);
        Segments.Add(Segment);
    }
    FloatMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Float"));FloatMesh->SetupAttachment(RootComponent);
    FloatMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    FloatMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);FloatMesh->SetCastShadow(false);
    HookedFishMesh=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HookedFish"));
    HookedFishMesh->SetupAttachment(RootComponent);
    HookedFishMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HookedFishMesh->SetGenerateOverlapEvents(false);
    HookedFishMesh->SetHiddenInGame(true);
}
void AICFishingLine::InitializeLine(AICWeaponActor* Rod, AICLifeActor* Zone, const FVector& Landing, double ReleaseDelay)
{
    SourceRod=Rod;
    FishingZone=Zone;
    LandingPoint=Landing;
    ReleaseAt=FMath::Max(.1, ReleaseDelay);
    FloatPosition=GetRodTip();
    Tick(0);
}

float AICFishingLine::GetWindupProgress() const
{
    return ReleaseAt>0 ? FMath::Clamp(CastClock/ReleaseAt, 0., 1.) : 0.;
}

void AICFishingLine::BeginReeling(const FICFishRow* Fish)
{
    bReeling=true;
    ReelProgress=0.f;
    auto* Mesh=Fish?Fish->SkeletalMesh.LoadSynchronous():nullptr;
    if (!Mesh) return;

    HookedFishMesh->SetSkeletalMesh(Mesh);
    const FBoxSphereBounds Bounds=Mesh->GetBounds();
    const FVector Extent=Bounds.BoxExtent;
    int32 LongAxis=Extent.X>=Extent.Y?0:1;
    if (Extent.Z>Extent[LongAxis]) LongAxis=2;
    const double Length=FMath::Max(1.,2.*Extent[LongAxis]);
    FishScale=FMath::Clamp(Length,33.,90.)/Length;
    FishMouth=Bounds.Origin;
    FishHeadDirection=FVector::ZeroVector;
    FishHeadDirection[LongAxis]=1.;

    // Follow the authored mouth end so every species hangs vertically from the same point.
    const FReferenceSkeleton& Skeleton=Mesh->GetRefSkeleton();
    const TArray<FTransform>& RefPose=Skeleton.GetRefBonePose();
    FVector Head=Bounds.Origin;
    for (int32 Bone=0; Bone<Skeleton.GetNum(); ++Bone)
    {
        const FString Name=Skeleton.GetBoneName(Bone).ToString();
        if (!Name.Contains(TEXT("head")) && !Name.Contains(TEXT("jaw")) && !Name.Contains(TEXT("mouth"))) continue;
        FTransform Pose=RefPose[Bone];
        for (int32 Parent=Skeleton.GetParentIndex(Bone); Parent!=INDEX_NONE; Parent=Skeleton.GetParentIndex(Parent))
            Pose*=RefPose[Parent];
        if (FMath::Abs(Pose.GetLocation()[LongAxis]-Bounds.Origin[LongAxis])>FMath::Abs(Head[LongAxis]-Bounds.Origin[LongAxis]))
            Head=Pose.GetLocation();
    }
    if (Head[LongAxis]<Bounds.Origin[LongAxis]) FishHeadDirection[LongAxis]=-1.;
    FishMouth[LongAxis]+=FishHeadDirection[LongAxis]*Extent[LongAxis]*.96;
    HookedFishMesh->SetWorldScale3D(FVector(FishScale));
    HookedFishMesh->SetHiddenInGame(false);
    Tick(0.f);
}

void AICFishingLine::SetReelProgress(float Progress)
{
    ReelProgress=FMath::Clamp(Progress,0.f,1.f);
}

bool AICFishingLine::AdvanceCast(double Seconds)
{
    if (!HasValidLanding()) return false;
    CastClock=FMath::Max(CastClock, Seconds);
    if (HasLanded() || CastClock < ReleaseAt) return true;
    if (FlightDuration <= 0)
    {
        CastOrigin=GetRodTip();
        FloatPosition=CastOrigin;
        FlightDuration=FMath::Clamp(FVector::Dist(CastOrigin, LandingPoint)/1600., .32, .75);
    }

    const double Progress=FMath::Min((CastClock-ReleaseAt)/FlightDuration, 1.);
    const double Rise=FMath::Clamp(FVector::Dist2D(CastOrigin, LandingPoint)*.24, 55., 180.);
    const int32 Samples=FMath::Max(1, FMath::CeilToInt((Progress-FlightProgress)*12));
    const auto Query=FishingTrace(*this, SourceRod.Get());
    for (int32 Step=1; Step<=Samples; ++Step)
    {
        const double Alpha=FMath::Lerp(FlightProgress, Progress, double(Step)/Samples);
        const FVector Next=FMath::Lerp(CastOrigin, LandingPoint, Alpha)+FVector(0,0,4*Rise*Alpha*(1-Alpha));
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit, FloatPosition, Next, ECC_Visibility, Query))
        {
            if (Hit.ImpactNormal.Z < .5 || !FishingZone->ContainsFishingLanding(Hit.ImpactPoint)) return false;
            LandingPoint=FloatPosition=Hit.ImpactPoint;
            const double SegmentAlpha=FMath::Lerp(FlightProgress, Progress, double(Step-1)/Samples);
            LandedAt=ReleaseAt+FlightDuration*FMath::Lerp(SegmentAlpha,Alpha,double(Hit.Time));
            return true;
        }
        FloatPosition=Next;
    }
    FlightProgress=Progress;
    if (Progress >= 1.) LandedAt=ReleaseAt+FlightDuration;
    return true;
}
FVector AICFishingLine::GetRodTip() const
{return SourceRod.IsValid()?SourceRod->GetMuzzleLocation():GetActorLocation();}
bool AICFishingLine::HasValidLanding() const
{
    if(!SourceRod.IsValid()||!FishingZone.IsValid()||!FishingZone->ContainsFishingLanding(LandingPoint))return false;
    if (!HasLanded()) return true;
    const auto Query=FishingTrace(*this, SourceRod.Get());
    FHitResult Hit;
    if(!GetWorld()->LineTraceSingleByChannel(Hit,GetRodTip(),LandingPoint+FVector(0,0,3),ECC_Visibility,Query))return true;
    return Hit.ImpactNormal.Z>=.5f&&FishingZone->ContainsFishingLanding(Hit.ImpactPoint)
        &&FVector::DistSquared(Hit.ImpactPoint,LandingPoint)<=FMath::Square(15.f);
}
void AICFishingLine::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const FVector Start=GetRodTip();
    const bool bReleased=FlightDuration>0;
    FVector End=HasLanded()?LandingPoint+FVector(0,0,FloatDiameterCm*.3f):bReleased?FloatPosition:Start-FVector(0,0,13);
    float Sag=HasLanded()?SagCm:bReleased?SagCm*.25f:0.f;
    if (bReeling && GetOwner())
    {
        const AActor& Angler=*GetOwner();
        const FVector Display=Angler.GetActorLocation()+Angler.GetActorForwardVector()*94.
            + Angler.GetActorRightVector()*29.+FVector::UpVector*42.;
        const double Travel=FMath::SmoothStep(.02,.78,double(ReelProgress));
        End=FMath::Lerp(End,Display,Travel)+FVector::UpVector*(FMath::Sin(Travel*UE_DOUBLE_PI)*112.);
        Sag=FMath::Lerp(1.f,8.f,ReelProgress);
        if (HookedFishMesh->GetSkeletalMeshAsset())
        {
            const double Swing=FMath::Sin(ReelProgress*37.)*FMath::Lerp(.24,.07,double(ReelProgress));
            const FQuat Direction=FQuat(FVector::UpVector,Angler.GetActorRotation().Yaw*UE_DOUBLE_PI/180.+.7+Swing)
                * FQuat(FVector::RightVector,Swing)*FQuat::FindBetweenNormals(FishHeadDirection,FVector::UpVector);
            const FVector Hook=End-FVector(0,0,FloatDiameterCm*.68);
            HookedFishMesh->SetWorldLocationAndRotation(Hook-Direction.RotateVector(FishMouth*FishScale),Direction);
        }
    }
    auto Position=[&](float Alpha){return FMath::Lerp(Start,End,Alpha)-FVector(0,0,4*Sag*Alpha*(1-Alpha));};
    for(int32 Index=0;Index<Segments.Num();++Index)
    {
        const FVector A=Position(float(Index)/Segments.Num()),B=Position(float(Index+1)/Segments.Num());
        Segments[Index]->SetWorldLocationAndRotation((A+B)*.5f,FRotationMatrix::MakeFromZ(B-A).Rotator());
        Segments[Index]->SetWorldScale3D(FVector(LineRadiusCm/50,LineRadiusCm/50,(B-A).Size()/100));
    }
    FloatMesh->SetWorldLocation(End);
    FloatMesh->SetWorldScale3D(FVector(FloatDiameterCm/100));
}
