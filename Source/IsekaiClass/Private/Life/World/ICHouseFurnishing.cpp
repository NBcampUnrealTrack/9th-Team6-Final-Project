// 플레이어가 집에 놓은 가구의 설치·표시·상호작용을 다룹니다.
// 저장된 품목과 위치를 실제 맵 오브젝트로 연결하는 코드입니다.

#include "Life/World/ICHouseFurnishing.h"

#include "Animation/AnimMontage.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/SkeletalMesh.h"
#include "Life/World/ICPlayerHouse.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Materials/MaterialInterface.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "TimerManager.h"

namespace
{
FText HouseText(const TCHAR* Key)
{
    return FText::FromStringTable(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.ST_IC_UI"), Key);
}

bool IsLight(EICHousePiece Kind)
{
    FICHousePiece Piece;
    Piece.Kind = Kind;
    return Piece.IsLight();
}
}

AICHouseFurnishing::AICHouseFurnishing()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    auto* Anchor = CreateDefaultSubobject<USceneComponent>(TEXT("InstallationRoot"));
    SetRootComponent(Anchor);
    Shape->SetupAttachment(Anchor);
    Label->SetVisibility(false);
}

bool AICHouseFurnishing::Supports(EICHousePiece Value)
{
    switch (Value)
    {
        case EICHousePiece::Window:
        case EICHousePiece::Dresser:
        case EICHousePiece::Bookcase:
        case EICHousePiece::Wardrobe:
        case EICHousePiece::Desk:
        case EICHousePiece::Curtain:
        case EICHousePiece::Decor:
        case EICHousePiece::Lamp:
        case EICHousePiece::WallLamp:
        case EICHousePiece::CeilingLamp:
        case EICHousePiece::Doll:
        case EICHousePiece::Bath: return true;
        default: return false;
    }
}

void AICHouseFurnishing::Configure(const FICHousePiece& Piece, const FTransform& Placement, const FTransform& Appearance)
{
    Kind = Piece.Kind;
    PieceID = Piece.ID;
    PlacementPose = Placement;
    InstalledPose = Appearance;
    if (IsLight(Kind))
    {
        bOn = !Piece.bLightOff;
        Light = NewObject<UPointLightComponent>(this);
        AddInstanceComponent(Light);
        Light->SetupAttachment(Shape);
        Light->SetAbsolute(false,false,true);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensity(680.f);
        Light->SetAttenuationRadius(570.f);
        Light->SetCastShadows(false);
        Light->SetLightColor(FLinearColor(1.f,.72f,.39f));
        Light->RegisterComponent();
        const FVector Offset = Kind == EICHousePiece::CeilingLamp ? FVector(0,0,-40) :
            Kind == EICHousePiece::WallLamp ? FVector(0,0,32) - Placement.GetRotation().GetForwardVector()*22 :
            FVector(0,0,130);
        Light->SetWorldLocation(Placement.GetLocation()+Offset);
        Light->SetVisibility(bOn);
    }
    if (Kind == EICHousePiece::Bath)
    {
        auto* Material = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Materials/Water/MaterialInstances/MI_Water_Pool1.MI_Water_Pool1"));
        auto* Surface = NewObject<UStaticMeshComponent>(this);
        AddInstanceComponent(Surface);
        Surface->SetupAttachment(Shape);
        Surface->SetAbsolute(false,false,true);
        Surface->SetMobility(EComponentMobility::Movable);
        Surface->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
        Surface->SetMaterial(0,Material);
        Surface->SetCollisionProfileName(TEXT("NoCollision"));
        Surface->SetCastShadow(false);
        Surface->RegisterComponent();
        const FVector Fit = Shape->GetStaticMesh()->GetBoundingBox().GetSize()*Appearance.GetScale3D();
        Surface->SetWorldTransform(FTransform(Appearance.GetRotation(),Placement.GetLocation()+FVector(0,0,Fit.Z*.67),
            FVector(Fit.X*.67/100.,Fit.Y*.63/100.,.012)));
    }
}

FText AICHouseFurnishing::GetInteractionText() const
{
    if (IsLight(Kind)) return HouseText(bOn ? TEXT("HouseUseLampOff") : TEXT("HouseUseLampOn"));
    switch (Kind)
    {
        case EICHousePiece::Window: return HouseText(bOn ? TEXT("HouseUseWindowClose") : TEXT("HouseUseWindowOpen"));
        case EICHousePiece::Curtain: return HouseText(bOn ? TEXT("HouseUseCurtainClose") : TEXT("HouseUseCurtainOpen"));
        case EICHousePiece::Desk:
        case EICHousePiece::Bookcase: return HouseText(TEXT("HouseUseRead"));
        case EICHousePiece::Wardrobe: return HouseText(TEXT("HouseUseWardrobe"));
        case EICHousePiece::Dresser: return HouseText(TEXT("HouseUseDresser"));
        case EICHousePiece::Bath: return HouseText(TEXT("HouseUseWash"));
        default: return HouseText(TEXT("HouseUseInspect"));
    }
}

FName AICHouseFurnishing::MotionName() const
{
    if (Kind == EICHousePiece::Wardrobe || Kind == EICHousePiece::Dresser) return TEXT("ReachLow");
    if (Kind == EICHousePiece::Desk || Kind == EICHousePiece::Bookcase) return TEXT("Read");
    if (Kind == EICHousePiece::Curtain || Kind == EICHousePiece::Window) return TEXT("Slide");
    if (Kind == EICHousePiece::Bath) return TEXT("Wash");
    if (IsLight(Kind)) return TEXT("Switch");
    return TEXT("Observe");
}

bool AICHouseFurnishing::TryInteract_Implementation(AICPlayerController* Controller)
{
    auto* Player = Controller ? Cast<AICPlayerCharacter>(Controller->GetPawn()) : nullptr;
    if (!Player || !Player->LifeActions || User.IsValid() || Controller->IsDead() || Controller->bInCombat || Controller->bInDialogue)
        return false;
    const USkeletalMesh* Mesh = Player->GetMesh()->GetSkeletalMeshAsset();
    if (!Mesh) return false;
    const bool bMale = Mesh->GetPathName().Contains(TEXT("/Male/"));
    const auto LoadMotion = [this](bool bUseMale)
    {
        const TCHAR* Gender = bUseMale ? TEXT("Male") : TEXT("Female");
        const TCHAR* Code = bUseMale ? TEXT("M") : TEXT("F");
        const FString Base = FString::Printf(TEXT("/Game/IsekaiClass/Animation/Player/Main%s/LifeAnim/"),Gender);
        const FString Name = FString::Printf(TEXT("AM_House_%s_%s"),*MotionName().ToString(),Code);
        return LoadObject<UAnimMontage>(nullptr,*(Base+Name+TEXT(".")+Name));
    };
    auto* Montage = LoadMotion(bMale);
    if (!Montage || Montage->GetSkeleton()!=Mesh->GetSkeleton()) Montage = LoadMotion(!bMale);
    if (Montage && Montage->GetSkeleton()!=Mesh->GetSkeleton()) Montage = nullptr;
    if (!Montage || !Player->LifeActions->BeginWork(EICLifeActivity::Gathering,nullptr,this,Montage))
        return false;
    User = Player;
    const float Duration = Montage->GetPlayLength();
    GetWorldTimerManager().SetTimer(ContactTimer,this,&AICHouseFurnishing::ApplyInteraction,Duration*.52f,false);
    GetWorldTimerManager().SetTimer(FinishTimer,this,&AICHouseFurnishing::FinishInteraction,Duration,false);
    return true;
}

void AICHouseFurnishing::ApplyInteraction()
{
    if (!User.IsValid() || !User->LifeActions || !User->LifeActions->IsWorking()) return;
    if (IsLight(Kind))
    {
        auto* House = Cast<AICPlayerHouse>(GetOwner());
        auto* Controller = Cast<AICPlayerController>(User->GetController());
        if (!House || !Controller || !House->SetLightEnabled(PieceID, !bOn, *Controller)) return;
        bOn = !bOn;
        if (Light) Light->SetVisibility(bOn);
        return;
    }
    if (Kind == EICHousePiece::Desk || Kind == EICHousePiece::Bookcase)
    {
        static const TCHAR* BookPath = TEXT("/Game/IsekaiClass/World/SampleLevel/Fantastic_Dungeon_Pack/meshes/props/small_deco/SM_PROP_book_dungeon_06.SM_PROP_book_dungeon_06");
        auto* Book = LoadObject<UStaticMesh>(nullptr,BookPath);
        if (!Book) return;
        auto* Prop = GetWorld()->SpawnActor<AStaticMeshActor>();
        if (!Prop) return;
        auto* Geometry = Prop->GetStaticMeshComponent();
        Geometry->SetMobility(EComponentMobility::Movable);
        Geometry->SetStaticMesh(Book);
        Geometry->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        const FName Hand(TEXT("J_Bip_R_Hand"));
        const FVector Extent = Book->GetBoundingBox().GetSize();
        const double Scale = 32./FMath::Max(1.,FMath::Max(Extent.X,Extent.Y));
        Prop->AttachToComponent(User->GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,Hand);
        Prop->SetActorRelativeTransform(FTransform(FRotator(-17,14,92),FVector(-2,6,3),FVector(Scale)));
        BookInHand = Prop;
        return;
    }
    if (Kind == EICHousePiece::Window || Kind == EICHousePiece::Curtain || Kind == EICHousePiece::Doll)
    {
        MoveStart = bOn ? 1.f : 0.f;
        bOn = Kind != EICHousePiece::Doll && !bOn;
        MoveEnd = bOn ? 1.f : 0.f;
        MoveProgress = 0.f;
        SetActorTickEnabled(true);
    }
}

void AICHouseFurnishing::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    MoveProgress = FMath::Clamp(MoveProgress + DeltaTime / .55f,0.f,1.f);
    const float Alpha = FMath::InterpEaseInOut(MoveStart,MoveEnd,MoveProgress,2.f);
    FTransform Pose = InstalledPose;
    const FVector Right = PlacementPose.GetRotation().GetRightVector();
    if (Kind == EICHousePiece::Window)
    {
        const FVector Hinge = PlacementPose.GetLocation() - Right*70.;
        const FQuat Rotation(FVector::UpVector,FMath::DegreesToRadians(58.*Alpha));
        Pose.SetLocation(Hinge+Rotation.RotateVector(InstalledPose.GetLocation()-Hinge));
        Pose.SetRotation(Rotation*InstalledPose.GetRotation());
    }
    else if (Kind == EICHousePiece::Curtain)
    {
        const FVector Bounds = Shape->GetStaticMesh()->GetBoundingBox().GetSize();
        FVector Scale = InstalledPose.GetScale3D();
        (Bounds.X > Bounds.Y ? Scale.X : Scale.Y) *= FMath::Lerp(1.,.47,double(Alpha));
        Pose.SetScale3D(Scale);
        Pose.AddToTranslation(Right*47.*Alpha);
    }
    else
        Pose.AddToTranslation(FVector(0,0,FMath::Sin(PI*MoveProgress)*4.));
    Shape->SetWorldTransform(Pose);
    if (MoveProgress >= 1.f) SetActorTickEnabled(false);
}

void AICHouseFurnishing::FinishInteraction()
{
    if (BookInHand) BookInHand->Destroy();
    BookInHand = nullptr;
    auto* Player = User.Get();
    User.Reset();
    if (!Player || !Player->LifeActions || !Player->LifeActions->IsWorking()) return;
    Player->LifeActions->EndWork();
    if (auto* Controller = Cast<AICPlayerController>(Player->GetController()))
    {
        if (Kind == EICHousePiece::Wardrobe) Controller->SetMenu(TEXT("Inventory"));
        if (Kind == EICHousePiece::Dresser) Controller->OpenContainer(NAME_None,true,true);
    }
}

void AICHouseFurnishing::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearAllTimersForObject(this);
    if (BookInHand) BookInHand->Destroy();
    BookInHand = nullptr;
    if (User.IsValid() && User->LifeActions && User->LifeActions->IsWorking()) User->LifeActions->EndWork();
    User.Reset();
    Super::EndPlay(Reason);
}
