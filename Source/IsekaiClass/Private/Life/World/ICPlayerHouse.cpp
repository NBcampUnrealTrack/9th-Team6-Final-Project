#include "Life/World/ICPlayerHouse.h"
#include "Codex/ICPetActivityRows.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Codex/ICPetFence.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Rewards/ICRewardRows.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Inventory/Rewards/ICRewardService.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Life/World/ICPlayerHomeActors.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Navigation/PathFollowingComponent.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "Time/ICTimeSubsystem.h"
#include "UObject/ConstructorHelpers.h"
#include "World/State/ICWorldStateSubsystem.h"

namespace
{
constexpr double Cell = FICHouseBuildState::CellSize;
constexpr double PlotWidth = Cell * FICHouseBuildState::GridWidth;
constexpr double PlotStartY = Cell * FICHouseBuildState::FirstRow;
constexpr double PlotEndY = Cell * FICHouseBuildState::LastRow;
constexpr double WallHeight = 270;
constexpr double BuildTraceRange = 15000;
constexpr double FarmWidthPerCell = Cell * .93;
constexpr double FarmActorHeight = 40;
constexpr double FarmSoilCenter = -16;
constexpr float PlotExpansionSeconds = .85f;
const FName HouseRegion(TEXT("PLAYER_HOUSE"));
const FName HouseAtlasRegion(TEXT("R01"));
const TCHAR* PreviewMaterialPath = TEXT("/Game/IsekaiClass/UI/Materials/M_IC_HousePreview.M_IC_HousePreview");

FName FarmPointID(FGuid ID)
{
    return FName(*FString::Printf(TEXT("HOUSE_FIELD_%s"), *ID.ToString(EGuidFormats::Digits)));
}

bool IsPawnInWay(UWorld& World, const FVector& Location, const FQuat& Rotation, FVector HalfExtent)
{
    FCollisionObjectQueryParams Objects(ECC_Pawn);
    Objects.AddObjectTypesToQuery(ECC_GameTraceChannel1);
    return World.OverlapAnyTestByObjectType(Location, Rotation, Objects, FCollisionShape::MakeBox(HalfExtent));
}
}

AICPlayerHouse::AICPlayerHouse()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    Action = TEXT("PlayerHouse");
    InteractionText = NSLOCTEXT("ICHouse", "Open", "플레이어 집 · 건축");
    Label->SetVisibility(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sign(
        TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Props/ExteriorProps/SM_Farm_Sign_01.SM_Farm_Sign_01"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Floor(
        TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Buildings/HouseModules/FloorsFoundations/SM_Farm_Floor_400x400_01.SM_Farm_Floor_400x400_01"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Wall(
        TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Buildings/HouseModules/Walls/SM_Farm_ExteriorWall_400x400_01.SM_Farm_ExteriorWall_400x400_01"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Doorway(
        TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Buildings/HouseModules/Greenhouse/SM_Farm_GlassModule_DoorFrame_01.SM_Farm_GlassModule_DoorFrame_01"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> OutlineMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialParameterCollection> PlotLandscape(
        TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld_sharedassets/MPC_IC_HousePlot.MPC_IC_HousePlot"));
    static ConstructorHelpers::FClassFinder<AICLifeObjectActor> Bed(TEXT("/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_Bed01"));
    static ConstructorHelpers::FClassFinder<AICLifeObjectActor> Chair(TEXT("/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_Chair"));
    static ConstructorHelpers::FClassFinder<AICLifeObjectActor> Kitchen(TEXT("/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_Kitchen"));
    static ConstructorHelpers::FClassFinder<AICFarmPlot> Farm(TEXT("/Game/IsekaiClass/Life/Farming/Blueprints/BP_IC_FarmPlot"));
    Shape->SetStaticMesh(Sign.Object);
    FloorMesh = Floor.Object;
    WallMesh = Wall.Object;
    DoorwayMesh = Doorway.Object;
    BedClass = Bed.Class;
    ChairClass = Chair.Class;
    KitchenClass = Kitchen.Class;
    FarmPlotClass = Farm.Class;
    PlotLandscapeParameters = PlotLandscape.Object;

    Ghost = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HousePlacementPreview"));
    Ghost->SetupAttachment(Shape);
    Ghost->SetAbsolute(true, true, true);
    Ghost->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Ghost->SetCanEverAffectNavigation(false);
    Ghost->SetCastShadow(false);
    Ghost->bDisallowNanite = true;
    Ghost->SetVisibility(false);

    const auto MakeEdges = [this](TArray<TObjectPtr<UStaticMeshComponent>>& Edges, const TCHAR* Prefix, int32 Count)
    {
        for (int32 Index = 0; Index < Count; ++Index)
        {
            auto* Edge = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("%s%d"), Prefix, Index));
            Edge->SetupAttachment(Shape);
            Edge->SetAbsolute(true, true, true);
            Edge->SetStaticMesh(OutlineMesh.Object);
            Edge->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Edge->SetCanEverAffectNavigation(false);
            Edge->SetCastShadow(false);
            Edge->bDisallowNanite = true;
            Edge->SetVisibility(false);
            Edges.Add(Edge);
        }
    };
    MakeEdges(FloorOutline, TEXT("BuildFloorEdge"), 4);
    MakeEdges(PlotOutline, TEXT("BuildPlotEdge"), 4);
}

UICWorldStateSubsystem* AICPlayerHouse::WorldState() const
{
    auto* GI = GetGameInstance();
    return GI ? GI->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
}

void AICPlayerHouse::BeginPlay()
{
    Super::BeginPlay();
    if (HousePoint && HousePoint != this)
    {
        HousePoint->SetActorHiddenInGame(true);
        HousePoint->SetActorEnableCollision(false);
    }
    if (auto* State = WorldState())
        State->OnWorldRestored.AddDynamic(this, &ThisClass::RestorePlot);
    RestorePlot();
    FWorldDelegates::LevelAddedToWorld.AddUObject(this, &ThisClass::FindPlotPlants);
    for (ULevel* Level : GetWorld()->GetLevels()) FindPlotPlants(Level, GetWorld());
}

void AICPlayerHouse::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* State = WorldState())
        State->OnWorldRestored.RemoveDynamic(this, &ThisClass::RestorePlot);
    FWorldDelegates::LevelAddedToWorld.RemoveAll(this);
    if (Reason == EEndPlayReason::Destroyed) UpdatePlotPlants(DisplayedBuildBounds, true);
    if (Reason == EEndPlayReason::Destroyed && PlotLandscapeParameters)
        if (auto* Parameters = GetWorld()->GetParameterCollectionInstance(PlotLandscapeParameters))
            Parameters->SetVectorParameterValue(TEXT("FullPlot"), FLinearColor(0, 0, 0, 0));
    Builder.Reset();
    for (const auto& Pair : Placed)
        if (IsValid(Pair.Value.Get()))
            Pair.Value->Destroy();
    Placed.Reset();
    Super::EndPlay(Reason);
}

bool AICPlayerHouse::TryInteract_Implementation(AICPlayerController* Controller)
{
    return Controller && Controller->OpenPlayerHouse(this);
}

const FICHouseBuildState* AICPlayerHouse::GetHouseState() const
{
    const auto* State = WorldState();
    return State ? &State->GetPlayerHouse() : nullptr;
}

int32 AICPlayerHouse::GetPlotTier() const
{
    const auto* State = GetHouseState();
    return State ? State->PlotTier : 1;
}

int32 AICPlayerHouse::GetDisplayedPlotTier() const
{
    return PreviewTier > 0 ? PreviewTier : GetPlotTier();
}

FIntRect AICPlayerHouse::GetBuildBounds() const
{
    return FICHouseBuildState::GetBuildBoundsForTier(GetPlotTier());
}

FBox2D AICPlayerHouse::GetPlotSizeCm(int32 Tier)
{
    const FIntRect Bounds = FICHouseBuildState::GetBuildBoundsForTier(Tier);
    return FBox2D(FVector2D(Bounds.Min) * Cell, FVector2D(Bounds.Max) * Cell);
}

bool AICPlayerHouse::AdvancePlotTier()
{
    auto* State = WorldState();
    if (!State || GetPlotTier() >= FICHouseBuildState::MaxPlotTier) return false;
    const FBox2D Previous = DisplayedBuildBounds.bIsValid ? DisplayedBuildBounds : GetPlotSizeCm(GetPlotTier());
    auto Next = State->GetPlayerHouse();
    ++Next.PlotTier;
    if (!State->SetPlayerHouse(Next)) return false;
    PreviewTier = 0;
    AnimatePlotDisplayFrom(Previous);
    return true;
}

bool AICPlayerHouse::PreviewPlotTier(AICPlayerController& Controller, int32 Tier)
{
    if (Builder.Get() != &Controller || Tier < 1 || Tier > FICHouseBuildState::MaxPlotTier ||
        GetDisplayedPlotTier() == Tier) return false;

    PreviewTier = Tier == GetPlotTier() ? 0 : Tier;
    AnimatePlotDisplayFrom(DisplayedBuildBounds);
    return true;
}

void AICPlayerHouse::AnimatePlotDisplayFrom(const FBox2D& Previous)
{
    ExpansionStart = Previous;
    ExpansionElapsed = 0;
    SetActorTickEnabled(true);
}

void AICPlayerHouse::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    ExpansionElapsed += DeltaSeconds;
    const FBox2D Target = GetPlotSizeCm(GetDisplayedPlotTier());
    const double Alpha = FMath::SmoothStep(0.0, double(PlotExpansionSeconds), double(ExpansionElapsed));
    UpdatePlotDisplay(FBox2D(FMath::Lerp(ExpansionStart.Min, Target.Min, Alpha), FMath::Lerp(ExpansionStart.Max, Target.Max, Alpha)));
    if (Alpha >= 1) SetActorTickEnabled(false);
}

void AICPlayerHouse::RestorePlot()
{
    ResetPlotDisplay();
    Rebuild();
}

void AICPlayerHouse::ResetPlotDisplay()
{
    PreviewTier = 0;
    SetActorTickEnabled(false);
    UpdatePlotDisplay(GetPlotSizeCm(GetPlotTier()));
}

FVector AICPlayerHouse::GridOrigin() const
{
    const AActor* Point = HousePoint ? HousePoint.Get() : this;
    return Point->GetActorLocation() + FRotator(0, Point->GetActorRotation().Yaw, 0).RotateVector(PlotOffset);
}

FVector AICPlayerHouse::PieceCenter(const FICHousePiece& Piece) const
{
    const FIntPoint Size = Piece.FootprintSize();
    return GetPlotTransform().TransformPosition(FVector((Piece.Cell.X + Size.X * .5) * Cell, (Piece.Cell.Y + Size.Y * .5) * Cell, 0));
}

FTransform AICPlayerHouse::GetPlotTransform() const
{
    return FTransform(FRotator(0, GetActorRotation().Yaw, 0), GridOrigin());
}

void AICPlayerHouse::UpdatePlotDisplay(const FBox2D& Bounds)
{
    DisplayedBuildBounds = Bounds;
    UpdatePlotPlants(Bounds);
    if (PlotLandscapeParameters)
        if (auto* Parameters = GetWorld()->GetParameterCollectionInstance(PlotLandscapeParameters))
        {
            const FTransform Plot = GetPlotTransform();
            const FVector Origin = Plot.GetLocation();
            const FVector Forward = Plot.GetUnitAxis(EAxis::X);
            Parameters->SetVectorParameterValue(TEXT("PlotFrame"), FLinearColor(float(Origin.X), float(Origin.Y), float(Forward.X), float(Forward.Y)));
            Parameters->SetVectorParameterValue(TEXT("FullPlot"), FLinearColor(0, float(PlotStartY), float(PlotWidth), float(PlotEndY)));
            Parameters->SetVectorParameterValue(TEXT("OpenPlot"), FLinearColor(float(Bounds.Min.X), float(Bounds.Min.Y), float(Bounds.Max.X), float(Bounds.Max.Y)));
        }
    if (Builder.IsValid()) ShowPlotOutline(Bounds);
}

void AICPlayerHouse::ShowPlotOutline(const FBox2D& Bounds)
{
    UMaterialInstanceDynamic* Glow = Cast<UMaterialInstanceDynamic>(PlotOutline[0]->GetMaterial(0));
    if (!Glow)
        if (auto* Material = LoadObject<UMaterialInterface>(nullptr, PreviewMaterialPath))
            Glow = UMaterialInstanceDynamic::Create(Material, this);
    if (Glow)
        Glow->SetVectorParameterValue(TEXT("Tint"), FLinearColor(1.5f, 1.12f, .32f));

    const FTransform Plot = GetPlotTransform();
    constexpr double Stroke = 135.0;
    for (int32 Index = 0; Index < PlotOutline.Num(); ++Index)
    {
        const bool bMaxX = (Index & 1) != 0;
        const bool bMaxY = (Index & 2) != 0;
        const bool bAlongX = bMaxX == bMaxY;
        FVector At(bMaxX ? Bounds.Max.X : Bounds.Min.X, bMaxY ? Bounds.Max.Y : Bounds.Min.Y, 2);
        if (bAlongX) At.X += (bMaxX ? -1 : 1) * Stroke / 2;
        else At.Y += (bMaxY ? -1 : 1) * Stroke / 2;
        const FVector Size = bAlongX ? FVector(Stroke, 5, 4) : FVector(5, Stroke, 4);
        auto* Edge = PlotOutline[Index].Get();
        if (Glow) Edge->SetMaterial(0, Glow);
        Edge->SetWorldTransform(FTransform(Plot.GetRotation(), Plot.TransformPosition(At), Size / 100));
        Edge->SetVisibility(true);
    }
}

bool AICPlayerHouse::IsInPlot(const FVector& Position, double Margin) const
{
    const FVector Local = FRotator(0, GetActorRotation().Yaw, 0).UnrotateVector(Position - GridOrigin());
    return Local.X >= -Margin && Local.Y >= PlotStartY - Margin && Local.X <= PlotWidth + Margin &&
        Local.Y <= PlotEndY + Margin && FMath::Abs(Local.Z) < 550;
}

bool AICPlayerHouse::BeginEditing(AICPlayerController& Controller)
{
    if (!GetHouseState() || !Controller.GetPawn() || Builder.IsValid())
        return false;
    Builder = &Controller;
    for (ULevel* Level : GetWorld()->GetLevels()) FindPlotPlants(Level, GetWorld());
    ShowPlotOutline(DisplayedBuildBounds);
    return true;
}

void AICPlayerHouse::EndEditing(AICPlayerController& Controller)
{
    if (Builder.Get() == &Controller)
    {
        Builder.Reset();
        if (PreviewTier > 0 || IsActorTickEnabled()) ResetPlotDisplay();
        for (UStaticMeshComponent* Edge : PlotOutline)
            Edge->SetVisibility(false);
        Preview(nullptr);
    }
}

bool AICPlayerHouse::TraceAim(const AICPlayerController& Controller, const FVector2D& Screen, FHitResult& Hit) const
{
    const APawn* Pawn = Controller.GetPawn();
    if (Builder.Get() != &Controller || !Pawn)
        return false;
    FVector Eye;
    FVector Direction;
    if (!Controller.DeprojectScreenPositionToWorld(Screen.X, Screen.Y, Eye, Direction))
        return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HouseAim), true, Pawn);
    // Keep character collision for placement checks and look past hidden characters for selection.
    const FVector End = Eye + Direction * BuildTraceRange;
    while (GetWorld()->LineTraceSingleByChannel(Hit, Eye, End, ECC_Visibility, Query))
    {
        const AActor* Actor = Hit.GetActor();
        const AActor* AttachedTo = Actor ? Actor->GetAttachParentActor() : nullptr;
        if (Actor && (Actor->IsA<AICNPCBase>() || AttachedTo == Pawn ||
            (AttachedTo && AttachedTo->IsA<AICNPCBase>())))
        {
            Query.AddIgnoredActor(Actor);
            continue;
        }
        return IsInPlot(Hit.ImpactPoint, 45);
    }
    return false;
}

bool AICPlayerHouse::AimPiece(AICPlayerController& Controller, const FVector2D& Screen, EICHousePiece Kind, uint8 Rotation, FICHousePiece& Out) const
{
    Out.Kind = Kind;
    Out.SetPlacementSize();
    Out.Rotation = Rotation % 4;
    const FTransform Plot = GetPlotTransform();
    FVector Point;
    if (Out.IsWall() || Kind == EICHousePiece::Bed)
    {
        // Use the floor plane so furniture and walls cannot intercept the placement cursor.
        FVector Eye, Direction;
        if (Builder.Get() != &Controller || !Controller.DeprojectScreenPositionToWorld(Screen.X, Screen.Y, Eye, Direction) ||
            Direction.Z >= -UE_SMALL_NUMBER)
            return false;
        const double Distance = (Plot.GetLocation().Z - Eye.Z) / Direction.Z;
        if (Distance < 0 || Distance > BuildTraceRange) return false;
        Point = Eye + Direction * Distance;
    }
    else
    {
        FHitResult Hit;
        if (!TraceAim(Controller, Screen, Hit) || Hit.ImpactNormal.Z < .6 || FMath::Abs(Hit.ImpactPoint.Z - Plot.GetLocation().Z) > 200)
            return false;
        Point = Hit.ImpactPoint;
    }
    const FVector Local = Plot.InverseTransformPosition(Point) / Cell;
    Out.Cell = FIntPoint(FMath::FloorToInt(Local.X), FMath::FloorToInt(Local.Y));
    if (Out.IsWall())
    {
        const FVector2D FromCenter(Local.X - Out.Cell.X - .5, Local.Y - Out.Cell.Y - .5);
        const bool bAlongX = FMath::Abs(FromCenter.X) >= FMath::Abs(FromCenter.Y);
        const double Offset = bAlongX ? FromCenter.X : FromCenter.Y;
        Out.Rotation = (bAlongX ? 0 : 1) + (Offset < 0 ? 2 : 0);
        if (const auto* Layout = GetHouseState(); Layout && FMath::Abs(Offset) >= .3 && !Layout->HasFloor(Out.Cell))
        {
            const int32 Sign = Offset < 0 ? -1 : 1;
            const FIntPoint Neighbor = Out.Cell + (bAlongX ? FIntPoint(Sign, 0) : FIntPoint(0, Sign));
            if (Layout->HasFloor(Neighbor))
            {
                Out.Cell = Neighbor;
                Out.Rotation = (Out.Rotation + 2) % 4;
            }
        }
    }
    return FICHouseBuildState::InBounds(Out.Cell);
}

FGuid AICPlayerHouse::AimExisting(AICPlayerController& Controller, const FVector2D& Screen) const
{
    FHitResult Hit;
    if (!TraceAim(Controller, Screen, Hit))
        return {};
    for (const auto& Pair : Placed)
        if (Pair.Value == Hit.GetActor())
            return Pair.Key;
    return {};
}

FTransform AICPlayerHouse::PieceTransform(const FICHousePiece& Piece) const
{
    double Yaw = GetActorRotation().Yaw + Piece.Rotation * 90.0;
    FVector Pos = PieceCenter(Piece);
    if (Piece.IsWall())
        Pos += FRotator(0, Yaw, 0).Vector() * (Piece.Span() * Cell / 2);
    if (Piece.Kind == EICHousePiece::Bed && Piece.LengthCells > 0 && BedClass)
    {
        const UStaticMeshComponent* BedShape = BedClass.GetDefaultObject()->Shape;
        const UStaticMesh* BedMesh = BedShape ? BedShape->GetStaticMesh().Get() : nullptr;
        if (BedMesh)
        {
            const FVector Size = BedMesh->GetBoundingBox().TransformBy(BedShape->GetRelativeTransform()).GetSize();
            if (Size.Y > Size.X) Yaw += 90;
        }
    }
    return FTransform(FRotator(0, Yaw, 0), Pos);
}

FTransform AICPlayerHouse::MeshTransform(const FICHousePiece& Piece, const UStaticMesh& Mesh) const
{
    FTransform Result = PieceTransform(Piece);
    const double Width = Cell * Piece.Span();
    if (Piece.Kind == EICHousePiece::Bed && BedClass)
        return BedClass.GetDefaultObject()->Shape->GetRelativeTransform() * Result;
    if (Piece.IsFurniture())
        return Result;
    if (Piece.Kind == EICHousePiece::FarmPlot)
    {
        Result.AddToTranslation(FVector(0, 0, FarmSoilCenter));
        const double FarmScale = FarmWidthPerCell * Piece.Span() / 100;
        Result.SetScale3D(FVector(FarmScale, FarmScale, .24));
        return Result;
    }
    // Build assets vary in pivot, width and depth. Snap to the rendered bounds.
    const FBox Box = Mesh.GetBoundingBox();
    const FVector Bounds = Box.GetSize().ComponentMax(FVector(1));
    if (Piece.Kind == EICHousePiece::PetFence)
    {
        const bool bAxisX = Bounds.X > Bounds.Y;
        const FVector Scale = (bAxisX ? FVector(330, 20, 80) : FVector(20, 330, 80)) / Bounds;
        const FVector Pivot(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z);
        Result.AddToTranslation(Result.GetRotation().RotateVector(FVector(0, 162, 0)));
        if (!bAxisX) Result.ConcatenateRotation(FRotator(0, 90, 0).Quaternion());
        Result.AddToTranslation(-Result.GetRotation().RotateVector(Pivot * Scale));
        Result.SetScale3D(Scale);
        return Result;
    }
    if (Piece.IsWall() && Bounds.X > Bounds.Y)
        Result.ConcatenateRotation(FRotator(0, 90, 0).Quaternion());
    const FVector Size = !Piece.IsWall() ? FVector(Width, Width, 24) :
        (Bounds.X > Bounds.Y ? FVector(Width, 20, WallHeight) : FVector(20, Width, WallHeight));
    const FVector Scale = Size / Bounds;
    const FVector Center(Box.GetCenter().X, Box.GetCenter().Y, Piece.IsWall() ? Box.Min.Z : Box.Max.Z);
    Result.SetScale3D(Scale);
    Result.AddToTranslation(-Result.GetRotation().RotateVector(Center * Scale));
    return Result;
}

FTransform AICPlayerHouse::PlacedTransform(const FICHousePiece& Piece, const UStaticMesh& Mesh) const
{
    if (Piece.Kind == EICHousePiece::PetFence) return PieceTransform(Piece);
    if (Piece.Kind != EICHousePiece::FarmPlot)
        return MeshTransform(Piece, Mesh);
    FTransform Transform = PieceTransform(Piece);
    Transform.AddToTranslation(FVector(0, 0, FarmActorHeight));
    Transform.SetScale3D(FVector(.6));
    return Transform;
}

bool AICPlayerHouse::GroundSupports(const FICHousePiece& Piece) const
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HouseGround), false, this);
    if (HousePoint) Query.AddIgnoredActor(HousePoint);
    for (const auto& Pair : Placed)
        if (Pair.Value) Query.AddIgnoredActor(Pair.Value);
    FCollisionObjectQueryParams Objects(ECC_WorldStatic);
    const FVector At = PieceCenter(Piece);
    const double Radius = Cell * Piece.Span() * .35;
    for (const FVector2D Sample : {FVector2D(0, 0), FVector2D(-Radius, -Radius), FVector2D(Radius, Radius)})
    {
        const FVector Point = At + FRotator(0, GetActorRotation().Yaw, 0).RotateVector(FVector(Sample, 0));
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByObjectType(Hit, Point + FVector(0, 0, 45), Point - FVector(0, 0, 145), Objects, Query)
            || Hit.ImpactNormal.Z < .7 || Hit.ImpactPoint.Z > At.Z + 2)
            return false;
    }
    return true;
}

TSubclassOf<AICLifeObjectActor> AICPlayerHouse::GetFurnitureClass(EICHousePiece Kind) const
{
    if (Kind == EICHousePiece::Bed) return BedClass;
    if (Kind == EICHousePiece::Chair) return ChairClass;
    if (Kind == EICHousePiece::Kitchen) return KitchenClass;
    return nullptr;
}

UStaticMesh* AICPlayerHouse::GetPieceMesh(const FICHousePiece& Piece) const
{
    if (Piece.Kind == EICHousePiece::PetFence)
        if (const auto* Rule = UICPetActivitySubsystem::Rules(HouseAtlasRegion)) return Rule->FenceMesh.LoadSynchronous();
    if (Piece.Kind == EICHousePiece::Floor) return FloorMesh;
    if (Piece.Kind == EICHousePiece::Wall) return WallMesh;
    if (Piece.Kind == EICHousePiece::Doorway) return DoorwayMesh;
    if (Piece.Kind == EICHousePiece::FarmPlot && FarmPlotClass)
        return FarmPlotClass.GetDefaultObject()->Soil->GetStaticMesh();
    if (const auto Type = GetFurnitureClass(Piece.Kind))
        if (const auto* CDO = Type->GetDefaultObject<AICLifeObjectActor>())
            return CDO->Shape->GetStaticMesh();
    return nullptr;
}

bool AICPlayerHouse::CanPlace(const FICHousePiece& Candidate, FGuid Moving) const
{
    FICHousePiece Piece = Candidate;
    Piece.SetPlacementSize();
    const FICHouseBuildState* Saved = GetHouseState();
    if (!Saved || !GetPieceMesh(Piece))
        return false;
    if (Moving.IsValid())
    {
        const FICHousePiece* Old = Saved->Find(Moving);
        if (!Old || !Old->IsFurniture() || Old->Kind != Piece.Kind)
            return false;
    }
    if (!Saved->CanPlace(Piece, Moving))
        return false;
    if (Piece.OccupiesGround())
    {
        const double HalfWidth = Cell * Piece.Span() / 2;
        return GroundSupports(Piece) && !IsPawnInWay(*GetWorld(),
            PieceCenter(Piece) - FVector(0, 0, 12), FRotator(0, GetActorRotation().Yaw, 0).Quaternion(),
            FVector(HalfWidth - 3, HalfWidth - 3, 12));
    }

    const FTransform Target = PieceTransform(Piece);
    const FIntPoint Size = Piece.FootprintSize();
    const FVector Bounds = Piece.IsWall() ? FVector(14, Cell * Piece.Span() / 2 - 12, 115) :
        Piece.Kind == EICHousePiece::Bed ? FVector(Size.X * Cell / 2 - 6, Size.Y * Cell / 2 - 6, 70) : FVector(110, 110, 70);
    const FVector Center = Target.GetLocation() + FVector(0, 0, Bounds.Z + 8);
    return !IsPawnInWay(*GetWorld(), Center, Piece.Kind == EICHousePiece::Bed ? GetPlotTransform().GetRotation() : Target.GetRotation(), Bounds);
}

bool AICPlayerHouse::Place(FICHousePiece Piece, AICPlayerController& Controller, FGuid Moving)
{
    Piece.SetPlacementSize();
    if (Builder.Get() != &Controller || !CanPlace(Piece, Moving))
        return false;
    FICHouseBuildState Next = *GetHouseState();
    if (Moving.IsValid())
    {
        const int32 Index = Next.Pieces.IndexOfByPredicate([Moving](const FICHousePiece& Old) { return Old.ID == Moving; });
        Piece.ID = Moving;
        Next.Pieces[Index] = Piece;
    }
    else
    {
        Piece.ID = FGuid::NewGuid();
        Next.Pieces.Add(Piece);
    }
    if (Piece.Kind != EICHousePiece::PetFence) return Apply(Next, Controller);
    auto* State = WorldState();
    const auto* Rule = UICPetActivitySubsystem::Rules(HouseAtlasRegion);
    auto* Bag = Controller.GetInventory();
    if (!State || !Rule || !Bag || !State->FlushParticipants()) return false;
    auto World = State->ExportState();
    if (!Bag->BuildConsumption(Rule->FenceItem, 1, World.Inventory))
    {
        Controller.ShowLocalized(NSLOCTEXT("ICPets", "FenceNeedItem", "제작대에서 펫 울타리를 만든 뒤 설치할 수 있습니다."));
        return false;
    }
    World.PlayerHouse = Next;
    if (!State->CommitGameplayTransaction(World, FGuid::NewGuid())) return false;
    Rebuild();
    Controller.bDirty = true;
    return true;
}

bool AICPlayerHouse::CanDemolish(FGuid ID) const
{
    const FICHouseBuildState* Saved = GetHouseState();
    const FICHousePiece* Piece = Saved ? Saved->Find(ID) : nullptr;
    if (Piece && Piece->Kind == EICHousePiece::FarmPlot)
        return !WorldState()->HasCropAt(FarmPointID(ID));
    if (Piece && Piece->Kind == EICHousePiece::PetFence)
        return !WorldState()->GetCodexState().Breeding.Contains(ID);
    if (!Piece || Piece->Kind != EICHousePiece::Floor) return Piece != nullptr;
    const double HalfWidth = Cell * Piece->Span() / 2;
    return !IsPawnInWay(*GetWorld(), PieceCenter(*Piece) + FVector(0, 0, 95), GetActorQuat(), FVector(HalfWidth, HalfWidth, 105));
}

bool AICPlayerHouse::Demolish(FGuid ID, AICPlayerController& Controller)
{
    if (Builder.Get() != &Controller || !CanDemolish(ID))
        return false;
    FICHouseBuildState Next = *GetHouseState();
    const bool bFence = Next.Find(ID)->Kind == EICHousePiece::PetFence;
    Next.Remove(ID);
    if (!bFence) return Apply(Next, Controller);
    auto* State = WorldState();
    const auto* Rule = UICPetActivitySubsystem::Rules(HouseAtlasRegion);
    if (!Rule || !State || !State->FlushParticipants()) return false;
    auto World = State->ExportState();
    FICRewardRow Refund;
    auto& Item = Refund.Items.AddDefaulted_GetRef();
    Item.ItemID = Rule->FenceItem;
    Item.Count = 1;
    if (!FICRewardService::ApplyFixedReward(World, Refund, GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>())) return false;
    World.PlayerHouse = Next;
    if (!State->CommitGameplayTransaction(World, FGuid::NewGuid())) return false;
    Rebuild();
    Controller.bDirty = true;
    return true;
}

bool AICPlayerHouse::AssignBed(FGuid ID, FName NPC, AICPlayerController& Controller)
{
    const auto* State = WorldState();
    if (!State || Builder.Get() != &Controller)
        return false;
    FICHouseBuildState Next = State->GetPlayerHouse();
    const auto* Bed = Next.Find(ID);
    const auto* Member = State->GetStoredCharacter(NPC);
    if (!Bed || Bed->Kind != EICHousePiece::Bed || (!NPC.IsNone() && (!Member || Member->PartySlot < 0)))
        return false;
    for (auto It = Next.Beds.CreateIterator(); It; ++It)
        if (It.Value() == ID)
            It.RemoveCurrent();
    if (!NPC.IsNone())
        Next.Beds.Add(NPC, ID);
    return Apply(Next, Controller);
}

void AICPlayerHouse::Preview(const FICHousePiece* Piece, FLinearColor Tint, bool bHighlightExisting)
{
    UStaticMesh* Mesh = Piece ? GetPieceMesh(*Piece) : nullptr;
    Ghost->SetVisibility(Mesh != nullptr);
    const bool bFloor = Mesh && Piece->Kind == EICHousePiece::Floor;
    const bool bOutline = bFloor || (Mesh && Piece->Kind == EICHousePiece::Bed && !bHighlightExisting);
    for (UStaticMeshComponent* Edge : FloorOutline)
        Edge->SetVisibility(bOutline);
    if (!Mesh)
        return;
    if (!GhostMaterial)
        if (auto* Material = LoadObject<UMaterialInterface>(nullptr, PreviewMaterialPath))
        {
            GhostMaterial = UMaterialInstanceDynamic::Create(Material, this);
            for (UStaticMeshComponent* Edge : FloorOutline)
                Edge->SetMaterial(0, GhostMaterial);
        }
    if (Ghost->GetStaticMesh() != Mesh)
    {
        Ghost->SetStaticMesh(Mesh);
        for (int32 Slot = 0; GhostMaterial && Slot < Mesh->GetStaticMaterials().Num(); ++Slot)
            Ghost->SetMaterial(Slot, GhostMaterial);
    }
    if (GhostMaterial)
        GhostMaterial->SetVectorParameterValue(TEXT("Tint"), Tint);
    FTransform Transform = MeshTransform(*Piece, *Mesh);
    if (bHighlightExisting)
    {
        const FVector Center = Transform.TransformPosition(Mesh->GetBoundingBox().GetCenter());
        Transform.MultiplyScale3D(FVector(1.018));
        Transform.AddToTranslation(Center - Transform.TransformPosition(Mesh->GetBoundingBox().GetCenter()) + FVector(0, 0, 2));
    }
    if (bFloor)
        Transform.AddToTranslation(FVector(0, 0, 10));
    if (bOutline)
    {
        const FVector Center = PieceCenter(*Piece) + FVector(0, 0, 13);
        const FIntPoint Size = Piece->FootprintSize();
        for (int32 Index = 0; Index < FloorOutline.Num(); ++Index)
        {
            const FRotator Rotation(0, GetActorRotation().Yaw + Index * 90.0, 0);
            const double Across = (Index % 2 == 0 ? Size.X : Size.Y) * Cell;
            const double Along = (Index % 2 == 0 ? Size.Y : Size.X) * Cell;
            const FVector Position = Center + Rotation.Vector() * (Across / 2 - 3);
            FloorOutline[Index]->SetWorldTransform(FTransform(Rotation, Position, FVector(.07, Along / 100.0, .07)));
        }
    }
    Ghost->SetWorldTransform(Transform);
}

AActor* AICPlayerHouse::SpawnPiece(const FICHousePiece& Piece)
{
    UStaticMesh* Mesh = GetPieceMesh(Piece);
    if (!Mesh)
        return nullptr;
    if (Piece.Kind == EICHousePiece::PetFence)
    {
        const FTransform Transform = PieceTransform(Piece);
        auto* Fence = GetWorld()->SpawnActorDeferred<AICPetFence>(AICPetFence::StaticClass(), Transform, this, nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Fence) return nullptr;
        Fence->PieceID = Piece.ID;
        Fence->FinishSpawning(Transform);
        Fence->SetFenceMesh(Mesh);
        return Fence;
    }
    if (Piece.Kind == EICHousePiece::FarmPlot)
    {
        const FTransform Transform = PlacedTransform(Piece, *Mesh);
        auto* Farm = GetWorld()->SpawnActorDeferred<AICFarmPlot>(FarmPlotClass, Transform, this, nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn, ESpawnActorScaleMethod::OverrideRootScale);
        if (!Farm) return nullptr;
        Farm->PointID = FarmPointID(Piece.ID);
        Farm->FinishSpawning(Transform, false, nullptr, ESpawnActorScaleMethod::OverrideRootScale);
        Farm->ConfigureBuiltPlot(FarmWidthPerCell * Piece.Span(), Transform.GetLocation().Z + FarmSoilCenter - FarmActorHeight);
        return Farm;
    }
    if (const auto Type = GetFurnitureClass(Piece.Kind))
    {
        const FTransform Transform = PieceTransform(Piece);
        auto* Object = GetWorld()->SpawnActorDeferred<AICLifeObjectActor>(Type, Transform, this, nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Object) return nullptr;
        Object->ObjectID = FName(*FString::Printf(TEXT("HOUSE_%s"), *Piece.ID.ToString(EGuidFormats::Digits)));
        Object->RegionID = HouseRegion;
        Object->bPlayerCanSleep = false;
        Object->InteractionText = FText::GetEmpty();
        Object->Label->SetVisibility(false);
        Object->FinishSpawning(Transform);
        return Object;
    }
    FActorSpawnParameters Params;
    Params.Owner = this;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Actor = GetWorld()->SpawnActor<AActor>(Params);
    if (!Actor)
        return nullptr;
    auto* MeshComponent = NewObject<UStaticMeshComponent>(Actor);
    Actor->SetRootComponent(MeshComponent);
    Actor->AddInstanceComponent(MeshComponent);
    MeshComponent->SetMobility(EComponentMobility::Movable);
    MeshComponent->SetStaticMesh(Mesh);
    MeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
    MeshComponent->RegisterComponent();
    Actor->SetActorTransform(MeshTransform(Piece, *Mesh));
    return Actor;
}

bool AICPlayerHouse::Apply(const FICHouseBuildState& Next, AICPlayerController& Controller)
{
    auto* State = WorldState();
    if (!State || !State->SetPlayerHouse(Next))
        return false;
    Rebuild();
    Controller.bDirty = true;
    return true;
}

void AICPlayerHouse::Rebuild()
{
    const auto* Layout = GetHouseState();
    if (!Layout) return;
    for (auto It = Placed.CreateIterator(); It; ++It)
    {
        const auto* Piece = Layout->Find(It.Key());
        auto* Actor = It.Value().Get();
        UStaticMesh* Mesh = Piece ? GetPieceMesh(*Piece) : nullptr;
        if (IsValid(Actor) && Mesh && Actor->GetActorTransform().Equals(PlacedTransform(*Piece, *Mesh), .1))
            continue;
        if (IsValid(Actor)) Actor->Destroy();
        It.RemoveCurrent();
    }
    for (const auto& Piece : Layout->Pieces)
        if (!Placed.Contains(Piece.ID))
            if (auto* Actor = SpawnPiece(Piece))
                Placed.Add(Piece.ID, Actor);
}

void AICPlayerHouse::LeaveHome(AICNPCBase& NPC)
{
    if (auto* User = NPC.GetLifeObjectUser())
        if (const auto* Object = User->GetClaimedObject(); Object && Object->GetOwner() == this)
            User->ReleaseAll(TEXT("HouseLeft"));
    Visits.Remove(NPC.GetCharacterID());
}

bool AICPlayerHouse::TryCompanionRoutine(AICNPCBase& NPC, AAIController& AI, const APawn& Player, bool bAllowRest)
{
    const auto* Layout = GetHouseState();
    auto* User = NPC.GetLifeObjectUser();
    const auto* Time = GetGameInstance()->GetSubsystem<UICTimeSubsystem>();
    if (!bAllowRest || !User || !Time || !Layout || Layout->Pieces.IsEmpty() ||
        !IsInPlot(Player.GetActorLocation(), 160) || !IsInPlot(NPC.GetActorLocation(), 500) || NPC.IsInteracting())
    {
        LeaveHome(NPC);
        return false;
    }
    const FName ID = NPC.GetCharacterID();
    const auto Clock = Time->GetClock();
    const double Now = Clock.PlaySecond;
    const double MinuteOfDay = FMath::Fmod(Clock.GameMinute, 1440.0);
    const bool bNight = MinuteOfDay < 360 || MinuteOfDay >= 1260;
    const FGuid AssignedBed = bNight ? Layout->Beds.FindRef(ID) : FGuid();
    FHomeVisit& Visit = Visits.FindOrAdd(ID);
    if (Visit.PieceID.IsValid())
    {
        const auto* Piece = Layout->Find(Visit.PieceID);
        const bool bStillWanted = Piece && (AssignedBed.IsValid() ? Piece->ID == AssignedBed : Piece->Kind != EICHousePiece::Bed);
        if (bStillWanted && User->HasClaim() && (Now < Visit.Deadline || (User->IsUsing() && AssignedBed.IsValid())))
        {
            if (User->IsUsing())
                return true;
            if (User->IsAtClaimedSlot(0))
            {
                AI.StopMovement();
                if (User->BeginUse() && User->PlayPresentation())
                {
                    Visit.Deadline = Now + 12;
                    return true;
                }
            }
            else
                return true;
        }
        User->ReleaseAll(TEXT("HouseActivityEnded"));
        Visit.PieceID.Invalidate();
        Visit.RetryAt = Now + 2.5;
    }
    if (Now < Visit.RetryAt)
        return false;
    Visit.RetryAt = Now + 3;
    for (int32 Attempt = 0; Attempt < 2; ++Attempt)
    {
        const EICHousePiece Want = AssignedBed.IsValid() ? EICHousePiece::Bed :
            ((Visit.NextActivity + Attempt) % 2 == 0 ? EICHousePiece::Chair : EICHousePiece::Kitchen);
        for (const FICHousePiece& Piece : Layout->Pieces)
        {
            if (Piece.Kind != Want || (Want == EICHousePiece::Bed && Piece.ID != AssignedBed))
                continue;
            auto* Object = Cast<AICLifeObjectActor>(Placed.FindRef(Piece.ID).Get());
            if (!Object || !User->ClaimHomeFurniture(*Object))
                continue;
            FTransform Slot;
            if (User->GetClaimTransform(Slot))
            {
                const FVector Goal = Slot.GetLocation();
                const bool Nearby = FVector::DistSquared2D(Goal, NPC.GetActorLocation()) < FMath::Square(125.0);
                if (Nearby || AI.MoveToLocation(Goal, 65, false, true, true, false, nullptr, false)
                    != EPathFollowingRequestResult::Failed)
                {
                    Visit.PieceID = Piece.ID;
                    Visit.Deadline = Now + 9;
                    ++Visit.NextActivity;
                    return true;
                }
            }
            User->ReleaseAll(TEXT("HouseFurnitureUnreachable"));
        }
    }
    return false;
}
