#include "Codex/ICPetFence.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Animation/AnimationAsset.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Text/ICLocalization.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Enemy/ICMonsterPresentation.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "UI/Codex/ICPetActivitiesWidget.h"
#include "UI/Framework/ICText.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"

namespace
{
constexpr double RanchDepth = 1200;
constexpr double RanchHalfWidth = 400;
constexpr int32 RanchSlots = UICPetActivitySubsystem::OwnedLimit;
}

AICPetFence::AICPetFence()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    auto* Frame = CreateDefaultSubobject<USceneComponent>(TEXT("FenceFrame"));
    Shape->SetupAttachment(Frame);
    SetRootComponent(Frame);
    Shape->SetCollisionProfileName(TEXT("BlockAll"));
    Label->SetVisibility(false);
}

FGuid AICPetFence::StarterRanchID()
{
    return FGuid(0xBF40E401, 0xC4C945E9, 0xBC0627CE, 0x6B9DBC10);
}

bool AICPetFence::IsBreedingFence(const FICHouseBuildState& House, FGuid ID)
{
    if (ID == StarterRanchID() || House.LegacyRanchFences.Contains(ID)) return true;
    const auto* Piece = House.Find(ID);
    return Piece && Piece->Kind == EICHousePiece::PetFence;
}

FText AICPetFence::GetInteractionText() const
{
    return ICText::Get(TEXT("PetRanchOpen"));
}

void AICPetFence::BeginPlay()
{
    Super::BeginPlay();
    if (PieceID == StarterRanchID())
        if (auto* Game = GetGameInstance())
            Game->GetSubsystem<UICWorldStateSubsystem>()->OnWorldRestored.AddUniqueDynamic(this, &ThisClass::OnRanchStateRestored);
    RefreshPets();
    GetWorldTimerManager().SetTimer(RefreshTimer, this, &ThisClass::RefreshPets, 1.f, true, .25f);
}

void AICPetFence::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearTimer(RefreshTimer);
    if (auto* Game = GetGameInstance())
        if (auto* State = Game->GetSubsystem<UICWorldStateSubsystem>())
            State->OnWorldRestored.RemoveDynamic(this, &ThisClass::OnRanchStateRestored);
    Super::EndPlay(Reason);
}

void AICPetFence::OnRanchStateRestored()
{
    // An older slot can reuse individual IDs for different pets.
    RoamingPets.Reset();
    for (const auto& Visual : Visuals) if (Visual) Visual->SetVisibility(false);
    RefreshRanchPets();
}

void AICPetFence::PresentPet(int32 Slot, const FICMonsterRow* Pet)
{
    if (!Visuals.IsValidIndex(Slot)) Visuals.SetNum(Slot + 1);
    auto& VisualPtr = Visuals[Slot];
    auto* Type = Pet ? Pet->PawnClass.LoadSynchronous() : nullptr;
    const auto* Character = Type ? Cast<ACharacter>(Type->GetDefaultObject()) : nullptr;
    const auto* Source = Character ? Character->GetMesh() : nullptr;
    auto* Mesh = Pet ? Pet->Mesh.LoadSynchronous() : nullptr;
    if (!Mesh && Source) Mesh = Source->GetSkeletalMeshAsset();
    if (!Mesh)
    {
        if (VisualPtr) VisualPtr->SetVisibility(false);
        return;
    }
    if (!VisualPtr)
    {
        VisualPtr = NewObject<USkeletalMeshComponent>(this);
        AddInstanceComponent(VisualPtr);
        VisualPtr->SetupAttachment(GetRootComponent());
        VisualPtr->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        VisualPtr->SetCanEverAffectNavigation(false);
        VisualPtr->RegisterComponent();
    }
    auto* Visual = VisualPtr.Get();
    Visual->EmptyOverrideMaterials();
    Visual->SetSkeletalMesh(Mesh);
    Visual->SetRelativeScale3D(FVector::OneVector);
    Visual->SetRelativeLocation(Slot == 2 ? FVector(-65, 0, 3) : FVector(48, Slot == 0 ? -80 : 80, 3));
    Visual->SetRelativeRotation(FRotator(0, Slot == 0 ? 25 : -25, 0));
    if (Source)
        {
            Visual->AddRelativeRotation(Source->GetRelativeRotation());
            if (Mesh == Source->GetSkeletalMeshAsset() || Pet->Kind == EICMonsterKind::Normal)
                for (int32 Index = 0; Index < Source->GetNumMaterials(); ++Index) Visual->SetMaterial(Index, Source->GetMaterial(Index));
        }
    if (Pet->Kind == EICMonsterKind::Normal) ICMonsterPresentation::ApplyMaterialOverrides(*Visual, *Pet);
    if (auto* Animation = Pet->IdleAnimation.LoadSynchronous()) Visual->PlayAnimation(Animation, true);
    ICMonsterPresentation::FitHeight(Visual, PieceID == StarterRanchID() ? 88. : Slot == 2 ? 62. : 98.);
    ICMonsterPresentation::SetFeetHeight(Visual, GetActorLocation().Z + 3);
    Visual->SetVisibility(true);
}

void AICPetFence::RefreshPets()
{
    if (PieceID == StarterRanchID())
    {
        RefreshRanchPets();
        return;
    }
    auto* Game = GetGameInstance();
    if (!Game) return;
    auto* Activity = Game->GetSubsystem<UICPetActivitySubsystem>();
    const auto& State = Game->GetSubsystem<UICWorldStateSubsystem>()->GetCodexState();
    const auto* Job = State.Breeding.Find(PieceID);
    const int32* CaredFor = State.FenceCarePets.Find(PieceID);
    const auto* Codex = Game->GetSubsystem<UICCodexSubsystem>();
    const int32 A = Job ? Job->ParentA : CaredFor && Codex->IsPetUnlocked(*CaredFor) ? *CaredFor : INDEX_NONE;
    const int32 B = Job ? Job->ParentB : INDEX_NONE;
    const bool bReady = Job && Activity->BreedReady(*Job);
    if (A != ShownA || B != ShownB)
    {
        PresentPet(0, Codex->FindPet(A));
        PresentPet(1, Codex->FindPet(B));
        if (A != INDEX_NONE && Visuals[0]) Activity->ApplyAppearance(*Visuals[0], A);
        if (B != INDEX_NONE && Visuals[1]) Activity->ApplyAppearance(*Visuals[1], B);
        ShownA = A;
        ShownB = B;
    }
    if (bShownHatch == bReady) return;
    bShownHatch = bReady;
    if (!bReady) { PresentPet(2, nullptr); return; }
    FICDefinitionResult Result;
    const auto* Template = Game->GetSubsystem<UICDefinitionSubsystem>()->Find<FICMonsterRow>(Job->Pending.Monster, Result);
    if (!Template) return;
    FICMonsterRow Hatch = *Template;
    Activity->BuildIndividual(Job->Pending, Hatch);
    PresentPet(2, &Hatch);
    if (Visuals[2]) Activity->ApplyAppearance(*Visuals[2], Job->Pending);
}

double AICPetFence::GroundHeight(FVector Local) const
{
    const FVector World = GetActorTransform().TransformPosition(FVector(Local.X, Local.Y, 0));
    FHitResult Hit;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(PetRanchGround), false, this);
    if (GetWorld()->LineTraceSingleByObjectType(Hit, World + FVector(0, 0, 100), World - FVector(0, 0, 260),
        FCollisionObjectQueryParams(ECC_WorldStatic), Query)) return Hit.ImpactPoint.Z;
    return World.Z;
}

void AICPetFence::SetStarterRanchMesh(UStaticMesh* Mesh)
{
    if (!Mesh) return;
    PieceID = StarterRanchID();
    const FBox Bounds = Mesh->GetBoundingBox();
    const FVector Size = Bounds.GetSize().ComponentMax(FVector(1));
    const bool bAlongX = Size.X >= Size.Y;
    const FVector Pivot(Bounds.GetCenter().X, Bounds.GetCenter().Y, Bounds.Min.Z);
    const auto AddSide = [this, Mesh, Size, Pivot, bAlongX](FVector Start, FVector End, int32 Sections)
    {
        const FVector Span = (End - Start) / Sections;
        const double Length = Span.Size2D();
        const FRotator Direction(0, Span.Rotation().Yaw + (bAlongX ? 0 : -90), 0);
        const FVector Scale = (bAlongX ? FVector(Length + 2, 21, 105) : FVector(21, Length + 2, 105)) / Size;
        for (int32 Index = 0; Index < Sections; ++Index)
        {
            FVector Location = Start + Span * (Index + .5);
            const double Ground = GroundHeight(Location);
            Location.Z = Ground - GetActorLocation().Z;
            auto* Panel = NewObject<UStaticMeshComponent>(this);
            AddInstanceComponent(Panel);
            Panel->SetupAttachment(GetRootComponent());
            Panel->SetStaticMesh(Mesh);
            Panel->SetRelativeTransform(FTransform(Direction, Location - Direction.RotateVector(Pivot * Scale), Scale));
            Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Panel->SetCanEverAffectNavigation(false);
            Panel->RegisterComponent();

            auto* Barrier = NewObject<UBoxComponent>(this);
            AddInstanceComponent(Barrier);
            Barrier->SetupAttachment(GetRootComponent());
            Barrier->SetRelativeLocation(Location + FVector(0, 0, 33));
            Barrier->SetRelativeRotation(FRotator(0, Span.Rotation().Yaw, 0));
            Barrier->SetBoxExtent(FVector(Length / 2 + 2, 10, 73));
            Barrier->SetCollisionProfileName(TEXT("BlockAll"));
            Barrier->SetCanEverAffectNavigation(false);
            Barrier->RegisterComponent();
        }
    };
    AddSide(FVector(0, -RanchHalfWidth, 0), FVector(RanchDepth, -RanchHalfWidth, 0), 6);
    AddSide(FVector(0, RanchHalfWidth, 0), FVector(RanchDepth, RanchHalfWidth, 0), 6);
    AddSide(FVector(0, -RanchHalfWidth, 0), FVector(0, RanchHalfWidth, 0), 4);
    AddSide(FVector(RanchDepth, -RanchHalfWidth, 0), FVector(RanchDepth, RanchHalfWidth, 0), 4);
}

void AICPetFence::RefreshRanchPets()
{
    auto* Game = GetGameInstance();
    if (!Game) return;
    auto* Activity = Game->GetSubsystem<UICPetActivitySubsystem>();
    auto* Codex = Game->GetSubsystem<UICCodexSubsystem>();
    const auto& State = Game->GetSubsystem<UICWorldStateSubsystem>()->GetCodexState();
    auto IDs = Activity->OwnedPets();
    IDs.RemoveAll([&State](int32 ID)
    {
        if (State.Tracking.ID.IsValid() && State.Tracking.Pet == ID) return true;
        if (State.FarmPet == ID) return true;
        for (const auto& Equipped : State.CharacterPets)
            if (Equipped.Value == ID) return true;
        for (const auto& Job : State.Breeding)
            if (Job.Key != StarterRanchID() && (Job.Value.ParentA == ID || Job.Value.ParentB == ID)) return true;
        return false;
    });
    RoamingPets.SetNum(RanchSlots);
    IdleAnimations.SetNum(RanchSlots);
    MoveAnimations.SetNum(RanchSlots);
    for (int32 Index = 0; Index < RanchSlots; ++Index)
    {
        auto& Pet = RoamingPets[Index];
        const int32 ID = IDs.IsValidIndex(Index) ? IDs[Index] : INDEX_NONE;
        if (Pet.ID == ID) continue;
        const auto* Definition = Codex->FindPet(ID);
        PresentPet(Index, Definition);
        Pet.ID = ID;
        if (!Definition || !Visuals[Index] || !Visuals[Index]->IsVisible()) continue;
        auto* Visual = Visuals[Index].Get();
        Activity->ApplyAppearance(*Visual, ID);
        IdleAnimations[Index] = Definition->IdleAnimation.LoadSynchronous();
        MoveAnimations[Index] = Definition->MoveAnimation.LoadSynchronous();
        Pet.MeshRotation = Visual->GetRelativeRotation() - FRotator(0, Index == 0 ? 25 : -25, 0);
        Pet.Position = FVector(130 + (Index % 5) * 223, Index < 5 ? -172 : 172, 0);
        Pet.Target = Pet.Position;
        Pet.Wait = FMath::FRandRange(.05f, 1.1f);
        Pet.bWalking = false;
        Visual->SetRelativeLocation(Pet.Position);
        ICMonsterPresentation::SetFeetHeight(Visual, GroundHeight(Pet.Position) + 2);
    }
    SetActorTickEnabled(!IDs.IsEmpty());
}

void AICPetFence::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    for (int32 Index = 0; Index < RoamingPets.Num(); ++Index)
    {
        auto& Pet = RoamingPets[Index];
        if (Pet.ID == INDEX_NONE || !Visuals.IsValidIndex(Index) || !Visuals[Index] || !Visuals[Index]->IsVisible()) continue;
        auto* Visual = Visuals[Index].Get();
        if (Pet.Wait > 0)
        {
            Pet.Wait -= DeltaSeconds;
            if (Pet.Wait > 0) continue;
            // Give each pet its own section of the pen so all ten can move without stacking.
            const double Center = 130 + (Index % 5) * 223;
            Pet.Target = FVector(Center + FMath::FRandRange(-75., 75.),
                (Index < 5 ? -172. : 172.) + FMath::FRandRange(-105., 105.), 0);
            Pet.bWalking = true;
            if (auto* Animation = MoveAnimations[Index] ? MoveAnimations[Index].Get() : IdleAnimations[Index].Get())
                Visual->PlayAnimation(Animation, true);
        }
        const FVector Direction = (Pet.Target - Pet.Position).GetSafeNormal2D();
        Pet.Position = FMath::VInterpConstantTo(Pet.Position, Pet.Target, DeltaSeconds, 60.f);
        Visual->SetRelativeRotation(FMath::RInterpTo(Visual->GetRelativeRotation(), Pet.MeshRotation + Direction.Rotation(), DeltaSeconds, 8.f));
        Visual->SetRelativeLocation(Pet.Position);
        ICMonsterPresentation::SetFeetHeight(Visual, GroundHeight(Pet.Position) + 2);
        if (Pet.bWalking && FVector::DistSquared2D(Pet.Position, Pet.Target) < 4)
        {
            Pet.bWalking = false;
            Pet.Wait = FMath::FRandRange(.55f, 2.5f);
            if (auto* Animation = IdleAnimations[Index].Get()) Visual->PlayAnimation(Animation, true);
        }
    }
}

void AICPetFence::SetFenceMesh(UStaticMesh* Mesh)
{
    if (!Mesh) return;
    const FBox Box = Mesh->GetBoundingBox();
    const FVector Bounds = Box.GetSize().ComponentMax(FVector(1));
    const bool bAxisX = Bounds.X > Bounds.Y;
    const FVector Scale = (bAxisX ? FVector(330, 20, 80) : FVector(20, 330, 80)) / Bounds;
    const FVector Pivot(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z);
    for (int32 Side = 0; Side < 3; ++Side)
    {
        auto* Panel = Side == 0 ? Shape.Get() : NewObject<UStaticMeshComponent>(this);
        if (Side != 0)
        {
            AddInstanceComponent(Panel);
            Panel->SetupAttachment(GetRootComponent());
        }
        const FRotator Direction(0, Side * 90, 0);
        const FRotator Rotation(0, Direction.Yaw + (bAxisX ? 0 : 90), 0);
        Panel->SetStaticMesh(Mesh);
        Panel->SetRelativeTransform(FTransform(Rotation,
            Direction.RotateVector(FVector(0, 162, 0)) - Rotation.RotateVector(Pivot * Scale), Scale));
        Panel->SetCollisionProfileName(TEXT("BlockAll"));
        if (Side != 0) Panel->RegisterComponent();
    }
}

FVector AICPetFence::GetInteractionPoint(const FVector& PlayerLocation) const
{
    if (PieceID != StarterRanchID()) return GetActorLocation();
    const FTransform Transform = GetActorTransform();
    const FVector Local = Transform.InverseTransformPosition(PlayerLocation);
    const FVector Sides[] =
    {
        {0, FMath::Clamp(Local.Y, -RanchHalfWidth, RanchHalfWidth), 0},
        {RanchDepth, FMath::Clamp(Local.Y, -RanchHalfWidth, RanchHalfWidth), 0},
        {FMath::Clamp(Local.X, 0., RanchDepth), -RanchHalfWidth, 0},
        {FMath::Clamp(Local.X, 0., RanchDepth), RanchHalfWidth, 0},
    };
    FVector Closest = Sides[0];
    for (const FVector& Side : Sides)
        if (FVector::DistSquared2D(Local, Side) < FVector::DistSquared2D(Local, Closest)) Closest = Side;
    FVector Point = Transform.TransformPosition(Closest);
    Point.Z = GroundHeight(Closest) + 70.;
    return Point;
}

bool AICPetFence::CanUse(const AICPlayerController* Controller) const
{
    return Controller && Controller->bCreated && Controller->Menu.IsEmpty() && PieceID.IsValid() &&
        !Controller->bInCombat && !Controller->bInDialogue && !Controller->bInEvent && Controller->GetPawn() &&
        FVector::DistSquared(Controller->GetPawn()->GetActorLocation(),
            GetInteractionPoint(Controller->GetPawn()->GetActorLocation())) <= FMath::Square(350.);
}

bool AICPetFence::TryInteract_Implementation(AICPlayerController* Controller)
{
    if (!CanUse(Controller)) return false;
    auto* UI = Controller->GetLocalPlayer() ? Controller->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>() : nullptr;
    if (!UI) return false;
    const EICPetPanel Page = PieceID == StarterRanchID() ? EICPetPanel::Equipment : EICPetPanel::Breeding;
    auto* Widget = UICPetActivitiesWidget::Create(Controller, Page);
    if (!Widget) return false;
    Widget->SetFence(PieceID);
    return UI->OpenScreen(Widget, true, 250);
}
