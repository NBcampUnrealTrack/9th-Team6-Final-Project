// 왕도에 배치한 문 오브젝트와 열고 닫는 상호작용을 구현합니다.
// 플레이어가 가까이 왔을 때 문 상태와 이동·충돌에 필요한 부분을 함께 관리합니다.

#include "World/Structures/ICRoyalCityDoor.h"

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"

namespace
{
bool IsCharacterCapsule(const AActor* Actor, const UPrimitiveComponent* Component)
{
    const ACharacter* Character = Cast<ACharacter>(Actor);
    return Character && Component == Character->GetCapsuleComponent();
}
}

AICRoyalCityDoor::AICRoyalCityDoor()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Doorway"));
    Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
    Frame->SetupAttachment(RootComponent);
    Frame->SetCollisionProfileName(TEXT("NoCollision"));
    Frame->SetGenerateOverlapEvents(false);
    Frame->SetCanEverAffectNavigation(false);

    Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
    Hinge->SetupAttachment(RootComponent);
    Hinge->SetMobility(EComponentMobility::Movable);
    Leaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
    Leaf->SetupAttachment(Hinge);
    Leaf->SetMobility(EComponentMobility::Movable);
    Leaf->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Leaf->SetGenerateOverlapEvents(false);
    Leaf->SetCanEverAffectNavigation(false);

    Approach = CreateDefaultSubobject<UBoxComponent>(TEXT("Approach"));
    Approach->SetupAttachment(RootComponent);
    Approach->SetRelativeLocation(FVector(0.f, 0.f, 105.f));
    Approach->InitBoxExtent(FVector(75.f, 180.f, 110.f));
    Approach->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Approach->SetCollisionResponseToAllChannels(ECR_Ignore);
    Approach->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Approach->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Overlap); // NPC capsule channel
    Approach->SetGenerateOverlapEvents(true);
    Approach->SetCanEverAffectNavigation(false);
}

void AICRoyalCityDoor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Frame->SetStaticMesh(FrameMesh);
    Leaf->SetStaticMesh(DoorMesh);
    Hinge->SetRelativeLocation(FVector(-LeafHalfWidth, 0.f, 0.f));
    if (DoorMesh && FitLeafHeight > 0.f)
    {
        const FBox Bounds = DoorMesh->GetBoundingBox();
        const FVector Size = Bounds.GetSize().ComponentMax(FVector(1));
        const bool bWidthAlongX = Size.X >= Size.Y;
        const FQuat Turn = FRotator(0,bWidthAlongX ? 0.f : 90.f,0).Quaternion();
        const FVector Desired = bWidthAlongX ? FVector(LeafHalfWidth*2.f,7.f,FitLeafHeight) :
            FVector(7.f,LeafHalfWidth*2.f,FitLeafHeight);
        const FVector Scale = Desired/Size;
        const FBox Rotated = Bounds.TransformBy(FTransform(Turn,FVector::ZeroVector,Scale));
        Leaf->SetRelativeTransform(FTransform(Turn,FVector(-Rotated.Min.X,-Rotated.GetCenter().Y,-Rotated.Min.Z),Scale));
    }
}

void AICRoyalCityDoor::BeginPlay()
{
    Super::BeginPlay();
    // A streamed-out actor can be reused when its cell becomes visible again.
    Approach->OnComponentBeginOverlap.AddUniqueDynamic(this, &AICRoyalCityDoor::OnApproachBegin);
    Approach->OnComponentEndOverlap.AddUniqueDynamic(this, &AICRoyalCityDoor::OnApproachEnd);
    if (HasApproachingCharacter())
    {
        Open();
    }
}

void AICRoyalCityDoor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    GetWorldTimerManager().ClearTimer(CloseTimer);
    Approach->OnComponentBeginOverlap.RemoveDynamic(this, &AICRoyalCityDoor::OnApproachBegin);
    Approach->OnComponentEndOverlap.RemoveDynamic(this, &AICRoyalCityDoor::OnApproachEnd);
    Super::EndPlay(EndPlayReason);
}

void AICRoyalCityDoor::DestroyAttachedDoor(AActor*)
{
    Destroy();
}
void AICRoyalCityDoor::OnApproachBegin(UPrimitiveComponent*, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, int32, bool, const FHitResult&)
{
    if (IsCharacterCapsule(OtherActor, OtherComponent))
    {
        Open();
    }
}

void AICRoyalCityDoor::OnApproachEnd(UPrimitiveComponent*, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, int32)
{
    if (IsCharacterCapsule(OtherActor, OtherComponent))
    {
        GetWorldTimerManager().SetTimer(CloseTimer, this, &AICRoyalCityDoor::CloseIfClear, 0.35f, false);
    }
}

bool AICRoyalCityDoor::HasApproachingCharacter() const
{
    TArray<UPrimitiveComponent*> Overlaps;
    Approach->GetOverlappingComponents(Overlaps);
    return Overlaps.ContainsByPredicate([](const UPrimitiveComponent* Component)
    {
        return Component && IsCharacterCapsule(Component->GetOwner(), Component);
    });
}

void AICRoyalCityDoor::Open()
{
    GetWorldTimerManager().ClearTimer(CloseTimer);
    TargetAngle = bOpenInward ? -98.f : 98.f;
    Leaf->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetActorTickEnabled(true);
}

void AICRoyalCityDoor::CloseIfClear()
{
    if (!HasApproachingCharacter())
    {
        TargetAngle = 0.f;
        SetActorTickEnabled(true);
    }
}

void AICRoyalCityDoor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Current = Hinge->GetRelativeRotation().Yaw;
    const float Angle = FMath::FInterpConstantTo(Current, TargetAngle, DeltaSeconds, 270.f);
    Hinge->SetRelativeRotation(FRotator(0.f, Angle, 0.f));
    if (FMath::IsNearlyEqual(Angle, TargetAngle, 0.1f))
    {
        if (TargetAngle == 0.f)
        {
            Leaf->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        }
        SetActorTickEnabled(false);
    }
}
