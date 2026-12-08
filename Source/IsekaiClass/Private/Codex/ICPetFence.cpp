#include "Codex/ICPetFence.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Components/SkeletalMeshComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Text/ICLocalization.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Enemy/ICMonsterPresentation.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "UI/Codex/ICPetActivitiesWidget.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"

AICPetFence::AICPetFence()
{
    InteractionText = NSLOCTEXT("ICPets", "FenceInteract", "펫 울타리 열기");
    auto* Frame = CreateDefaultSubobject<USceneComponent>(TEXT("FenceFrame"));
    Shape->SetupAttachment(Frame);
    SetRootComponent(Frame);
    Shape->SetCollisionProfileName(TEXT("BlockAll"));
    Label->SetVisibility(false);
}

void AICPetFence::BeginPlay()
{
    Super::BeginPlay();
    GetWorldTimerManager().SetTimer(RefreshTimer, this, &ThisClass::RefreshPets, 1.f, true, .25f);
}

void AICPetFence::PresentPet(int32 Slot, const FICMonsterRow* Pet)
{
    if (!Visuals.IsValidIndex(Slot)) Visuals.SetNum(3);
    auto& VisualPtr = Visuals[Slot];
    auto* Mesh = Pet ? Pet->Mesh.LoadSynchronous() : nullptr;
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
    if (auto* Class = Pet->PawnClass.LoadSynchronous())
        if (auto* Character = Cast<ACharacter>(Class->GetDefaultObject()))
        {
            const auto* Source = Character->GetMesh();
            Visual->AddRelativeRotation(Source->GetRelativeRotation());
            if (Mesh == Source->GetSkeletalMeshAsset() || Pet->Kind == EICMonsterKind::Normal)
                for (int32 Index = 0; Index < Source->GetNumMaterials(); ++Index) Visual->SetMaterial(Index, Source->GetMaterial(Index));
        }
    if (Pet->Kind == EICMonsterKind::Normal) ICMonsterPresentation::ApplyMaterialOverrides(*Visual, *Pet);
    if (auto* Animation = Pet->IdleAnimation.LoadSynchronous()) Visual->PlayAnimation(Animation, true);
    ICMonsterPresentation::FitHeight(Visual, Slot == 2 ? 62. : 98.);
    ICMonsterPresentation::SetFeetHeight(Visual, GetActorLocation().Z + 3);
    Visual->SetVisibility(true);
}

void AICPetFence::RefreshPets()
{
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

bool AICPetFence::TryInteract_Implementation(AICPlayerController* Controller)
{
    if (!Controller || !Controller->bCreated || !Controller->Menu.IsEmpty() || !PieceID.IsValid() ||
        Controller->bInCombat || Controller->bInDialogue || Controller->bInEvent) return false;
    auto* UI = Controller->GetLocalPlayer() ? Controller->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>() : nullptr;
    if (!UI) return false;
    auto* Widget = UICPetActivitiesWidget::Create(Controller, EICPetPanel::Breeding);
    if (!Widget) return false;
    Widget->SetFence(PieceID);
    return UI->OpenScreen(Widget, true, 250);
}
