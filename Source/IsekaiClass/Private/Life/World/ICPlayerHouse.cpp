// 플레이어 집의 건축 편집과 건물·가구 구성 상태를 관리합니다.
// 배치할 품목과 위치가 유효한지 확인한 뒤 실제 오브젝트와 저장된 구조를 맞춥니다.

#include "Life/World/ICPlayerHouse.h"
#include "LandscapeProxy.h"
#include "Life/Crafting/ICPetEssenceCombiner.h"
#include "Engine/StaticMeshActor.h"
#include "Life/World/ICHouseStyleRow.h"
#include "Life/World/ICHouseFurnishing.h"
#include "World/Structures/ICRoyalCityDoor.h"
#include "Codex/ICPetActivityRows.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Codex/ICPetFence.h"
#include "Kismet/GameplayStatics.h"
#include "Life/World/ICAquarium.h"
#include "Life/World/ICHouseWorkshopRow.h"
#include "Life/Crafting/ICCraftingStation.h"
#include "Life/Crafting/ICGrowthDesk.h"

#include "AIController.h"
#include "Animation/AnimMontage.h"
#include "Components/BoxComponent.h"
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
#include "Quest/ICQuestSubsystem.h"
#include "UI/Framework/ICText.h"

namespace
{
constexpr double Cell = FICHouseBuildState::CellSize;
constexpr double PlotWidth = Cell * FICHouseBuildState::GridWidth;
constexpr double PlotStartY = Cell * FICHouseBuildState::FirstRow;
constexpr double PlotEndY = Cell * FICHouseBuildState::LastRow;
constexpr double WallHeight = FICHouseBuildState::WallHeight;
constexpr double StoreyHeight = FICHouseBuildState::StoreyHeight;
constexpr double BuildTraceRange = 15000;
constexpr double FarmWidthPerCell = Cell;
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

UClass* HouseStorageClass()
{
    return LoadClass<AICPlayerStorage>(nullptr,
        TEXT("/Game/IsekaiClass/Life/Home/Blueprints/BP_IC_PlayerStorage.BP_IC_PlayerStorage_C"));
}

bool IsPawnInWay(UWorld& World, const FVector& Location, const FQuat& Rotation, FVector HalfExtent)
{
    FCollisionObjectQueryParams Objects(ECC_Pawn);
    Objects.AddObjectTypesToQuery(ECC_GameTraceChannel1);
    return World.OverlapAnyTestByObjectType(Location, Rotation, Objects, FCollisionShape::MakeBox(HalfExtent));
}

void AttachStairCollision(AActor& Actor, const FTransform& Placement, double Run, double Width, double Rise, int32 Steps)
{
    const double Tread = Run/Steps;
    for (int32 Step = 0; Step < Steps; ++Step)
    {
        const double Height = (Step+1)*Rise/Steps;
        auto* Stair = NewObject<UBoxComponent>(&Actor);
        Actor.AddInstanceComponent(Stair);
        Stair->SetupAttachment(Actor.GetRootComponent());
        Stair->SetAbsolute(false, false, true);
        Stair->SetMobility(EComponentMobility::Movable);
        Stair->SetBoxExtent(FVector(Tread/2+.1, Width/2, Height/2));
        Stair->SetCollisionProfileName(TEXT("BlockAll"));
        Stair->RegisterComponent();
        Stair->SetWorldLocationAndRotation(Placement.TransformPosition(FVector(-Run/2+(Step+.5)*Tread,0,Height/2)),
            Placement.GetRotation());
    }
}

void AttachTrimMesh(AActor& Actor, UStaticMesh& Mesh, const FTransform& Transform)
{
    auto* Part = NewObject<UStaticMeshComponent>(&Actor);
    Actor.AddInstanceComponent(Part);
    Part->SetupAttachment(Actor.GetRootComponent());
    Part->SetAbsolute(false, false, true);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetStaticMesh(&Mesh);
    Part->SetCollisionProfileName(TEXT("NoCollision"));
    Part->RegisterComponent();
    Part->SetWorldTransform(Transform);
}
}

AICPlayerHouse::AICPlayerHouse()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    Action = TEXT("PlayerHouse");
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
    if (IsValid(StarterRanch)) StarterRanch->Destroy();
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
    RenderedPieces.Reset();
    Super::EndPlay(Reason);
}

bool AICPlayerHouse::TryInteract_Implementation(AICPlayerController* Controller)
{
    return Controller && Controller->OpenPlayerHouse(this);
}

FText AICPlayerHouse::GetInteractionText() const
{
    return ICText::Get(TEXT("GardenDecorTitle"));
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

bool AICPlayerHouse::PurchasePlotTier(AICPlayerController& Player, int32 ExpectedTier)
{
    auto* State = WorldState();
    if (!State || Player.GetWorldState() != State || !State->FlushParticipants()) return false;
    auto Next = State->ExportState();
    if (!Next.bPlayerCreated || Next.PlayerHouse.PlotTier >= FICHouseBuildState::MaxPlotTier ||
        (ExpectedTier != INDEX_NONE && Next.PlayerHouse.PlotTier != ExpectedTier) ||
        UICQuestSubsystem::GetVillageLoanBalance(Next) > 0) return false;
    if (Next.Gold < PlotExpansionGold)
    {
        Player.ShowLocalized(ICText::Get(TEXT("VillagePlotInsufficient")));
        return false;
    }
    const FBox2D Previous = DisplayedBuildBounds.bIsValid ? DisplayedBuildBounds : GetPlotSizeCm(Next.PlayerHouse.PlotTier);
    Next.Gold -= PlotExpansionGold;
    const int32 PurchasedTier = ++Next.PlayerHouse.PlotTier;
    if (!State->CommitGameplayTransaction(Next, FGuid::NewGuid())) return false;
    PreviewTier = 0;
    AnimatePlotDisplayFrom(Previous);
    Player.SetGold(State->ExportState().Gold);
    Player.ShowLocalized(ICText::Get(PurchasedTier == 2 ? TEXT("VillagePlotFenceUnlocked") : TEXT("VillagePlotFarmUnlocked")));
    Player.AutoSavePlayer();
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
    EnsureStarterRanch();
}

void AICPlayerHouse::EnsureStarterRanch()
{
    // The current starter house occupies grid columns 30–35 and rows -9 to -6.
    // Put the 12 m by 8 m enclosure beyond the same edge of the construction plot.
    if (IsValid(StarterRanch) || !GetWorld()->IsGameWorld() ||
        UGameplayStatics::GetCurrentLevelName(this) != TEXT("L_NewOpenWorld_WP")) return;
    const auto* Rules = UICPetActivitySubsystem::Rules(HouseAtlasRegion);
    auto* Mesh = Rules ? Rules->FenceMesh.LoadSynchronous() : nullptr;
    if (!Mesh) return;
    const FTransform Plot = GetPlotTransform();
    FVector Entrance = Plot.TransformPosition(FVector(7440, -1400, 0));
    FHitResult Ground;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(StarterRanch), false, this);
    if (GetWorld()->LineTraceSingleByObjectType(Ground, Entrance + FVector(0, 0, 500), Entrance - FVector(0, 0, 600),
        FCollisionObjectQueryParams(ECC_WorldStatic), Query)) Entrance.Z = Ground.ImpactPoint.Z;
    const FTransform Placement(Plot.GetRotation(), Entrance);
    auto* Ranch = GetWorld()->SpawnActorDeferred<AICPetFence>(AICPetFence::StaticClass(), Placement, this, nullptr,
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Ranch) return;
    Ranch->SetStarterRanchMesh(Mesh);
    Ranch->FinishSpawning(Placement);
    StarterRanch = Ranch;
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
    const bool bCottage = (!Piece.bFreePlacement || Piece.SupportPieceID.IsValid()) &&
        FICHouseBuildState::CottageBounds().Contains(Piece.Cell);
    return GetPlotTransform().TransformPosition(FVector((Piece.Cell.X + Size.X * .5) * Cell,
        (Piece.Cell.Y + Size.Y * .5) * Cell, Piece.Storey*StoreyHeight + (bCottage ? CottageFloorOffset : 0.)) + Piece.PlacementOffset);
}

FTransform AICPlayerHouse::GetPlotTransform() const
{
    return FTransform(FRotator(0, GetActorRotation().Yaw, 0), GridOrigin());
}

double AICPlayerHouse::MeasureCottageFloorOffset(const FTransform& Plot) const
{
    if (!GetWorld() || !GetWorld()->IsGameWorld() ||
        UGameplayStatics::GetCurrentLevelName(this) != TEXT("L_NewOpenWorld_WP")) return 0.;
    FCollisionQueryParams GroundQuery(SCENE_QUERY_STAT(CottageFloor), false, this);
    if (HousePoint) GroundQuery.AddIgnoredActor(HousePoint);
    for (const auto& Pair : Placed)
        if (IsValid(Pair.Value)) GroundQuery.AddIgnoredActor(Pair.Value);

    const auto Cottage = FICHouseBuildState::CottageBounds();
    const FCollisionObjectQueryParams GroundObjects(ECC_WorldStatic);
    double HighestGround = -MAX_dbl;
    for (int32 X = Cottage.Min.X; X < Cottage.Max.X; ++X)
        for (int32 Y = Cottage.Min.Y; Y < Cottage.Max.Y; ++Y)
        {
            const FVector Center = Plot.TransformPosition(FVector((X+.5)*Cell, (Y+.5)*Cell, 0.));
            FHitResult Ground;
            if (GetWorld()->LineTraceSingleByObjectType(Ground, Center + FVector(0,0,90), Center - FVector(0,0,220),
                GroundObjects, GroundQuery) && Ground.ImpactNormal.Z > .6)
                HighestGround = FMath::Max(HighestGround, Ground.ImpactPoint.Z);
        }
    if (HighestGround == -MAX_dbl) return CottageFloorOffset;
    // Seat the ordinary floor tiles just above the highest part of the natural ground.
    return FMath::Clamp(HighestGround + 5. - Plot.GetLocation().Z, -140., 0.);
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
        Local.Y <= PlotEndY + Margin && Local.Z >= -550 && Local.Z < StoreyHeight + WallHeight + 500;
}

bool AICPlayerHouse::CanOpenFrom(const FVector& Position) const
{
    return FVector::DistSquared(Position, GetActorLocation()) <= FMath::Square(250.);
}

bool AICPlayerHouse::BeginEditing(AICPlayerController& Controller)
{
    if (!GetHouseState() || !Controller.GetPawn() || Builder.IsValid() ||
        !CanOpenFrom(Controller.GetPawn()->GetActorLocation()))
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
        SetBuildCutaway(INDEX_NONE);
        Builder.Reset();
        if (PreviewTier > 0 || IsActorTickEnabled()) ResetPlotDisplay();
        for (UStaticMeshComponent* Edge : PlotOutline)
            Edge->SetVisibility(false);
        Preview(nullptr);
    }
}

void AICPlayerHouse::SetBuildCutaway(int32 Storey)
{
    BuildCutaway = Storey;
    const auto* Layout = GetHouseState();
    if (!Layout) return;
    for (const auto& Pair : Placed)
    {
        auto* Actor = Pair.Value.Get();
        const auto* Piece = Layout->Find(Pair.Key);
        if (!IsValid(Actor) || !Piece) continue;
        const bool bHousePartHidden = Storey != INDEX_NONE && (Piece->Storey > Storey ||
            (Piece->Kind == EICHousePiece::Roof && Piece->Storey >= Storey));
        Actor->SetActorHiddenInGame(bHousePartHidden);
        TArray<AActor*> Attachments;
        Actor->GetAttachedActors(Attachments);
        for (AActor* Attached : Attachments) Attached->SetActorHiddenInGame(bHousePartHidden);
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
        if (Actor && (Actor->IsHidden() || Actor->IsA<AICNPCBase>() || AttachedTo == Pawn ||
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
    Out.bFreePlacement = Out.AllowsFreePlacement();
    Out.PlacementOffset = FVector::ZeroVector;
    Out.SupportPieceID.Invalidate();
    const FTransform Plot = GetPlotTransform();
    FHitResult Surface;
    const bool bSurface = TraceAim(Controller, Screen, Surface);
    const FICHousePiece* Support = nullptr;
    if (bSurface)
        for (const auto& Pair : Placed)
            if (Pair.Value == Surface.GetActor() || (Surface.GetActor() && Surface.GetActor()->IsAttachedTo(Pair.Value)))
            { Support = GetHouseState() ? GetHouseState()->Find(Pair.Key) : nullptr; break; }
    Out.Storey = Support ? Support->Storey : 0;
    if (Kind == EICHousePiece::Floor && Support && (Support->IsWall() || Support->Kind == EICHousePiece::CornerPost))
        Out.Storey = Support->Storey + 1;
    if (Kind == EICHousePiece::Floor && Support && Support->Kind == EICHousePiece::Stairs &&
        Surface.ImpactPoint.Z - Plot.GetLocation().Z > (Support->Storey + .8) * StoreyHeight)
        Out.Storey = Support->Storey + 1;
    if (Out.Storey > 1) return false;
    if (Out.bFreePlacement)
    {
        if (!bSurface || (Kind != EICHousePiece::CeilingLamp && Kind != EICHousePiece::Curtain && Surface.ImpactNormal.Z < .6)) return false;
        if (Support && Kind == EICHousePiece::FarmPlot) return false;
        FVector LocalCm = Plot.InverseTransformPosition(Surface.ImpactPoint);
        Out.Cell = FIntPoint(FMath::FloorToInt32(LocalCm.X/Cell), FMath::FloorToInt32(LocalCm.Y/Cell));
        if (!Out.OccupiesGround() && FICHouseBuildState::CottageBounds().Contains(Out.Cell))
        {
            const AActor* SurfaceActor = Surface.GetActor();
            const bool bFloorHit = Support && Support->Kind == EICHousePiece::Floor;
            const bool bGroundAtFloor = !Support && SurfaceActor && SurfaceActor->IsA<ALandscapeProxy>() &&
                FMath::Abs(Surface.ImpactPoint.Z - GetCottageFloorZ()) <= 25.;
            const auto* Layout = GetHouseState();
            if ((!bFloorHit && !bGroundAtFloor) || !Layout) return false;
            Support = Layout->Pieces.FindByPredicate([&Out](const FICHousePiece& Piece)
            {
                return Piece.Kind == EICHousePiece::Floor && Piece.Footprint().Contains(Out.Cell);
            });
            if (!Support) return false;
            // Parts need a single floor height even when a ray hits a seam or a patch of ground through it.
            LocalCm.Z = 0.;
        }
        if (Kind == EICHousePiece::CeilingLamp)
        {
            if (!Support || (Support->Kind != EICHousePiece::Roof && !(Support->IsFloorSurface() && Support->Storey > 0))) return false;
            Out.Storey = Support->Kind == EICHousePiece::Roof ? Support->Storey : Support->Storey-1;
            LocalCm.Z = (Out.Storey+1)*StoreyHeight - 20;
        }
        const auto Size = Out.FootprintSize();
        Out.PlacementOffset = LocalCm - FVector((Out.Cell.X+Size.X*.5)*Cell,(Out.Cell.Y+Size.Y*.5)*Cell,Out.Storey*StoreyHeight);
        if (Support) Out.SupportPieceID = Support->ID;
        return IsInPlot(Surface.ImpactPoint);
    }
    FVector Point;
    if (Out.Storey > 0 || Out.UsesFloorEdge() || (Out.IsFurniture() && !Out.OccupiesGround()) ||
        Kind == EICHousePiece::Roof || Kind == EICHousePiece::CornerPost)
    {
        // Use the floor plane so furniture and walls cannot intercept the placement cursor.
        FVector Eye, Direction;
        if (Builder.Get() != &Controller || !Controller.DeprojectScreenPositionToWorld(Screen.X, Screen.Y, Eye, Direction) ||
            FMath::IsNearlyZero(Direction.Z))
            return false;
        const double Distance = (Plot.GetLocation().Z + Out.Storey*StoreyHeight - Eye.Z) / Direction.Z;
        if (Distance < 0 || Distance > BuildTraceRange) return false;
        Point = bSurface && Support ? Surface.ImpactPoint : Eye + Direction * Distance;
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
    if (Kind == EICHousePiece::CornerPost)
    {
        const FVector2D Offset(Local.X - Out.Cell.X, Local.Y - Out.Cell.Y);
        Out.Rotation = Offset.X >= .5 ? (Offset.Y >= .5 ? 1 : 0) : (Offset.Y >= .5 ? 2 : 3);
    }
    else if (Out.UsesFloorEdge())
    {
        const FVector2D FromCenter(Local.X - Out.Cell.X - .5, Local.Y - Out.Cell.Y - .5);
        const bool bAlongX = FMath::Abs(FromCenter.X) >= FMath::Abs(FromCenter.Y);
        const double Offset = bAlongX ? FromCenter.X : FromCenter.Y;
        Out.Rotation = (bAlongX ? 0 : 1) + (Offset < 0 ? 2 : 0);
        if (const auto* Layout = GetHouseState(); Layout && FMath::Abs(Offset) >= .3 && !Layout->HasFloor(Out.Cell,Out.Storey))
        {
            const int32 Sign = Offset < 0 ? -1 : 1;
            const FIntPoint Neighbor = Out.Cell + (bAlongX ? FIntPoint(Sign, 0) : FIntPoint(0, Sign));
            if (Layout->HasFloor(Neighbor,Out.Storey))
            {
                Out.Cell = Neighbor;
                Out.Rotation = (Out.Rotation + 2) % 4;
            }
        }
        if (Out.Rotation == 0) Out.Cell.X -= Out.Span()-1;
        if (Out.Rotation == 1) Out.Cell.Y -= Out.Span()-1;
    }
    return FICHouseBuildState::InBounds(Out.Cell);
}

FGuid AICPlayerHouse::AimExisting(AICPlayerController& Controller, const FVector2D& Screen, bool bPreferFoundation) const
{
    FHitResult Hit;
    if (!TraceAim(Controller, Screen, Hit))
        return {};
    const AActor* Target = Hit.GetActor();
    const AActor* Parent = Target ? Target->GetAttachParentActor() : nullptr;
    for (const auto& Pair : Placed)
        if (Pair.Value == Target || Pair.Value == Parent)
        {
            const auto* Layout = GetHouseState();
            const auto* HitPart = Layout ? Layout->Find(Pair.Key) : nullptr;
            return HitPart && HitPart->IsPlayerPlacement() ? Pair.Key : FGuid();
        }
    return {};
}

FTransform AICPlayerHouse::PieceTransform(const FICHousePiece& Piece) const
{
    double Yaw = GetActorRotation().Yaw + Piece.Rotation * 90.0;
    FVector Pos = PieceCenter(Piece);
    if (Piece.bFreePlacement)
    {
        if (!Piece.SupportPieceID.IsValid() && FMath::IsNearlyZero(Piece.PlacementOffset.Z))
            GroundSupports(Piece, &Pos.Z);
        if (Piece.Kind != EICHousePiece::Bed) return FTransform(FRotator(0,Yaw,0),Pos);
    }
    if (Piece.Kind == EICHousePiece::CornerPost)
    {
        const FIntPoint Vertex = Piece.Corner();
        const FVector Corner = GetPlotTransform().TransformPosition(FVector(Vertex.X*Cell, Vertex.Y*Cell, 0.));
        Pos.X = Corner.X;
        Pos.Y = Corner.Y;
    }
    if (Piece.Kind == EICHousePiece::GardenTree || Piece.Kind == EICHousePiece::FarmPlot)
        GroundSupports(Piece, &Pos.Z);
    if (Piece.UsesFloorEdge())
        Pos += FRotator(0, Yaw, 0).Vector() * (Piece.Span() * Cell / 2);
    if (Piece.Kind == EICHousePiece::WallLamp)
        Pos += FVector(0,0,200) - FRotator(0, Yaw, 0).Vector() * 35;
    if (Piece.Kind == EICHousePiece::CeilingLamp)
        Pos.Z += StoreyHeight - 20;
    if (Piece.Kind == EICHousePiece::Roof)
    {
        Pos.Z += StoreyHeight;
        // The starter roof has a deep eave above its bounds origin. Seat it on
        // the upper wall rather than leaving the whole roof visibly suspended.
        if (Piece.Variant == TEXT("STARTER_CottageRoof")) Pos.Z -= 60.;
    }
    if (Piece.Kind == EICHousePiece::Beam) Pos.Z += WallHeight-25;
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
    if (Piece.Kind == EICHousePiece::Bed && BedClass && Piece.Variant.IsNone())
        return BedClass.GetDefaultObject()->Shape->GetRelativeTransform() * Result;
    if (Piece.Kind == EICHousePiece::FarmPlot)
    {
        const bool bTilled = FarmPlotClass && FarmPlotClass.GetDefaultObject()->GetTilledSoilMesh() == &Mesh;
        if (!bTilled) Result.AddToTranslation(FVector(0, 0, FarmSoilCenter));
        const double FarmScale = FarmWidthPerCell * Piece.Span() / 100;
        Result.SetScale3D(FVector(FarmScale, FarmScale, bTilled ? 1.0 : .24));
        return Result;
    }
    // Build assets vary in pivot, width and depth. Snap to the rendered bounds.
    const FBox Box = Mesh.GetBoundingBox();
    const FVector Bounds = Box.GetSize().ComponentMax(FVector(1));
    if (Piece.Kind == EICHousePiece::Foundation)
    {
        // Inset the sides under a floor tile so the two materials cannot share a plane.
        const FVector Scale = FVector(Width-1., Width-1., FICHouseBuildState::FoundationDepth) / Bounds;
        Result.SetScale3D(Scale);
        Result.AddToTranslation(-Result.GetRotation().RotateVector(
            FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Max.Z) * Scale) - FVector(0,0,1));
        return Result;
    }
    if (Piece.IsRoofSection()) return Result;
    if (Piece.Kind == EICHousePiece::CornerPost)
    {
        const FVector Scale = FVector(28, 28, StoreyHeight) / Bounds;
        Result.SetScale3D(Scale);
        Result.AddToTranslation(-Result.GetRotation().RotateVector(
            FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z) * Scale));
        return Result;
    }
    if (Piece.IsWorkshopPiece() || Piece.Kind == EICHousePiece::StorageChest)
    {
        const double Scale = Piece.Kind == EICHousePiece::Aquarium ? 0.77 : 1.0;
        Result.SetScale3D(FVector(Scale));
        Result.AddToTranslation(-Result.GetRotation().RotateVector(
            FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z)*Scale));
        return Result;
    }
    if (Piece.Kind == EICHousePiece::Stairs)
    {
        const bool bLongX = Bounds.X >= Bounds.Y;
        if (!bLongX) Result.ConcatenateRotation(FRotator(0,90,0).Quaternion());
        const auto* StairStyle = FICHouseStyleRow::Find(Piece);
        if (StairStyle && StairStyle->bReverseStairMesh)
            Result.ConcatenateRotation(FRotator(0,180,0).Quaternion());
        const double TreadHeight = StoreyHeight / (StairStyle ? FMath::Clamp(StairStyle->StairTreadRatio,.5f,1.f) : 1.f);
        const FVector Scale = (bLongX ? FVector(Cell*3,Cell,TreadHeight) : FVector(Cell,Cell*3,TreadHeight))/Bounds;
        Result.SetScale3D(Scale);
        Result.AddToTranslation(-Result.GetRotation().RotateVector(FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z)*Scale));
        return Result;
    }
    if (Piece.IsFurniture() || Piece.Kind == EICHousePiece::Roof || Piece.IsWallMounted())
    {
        if (Piece.IsFurniture() && Piece.Variant.IsNone()) return Result;
        if (Piece.Kind == EICHousePiece::Curtain && !Piece.bFreePlacement) Result.AddToTranslation(FVector(0,0,90));
        if (Piece.Kind == EICHousePiece::WallLamp) Result.ConcatenateRotation(FRotator(0,90,0).Quaternion());
        FIntPoint Footprint = Piece.FootprintSize();
        if (Piece.Rotation % 2 != 0) Swap(Footprint.X,Footprint.Y);
        double Scale = FMath::Min3(1.0,Cell*Footprint.X/Bounds.X,Cell*Footprint.Y/Bounds.Y);
        if (Piece.Kind == EICHousePiece::WallLamp || Piece.Kind == EICHousePiece::CeilingLamp)
        {
            const double FixtureSize = Piece.Kind == EICHousePiece::WallLamp ? 52. : 70.;
            Scale = FMath::Min(1., FixtureSize / Bounds.GetMax());
        }
        if (Piece.Kind == EICHousePiece::Roof && Piece.Span() > 2) Scale = 1.0;
        if (Piece.Kind == EICHousePiece::GardenTree) Scale = FMath::Min(Scale,700.0/Bounds.Z);
        if (Piece.Variant.ToString().StartsWith(TEXT("MX_")))
        {
            const double Height = Piece.Kind == EICHousePiece::Lamp ? 145. : Piece.Kind == EICHousePiece::Doll ? 38. :
                Piece.Kind == EICHousePiece::Bath ? 59. : Piece.Kind == EICHousePiece::Wardrobe ? 193. :
                Piece.Kind == EICHousePiece::Bookcase ? 177. : Piece.Kind == EICHousePiece::Dresser ? 98. :
                Piece.Kind == EICHousePiece::Sofa ? 96. : Piece.Kind == EICHousePiece::Chair ? 91. :
                Piece.Kind == EICHousePiece::Desk ? 77. : Piece.Kind == EICHousePiece::Bed ? 105. :
                Piece.Kind == EICHousePiece::Curtain ? 144. : Bounds.Z;
            Scale = FMath::Min3(Height/Bounds.Z,(Cell-9)*Footprint.X/Bounds.X,(Cell-9)*Footprint.Y/Bounds.Y);
        }
        Result.SetScale3D(FVector(Scale));
        const double MountZ = Piece.Kind == EICHousePiece::CeilingLamp ? Box.Max.Z : Box.Min.Z;
        Result.AddToTranslation(-Result.GetRotation().RotateVector(FVector(Box.GetCenter().X,Box.GetCenter().Y,MountZ)*Scale));
        return Result;
    }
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
    const bool bVerticalEdge = Piece.IsWall() || Piece.Kind == EICHousePiece::Railing;
    if (bVerticalEdge && Bounds.X > Bounds.Y)
        Result.ConcatenateRotation(FRotator(0, 90, 0).Quaternion());
    const auto* Style = bVerticalEdge ? FICHouseStyleRow::Find(Piece) : nullptr;
    const bool bFullPanel = Style && Style->bFullWallPanel;
    const bool bWindowInsert = Piece.Kind == EICHousePiece::Window && Style && !bFullPanel;
    const bool bDoorInsert = Piece.Kind == EICHousePiece::Doorway && !bFullPanel;
    const bool bStarterPanel = bFullPanel && Style->Theme == TEXT("StarterCottage");
    const double Height = Piece.Kind == EICHousePiece::Beam ? 25.0 :
        Piece.Kind == EICHousePiece::Railing ? 105.0 : bWindowInsert ? 132.0 : bDoorInsert ? 238.0 :
        StoreyHeight;
    const double VisibleWidth = bWindowInsert ? 142.0 : bDoorInsert ? 142.0 : Width;
    const double Thickness = bFullPanel ? FMath::Min(Bounds.X, Bounds.Y) : 20.0;
    const FVector Size = !bVerticalEdge ? FVector(Width, Width, StoreyHeight-WallHeight) :
        (Bounds.X > Bounds.Y ? FVector(VisibleWidth, Thickness, Height) : FVector(Thickness, VisibleWidth, Height));
    const FVector Scale = Size / Bounds;
    const FVector Center(Box.GetCenter().X, Box.GetCenter().Y, bVerticalEdge ? Box.Min.Z : Box.Max.Z);
    Result.SetScale3D(Scale);
    if (bWindowInsert) Result.AddToTranslation(FVector(0,0,94));
    Result.AddToTranslation(-Result.GetRotation().RotateVector(Center * Scale));
    return Result;
}

FTransform AICPlayerHouse::PlacedTransform(const FICHousePiece& Piece, const UStaticMesh& Mesh) const
{
    if (Piece.Kind == EICHousePiece::FarmPlot)
    {
        FTransform Transform = PieceTransform(Piece);
        Transform.AddToTranslation(FVector(0, 0, FarmActorHeight));
        Transform.SetScale3D(FVector(.6));
        return Transform;
    }
    if (Piece.Kind == EICHousePiece::PetFence || Piece.IsWorkshopPiece() || GetFurnitureClass(Piece.Kind))
    {
        FTransform Transform = PieceTransform(Piece);
        if (Piece.Kind == EICHousePiece::Aquarium) Transform.SetScale3D(FVector(.77));
        return Transform;
    }
    return MeshTransform(Piece, Mesh);
}

bool AICPlayerHouse::GroundSupports(const FICHousePiece& Piece, double* GroundZ) const
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HouseGround), false, this);
    if (HousePoint) Query.AddIgnoredActor(HousePoint);
    for (const auto& Pair : Placed)
        if (Pair.Value) Query.AddIgnoredActor(Pair.Value);
    FCollisionObjectQueryParams Objects(ECC_WorldStatic);
    const FVector At = PieceCenter(Piece);
    const double Radius = Cell * Piece.Span() * .35;
    double CenterZ = At.Z;
    for (const FVector2D Sample : {FVector2D(0, 0), FVector2D(-Radius, -Radius), FVector2D(Radius, Radius)})
    {
        const FVector Point = At + FRotator(0, GetActorRotation().Yaw, 0).RotateVector(FVector(Sample, 0));
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByObjectType(Hit, Point + FVector(0, 0, 45), Point - FVector(0, 0, 145), Objects, Query)
            || Hit.ImpactNormal.Z < .7 || Hit.ImpactPoint.Z > At.Z + 2)
            return false;
        if (Sample.IsZero()) CenterZ = Hit.ImpactPoint.Z;
    }
    if (GroundZ) *GroundZ = CenterZ;
    return true;
}

TSubclassOf<AICLifeObjectActor> AICPlayerHouse::GetFurnitureClass(EICHousePiece Kind) const
{
    if (Kind == EICHousePiece::Bed) return BedClass;
    if (Kind == EICHousePiece::Chair || Kind == EICHousePiece::Sofa) return ChairClass;
    if (Kind == EICHousePiece::Kitchen) return KitchenClass;
    return nullptr;
}

namespace
{
const FICHouseWorkshopRow* WorkshopPiece(EICHousePiece Kind)
{
    const auto* Table = LoadObject<UDataTable>(nullptr,
        TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_HouseWorkshop.DT_IC_HouseWorkshop"));
    if (!Table || Table->GetRowStruct() != FICHouseWorkshopRow::StaticStruct()) return nullptr;
    return Table->FindRow<FICHouseWorkshopRow>(FName(*StaticEnum<EICHousePiece>()->GetNameStringByValue(int64(Kind))),
        TEXT("House workshop"),false);
}
}

UStaticMesh* AICPlayerHouse::GetPieceMesh(const FICHousePiece& Piece) const
{
    if (const auto* Style = FICHouseStyleRow::Find(Piece)) return Style->Mesh.LoadSynchronous();
    if (Piece.Kind == EICHousePiece::StorageChest)
        if (const auto* Type = HouseStorageClass()) return Type->GetDefaultObject<AICPlayerStorage>()->Shape->GetStaticMesh();
    if (Piece.IsWorkshopPiece())
    {
        const auto* Row = WorkshopPiece(Piece.Kind);
        const UClass* Type = Row ? Row->ActorClass.LoadSynchronous() : nullptr;
        const auto* Default = Type ? Type->GetDefaultObject<AICInteractionActor>() : nullptr;
        return Default ? Default->Shape->GetStaticMesh() : nullptr;
    }
    if (Piece.Kind == EICHousePiece::PetFence)
        if (const auto* Rule = UICPetActivitySubsystem::Rules(HouseAtlasRegion)) return Rule->FenceMesh.LoadSynchronous();
    if (Piece.Kind == EICHousePiece::Floor) return FloorMesh;
    if (Piece.Kind == EICHousePiece::Wall) return WallMesh;
    if (Piece.Kind == EICHousePiece::Doorway) return DoorwayMesh;
    if (Piece.Kind == EICHousePiece::FarmPlot && FarmPlotClass)
    {
        const auto* Plot = FarmPlotClass.GetDefaultObject();
        if (auto* Tilled = Plot->GetTilledSoilMesh()) return Tilled;
        return Plot->Soil->GetStaticMesh();
    }
    if (const auto Type = GetFurnitureClass(Piece.Kind))
        if (const auto* CDO = Type->GetDefaultObject<AICLifeObjectActor>())
        {
            if (auto* Mesh = CDO->Shape->GetStaticMesh().Get()) return Mesh;
            // The legacy kitchen blueprint renders its counter through child components.
            if (Piece.Kind == EICHousePiece::Kitchen)
                return LoadObject<UStaticMesh>(nullptr, TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Props/CraftingTables/SM_Farm_CraftingTable_Module_01.SM_Farm_CraftingTable_Module_01"));
        }
    return nullptr;
}

bool AICPlayerHouse::CanPlace(const FICHousePiece& Candidate, FGuid Moving) const
{
    FICHousePiece Piece = Candidate;
    Piece.SetPlacementSize();
    if (!Piece.IsPlayerPlacement() || Piece.Storey != 0) return false;
    const auto Area = Piece.Footprint();
    const auto Cottage = FICHouseBuildState::CottageBounds();
    const bool bTouchesCottage = Area.Min.X < Cottage.Max.X && Area.Max.X > Cottage.Min.X &&
        Area.Min.Y < Cottage.Max.Y && Area.Max.Y > Cottage.Min.Y;
    const bool bIndoors = Piece.bFreePlacement ? Cottage.Contains(Piece.Cell) :
        Cottage.Contains(Area.Min) && Cottage.Contains(Area.Max - FIntPoint(1, 1));
    const bool bCottageFurnishing = Piece.IsCottageFurnishing();
    if ((!Piece.bFreePlacement && bTouchesCottage && !bIndoors) || (bIndoors && Piece.OccupiesGround()) ||
        (!bIndoors && (bCottageFurnishing || Piece.SupportPieceID.IsValid()))) return false;
    const FICHouseBuildState* Saved = GetHouseState();
    const auto* Style = FICHouseStyleRow::Find(Piece);
    if (!Saved || (!Piece.Variant.IsNone() && !Style) || !GetPieceMesh(Piece) ||
        (!Moving.IsValid() && Style && Style->bRetiredFromConstruction))
        return false;
    if (bIndoors && Piece.bFreePlacement)
    {
        const auto* Floor = Saved->Find(Piece.SupportPieceID);
        if (!Floor || Floor->Kind != EICHousePiece::Floor) return false;
    }
    if (!Moving.IsValid() && Saved->ConstructionStock.FindRef(Piece.GetStockID()) <= 0) return false;
    if (bCottageFurnishing && Saved->Pieces.ContainsByPredicate([&Piece, Moving](const FICHousePiece& Existing)
        { return Existing.ID != Moving && Existing.Kind == Piece.Kind && Existing.Variant == Piece.Variant; })) return false;
    if (Moving.IsValid())
    {
        Piece.ID = Moving;
        // Items resting on this object must be moved first, so they never float after a move.
        if (Piece.SupportPieceID == Moving || Saved->Pieces.ContainsByPredicate([Moving](const FICHousePiece& P)
            { return P.SupportPieceID == Moving; })) return false;
        const FICHousePiece* Old = Saved->Find(Moving);
        if (!Old || !Old->IsPlayerPlacement() || Old->Kind != Piece.Kind || Old->Variant != Piece.Variant)
            return false;
    }
    if (!Saved->CanPlace(Piece, Moving))
        return false;
    if (Piece.bFreePlacement)
    {
        const auto* Mesh = GetPieceMesh(Piece);
        if (!Mesh) return false;
        FBox Box = Mesh->GetBoundingBox().TransformBy(MeshTransform(Piece,*Mesh));
        const FVector Extent = (Box.GetExtent()-FVector(3)).ComponentMax(FVector(1));
        Box = FBox::BuildAABB(Box.GetCenter(),Extent);
        const FBox2D CottageArea(FVector2D(Cottage.Min) * Cell, FVector2D(Cottage.Max) * Cell);
        const auto Bounds = bIndoors ? CottageArea : GetPlotSizeCm(GetPlotTier());
        FBox2D PlacementBounds(ForceInit);
        // The rendered object, not just its pivot, must stay inside the purchased plot.
        for (int32 I=0;I<8;++I)
        {
            const FVector Corner((I&1)?Box.Max.X:Box.Min.X,(I&2)?Box.Max.Y:Box.Min.Y,(I&4)?Box.Max.Z:Box.Min.Z);
            PlacementBounds += FVector2D(GetPlotTransform().InverseTransformPosition(Corner));
        }
        if (!Bounds.ExpandBy(2.).IsInsideOrOn(PlacementBounds.Min) || !Bounds.ExpandBy(2.).IsInsideOrOn(PlacementBounds.Max) ||
            (!bIndoors && CottageArea.Intersect(PlacementBounds))) return false;
        if (IsPawnInWay(*GetWorld(),Box.GetCenter(),FQuat::Identity,Extent)) return false;
        for (const auto& Pair : Placed)
        {
            if (!Pair.Value || Pair.Key==Moving || Pair.Key==Piece.SupportPieceID) continue;
            const auto* Other=Saved->Find(Pair.Key);
            if (!Other || Other->IsFloorSurface() || Other->Kind==EICHousePiece::Roof) continue;
            TInlineComponentArray<UPrimitiveComponent*> Colliders;
            Pair.Value->GetComponents(Colliders);
            for (const auto* Component : Colliders)
                if (Component->IsCollisionEnabled() && Box.Intersect(Component->Bounds.GetBox())) return false;
        }
        return true;
    }
    if (Piece.OccupiesGround())
    {
        if (Piece.Kind == EICHousePiece::GardenTree)
        {
            double GroundZ;
            if (!GroundSupports(Piece, &GroundZ)) return false;
            FVector Center = PieceCenter(Piece);
            Center.Z = GroundZ + 100;
            return !IsPawnInWay(*GetWorld(), Center, FQuat::Identity, FVector(45,45,100));
        }
        const double HalfWidth = Cell * Piece.Span() / 2;
        return (Piece.Storey > 0 || GroundSupports(Piece)) && !IsPawnInWay(*GetWorld(),
            PieceCenter(Piece) - FVector(0, 0, 12), FRotator(0, GetActorRotation().Yaw, 0).Quaternion(),
            FVector(HalfWidth - 3, HalfWidth - 3, 12));
    }

    const FTransform Target = PieceTransform(Piece);
    const FIntPoint Size = Piece.FootprintSize();
    if (Piece.IsWallMounted() || Piece.Kind == EICHousePiece::CeilingLamp || Piece.Kind == EICHousePiece::Roof)
        return true;
    const FVector Bounds = Piece.Kind == EICHousePiece::CornerPost ? FVector(14,14,115) :
        Piece.IsWall() ? FVector(14, Cell * Piece.Span() / 2 - 12, 115) :
        Piece.Kind == EICHousePiece::Bed ? FVector(Size.X * Cell / 2 - 6, Size.Y * Cell / 2 - 6, 70) : FVector(110, 110, 70);
    const FVector Center = Target.GetLocation() + FVector(0, 0, Bounds.Z + 8);
    return !IsPawnInWay(*GetWorld(), Center, Piece.Kind == EICHousePiece::Bed ? GetPlotTransform().GetRotation() : Target.GetRotation(), Bounds);
}

bool AICPlayerHouse::Place(FICHousePiece Piece, AICPlayerController& Controller, FGuid Moving)
{
    Piece.SetPlacementSize();
    if (Builder.Get() != &Controller) return false;
    if (!CanPlace(Piece, Moving))
        return false;
    FICHouseBuildState Next = *GetHouseState();
    if (Moving.IsValid())
    {
        const int32 Index = Next.Pieces.IndexOfByPredicate([Moving](const FICHousePiece& Old) { return Old.ID == Moving; });
        Piece.ID = Moving;
        Piece.bLightOff = Next.Pieces[Index].bLightOff;
        Next.Pieces[Index] = Piece;
    }
    else
    {
        Piece.ID = FGuid::NewGuid();
        Next.Pieces.Add(Piece);
    }
    return Apply(Next, Controller);
}

bool AICPlayerHouse::CanDemolish(FGuid ID) const
{
    const FICHouseBuildState* Saved = GetHouseState();
    const FICHousePiece* Piece = Saved ? Saved->Find(ID) : nullptr;
    if (!Piece || !Piece->IsPlayerPlacement()) return false;
    auto Remaining = *Saved;
    Remaining.Remove(ID);
    if (!Remaining.IsValid()) return false;
    for (const auto& Removed : Saved->Pieces)
    {
        if (Remaining.Find(Removed.ID)) continue;
        if (Removed.Kind == EICHousePiece::FarmPlot && WorldState()->HasCropAt(FarmPointID(Removed.ID))) return false;
        if (Removed.Kind == EICHousePiece::PetFence && WorldState()->GetCodexState().Breeding.Contains(Removed.ID)) return false;
        if (Removed.Kind == EICHousePiece::StorageChest)
        {
            const auto Inventory = WorldState()->GetInventorySnapshot();
            if (const auto* Storage = Inventory.Storage.Find(TEXT("PlayerHome")))
                if (Storage->Slots.ContainsByPredicate([](const auto& Item) { return !Item.IsEmpty(); })) return false;
        }
        if (Removed.IsWorkshopPiece())
            if (const auto* Station = Cast<AICCraftingStation>(Placed.FindRef(Removed.ID)))
                for (const auto& Entry : WorldState()->ExportState().ProductionJobs)
                    if (Entry.Value.WorkAnchorID == Station->WorkAnchorID &&
                        (Entry.Value.Status == EICProductionJobStatus::Running || Entry.Value.Status == EICProductionJobStatus::Ready))
                        return false;
    }
    if (!Piece->IsFloorSurface()) return true;
    const double HalfWidth = Cell * Piece->Span() / 2;
    return !IsPawnInWay(*GetWorld(), PieceCenter(*Piece) + FVector(0, 0, 95), GetActorQuat(), FVector(HalfWidth, HalfWidth, 105));
}

bool AICPlayerHouse::Demolish(FGuid ID, AICPlayerController& Controller)
{
    if (Builder.Get() != &Controller || !CanDemolish(ID))
        return false;
    auto Next = *GetHouseState();
    Next.Remove(ID);
    return Apply(Next, Controller);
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

bool AICPlayerHouse::SetLightEnabled(FGuid ID, bool bEnabled, AICPlayerController& Controller)
{
    auto* State = WorldState();
    if (!State || Controller.GetWorldState() != State) return false;
    auto Next = State->GetPlayerHouse();
    auto* Piece = Next.Pieces.FindByPredicate([ID](const FICHousePiece& Entry) { return Entry.ID == ID; });
    if (!Piece || !Piece->IsLight()) return false;
    Piece->bLightOff = !bEnabled;
    if (!State->SetPlayerHouse(Next)) return false;
    Controller.bDirty = true;
    return true;
}

bool AICPlayerHouse::ReplaceWall(FGuid ID,EICHousePiece Kind,FName Variant,AICPlayerController& Controller)
{
    const auto* Layout = GetHouseState();
    const auto* Existing = Layout ? Layout->Find(ID) : nullptr;
    if (Builder.Get() != &Controller || !Existing) return false;
    const bool bRoof = Existing->Kind == EICHousePiece::Roof && Kind == EICHousePiece::Roof;
    const bool bWall = Existing->IsWall() &&
        (Kind == EICHousePiece::Wall || Kind == EICHousePiece::Doorway || Kind == EICHousePiece::Window);
    if (!bRoof && !bWall) return false;
    FICHousePiece Candidate = *Existing;
    Candidate.Kind = Kind;
    Candidate.Variant = Variant;
    const auto* Style = FICHouseStyleRow::Find(Candidate);
    if (!Style || !GetPieceMesh(Candidate)) return false;
    const bool bWallpaper = Kind == EICHousePiece::Wall;
    if (!bWallpaper)
    {
        Candidate.SetPlacementSize();
        if (Candidate.FootprintSize() != Existing->FootprintSize()) return false;
        if (bRoof && (Candidate.IsRoofSection() || Existing->IsRoofSection()) &&
            GetPieceMesh(Candidate) != GetPieceMesh(*Existing)) return false;
    }
    auto Next = *Layout;
    auto* Wall = Next.Pieces.FindByPredicate([ID](const FICHousePiece& Piece){ return Piece.ID == ID; });
    if (!Wall) return false;
    if (bWallpaper)
    {
        if (Wall->WallFinish == Variant) return false;
        Wall->WallFinish = Variant;
    }
    else
    {
        if (Wall->Kind == Candidate.Kind && Wall->Variant == Candidate.Variant) return false;
        *Wall = Candidate;
    }
    auto* State = WorldState();
    if (!State || !State->SetPlayerHouse(Next)) return false;
    if (auto* Actor = Placed.FindRef(ID).Get()) Actor->Destroy();
    Placed.Remove(ID);
    Rebuild();
    Controller.bDirty = true;
    return true;
}

void AICPlayerHouse::Preview(const FICHousePiece* Piece, FLinearColor Tint, bool bHighlightExisting)
{
    UStaticMesh* Mesh = Piece ? GetPieceMesh(*Piece) : nullptr;
    Ghost->SetVisibility(Mesh != nullptr);
    const bool bFloor = Mesh && Piece->IsFloorSurface();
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
    const auto* Style = FICHouseStyleRow::Find(Piece);
    UClass* FunctionalClass=Style?Style->PlacementClass.LoadSynchronous():nullptr;
    if(FunctionalClass&&(FunctionalClass->IsChildOf(AICCraftingStation::StaticClass())||FunctionalClass->IsChildOf(AICGrowthDesk::StaticClass())||FunctionalClass->IsChildOf(AICPetEssenceCombiner::StaticClass())))
    {
        const FTransform Transform=PlacedTransform(Piece,*Mesh);
        auto* Actor=GetWorld()->SpawnActorDeferred<AActor>(FunctionalClass,Transform,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!Actor)return nullptr;
        if(auto* Station=Cast<AICCraftingStation>(Actor))Station->StationInstanceID=Piece.ID;
        Actor->FinishSpawning(Transform);return Actor;
    }
    if (Piece.Kind == EICHousePiece::StorageChest)
    {
        UClass* Type = HouseStorageClass();
        if (!Type) return nullptr;
        const auto Transform = PlacedTransform(Piece, *Mesh);
        auto* Chest = GetWorld()->SpawnActorDeferred<AICPlayerStorage>(Type, Transform, this, nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Chest) return nullptr;
        Chest->ContainerID = TEXT("PlayerHome");
        Chest->bHome = true;
        Chest->RequiredExtraStorage = 0;
        Chest->FinishSpawning(Transform);
        return Chest;
    }
    if (Piece.IsWorkshopPiece())
    {
        const auto* Row = WorkshopPiece(Piece.Kind);
        const auto Type = Row ? Row->ActorClass.LoadSynchronous() : nullptr;
        if (!Type) return nullptr;
        const FTransform Transform = PlacedTransform(Piece, *Mesh);
        auto* Actor = GetWorld()->SpawnActorDeferred<AICInteractionActor>(Type,Transform,this,nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Actor) return nullptr;
        if (auto* Aquarium = Cast<AICAquarium>(Actor)) Aquarium->PieceID = Piece.ID;
        if (auto* Station = Cast<AICCraftingStation>(Actor))
        {
            Station->StationInstanceID=Piece.ID;
            Station->RecipeAnchorID=Station->WorkAnchorID;
            Station->WorkAnchorID=FName(*(TEXT("HOUSE_WORK_")+Piece.ID.ToString(EGuidFormats::Digits)));
        }
        Actor->FinishSpawning(Transform);
        return Actor;
    }
    if (Piece.Kind == EICHousePiece::PetFence)
    {
        const FTransform Transform = PlacedTransform(Piece, *Mesh);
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
        const double SoilOffset = Farm->GetTilledSoilMesh() ? 0.0 : FarmSoilCenter;
        Farm->ConfigureBuiltPlot(FarmWidthPerCell * Piece.Span(), Transform.GetLocation().Z + SoilOffset - FarmActorHeight);
        return Farm;
    }
    UClass* PlacementClass = Style ? Style->PlacementClass.LoadSynchronous() : nullptr;
    auto FurnitureClass = GetFurnitureClass(Piece.Kind);
    if (FurnitureClass && PlacementClass && PlacementClass->IsChildOf(AICLifeObjectActor::StaticClass()))
        FurnitureClass = PlacementClass;
    if (FurnitureClass)
    {
        const FTransform Transform = PlacedTransform(Piece, *Mesh);
        auto* Object = GetWorld()->SpawnActorDeferred<AICLifeObjectActor>(FurnitureClass, Transform, this, nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Object) return nullptr;
        Object->ObjectID = FName(*FString::Printf(TEXT("HOUSE_%s"), *Piece.ID.ToString(EGuidFormats::Digits)));
        Object->RegionID = HouseRegion;
        const bool bStyledFurniture = Style && (PlacementClass || Piece.Variant.ToString().StartsWith(TEXT("MX_")));
        // Every bed installed in the player's house is usable without NPC assignment or affinity.
        Object->bPlayerCanSleep = Piece.Kind == EICHousePiece::Bed;
        if (Object->bPlayerCanSleep)
        {
            Object->ObjectType = EICLifeObjectType::Bed;
            Object->OwnerNPCID = NAME_None;
        }
        if (bStyledFurniture && (Piece.Kind == EICHousePiece::Chair || Piece.Kind == EICHousePiece::Sofa))
        {
            Object->ObjectType = EICLifeObjectType::Seat;
            Object->bPlayerCanSit = true;
            if (Object->SeatMontages.IsEmpty())
                Object->SeatMontages = {
                    LoadObject<UAnimMontage>(nullptr,TEXT("/Game/IsekaiClass/Animation/Player/MainMale/LifeAnim/AM_Life_Sit_M.AM_Life_Sit_M")),
                    LoadObject<UAnimMontage>(nullptr,TEXT("/Game/IsekaiClass/Animation/Player/MainFemale/LifeAnim/AM_Life_Sit_F.AM_Life_Sit_F"))
                };
        }
        Object->InteractionText = FText::GetEmpty();
        Object->Label->SetVisibility(false);
        Object->FinishSpawning(Transform);
        if (Style)
        {
            Object->Shape->SetStaticMesh(Mesh);
            Object->Shape->SetWorldTransform(MeshTransform(Piece,*Mesh));
        }
        return Object;
    }
    FActorSpawnParameters Params;
    Params.Owner = this;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if (!PlacementClass)
        PlacementClass = AICHouseFurnishing::Supports(Piece.Kind) ? AICHouseFurnishing::StaticClass() : AActor::StaticClass();
    AActor* Actor = GetWorld()->SpawnActor<AActor>(PlacementClass, Params);
    if (!Actor)
        return nullptr;
    auto* Furnishing = Cast<AICHouseFurnishing>(Actor);
    auto* StaticActor = Cast<AStaticMeshActor>(Actor);
    auto* MeshComponent = Furnishing ? Furnishing->Shape.Get() : StaticActor ? StaticActor->GetStaticMeshComponent() : nullptr;
    const bool bCreateMesh = !MeshComponent;
    if (bCreateMesh)
    {
        MeshComponent = NewObject<UStaticMeshComponent>(Actor);
        Actor->SetRootComponent(MeshComponent);
        Actor->AddInstanceComponent(MeshComponent);
    }
    MeshComponent->SetMobility(EComponentMobility::Movable);
    MeshComponent->SetStaticMesh(Mesh);
    const bool bAutomaticDoor = Piece.Kind == EICHousePiece::Doorway;
    const bool bFullPanel = Style && Style->bFullWallPanel;
    MeshComponent->SetCollisionProfileName(Piece.IsWallMounted() || bAutomaticDoor ? TEXT("NoCollision") : TEXT("BlockAll"));
    if (Piece.IsWallMounted() || Piece.Kind == EICHousePiece::CeilingLamp)
    {
        MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        MeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
        MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    }
    if (Style)
        if (auto* Finish = Style->Finish.LoadSynchronous()) MeshComponent->SetMaterial(Piece.IsRoofSection() ? 2 : 0, Finish);
    UMaterialInterface* WallMaterial = nullptr;
    if (Piece.IsWall() && (Style || !Piece.WallFinish.IsNone()))
    {
        FICHousePiece Surface;
        Surface.Kind = EICHousePiece::Wall;
        Surface.Variant = Piece.WallFinish;
        if (Surface.Variant.IsNone() && Style && Style->Theme != TEXT("Original"))
            Surface.Variant = FName(*(FString(Piece.Variant.ToString().StartsWith(TEXT("MX_")) ? TEXT("MX_") : TEXT("")) +
                Style->Theme.ToString() + TEXT("_Wall")));
        if (const auto* Finish = FICHouseStyleRow::Find(Surface))
            if (auto* Panel = Finish->Mesh.LoadSynchronous())
                WallMaterial = Panel->GetMaterial(0);
        if (WallMaterial && Piece.Kind == EICHousePiece::Wall && !Piece.WallFinish.IsNone())
            MeshComponent->SetMaterial(0,WallMaterial);
    }
    if (bCreateMesh) MeshComponent->RegisterComponent();
    const FTransform Placement = PieceTransform(Piece);
    const FTransform Appearance = MeshTransform(Piece,*Mesh);
    Actor->SetActorTransform(Appearance);
    if (Furnishing) Furnishing->Configure(Piece, Placement, Appearance);
    if (Piece.Kind == EICHousePiece::Wall)
    {
        // The grid defines the solid panel even when the source mesh has sparse collision.
        const bool bStarterPanel = bFullPanel && Style->Theme == TEXT("StarterCottage");
        const double Height = StoreyHeight;
        const FVector MeshSize = Mesh->GetBoundingBox().GetSize();
        const double Thickness = bFullPanel ? FMath::Min(MeshSize.X, MeshSize.Y) : 20.;
        auto* Panel = NewObject<UBoxComponent>(Actor);
        Actor->AddInstanceComponent(Panel);
        Panel->SetupAttachment(Actor->GetRootComponent());
        Panel->SetAbsolute(false, false, true);
        Panel->SetBoxExtent(FVector(Thickness/2, Cell*Piece.Span()/2, Height/2));
        Panel->SetCollisionProfileName(TEXT("BlockAll"));
        Panel->RegisterComponent();
        Panel->SetWorldLocationAndRotation(Placement.GetLocation()+FVector(0,0,Height/2), Placement.GetRotation());
        MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    if (Piece.Kind == EICHousePiece::WallLamp || Piece.Kind == EICHousePiece::CeilingLamp)
    {
        const FBox Bounds = Mesh->GetBoundingBox();
        auto* Selection = NewObject<UBoxComponent>(Actor);
        Actor->AddInstanceComponent(Selection);
        Selection->SetupAttachment(Actor->GetRootComponent());
        Selection->SetAbsolute(false, false, true);
        Selection->SetBoxExtent((Bounds.GetExtent() * Appearance.GetScale3D()).ComponentMax(FVector(9)));
        Selection->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Selection->SetCollisionResponseToAllChannels(ECR_Ignore);
        Selection->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        Selection->RegisterComponent();
        Selection->SetWorldLocationAndRotation(Appearance.TransformPosition(Bounds.GetCenter()), Appearance.GetRotation());
    }
    if (Piece.Kind == EICHousePiece::Stairs && Style)
    {
        MeshComponent->SetCollisionProfileName(TEXT("NoCollision"));
        // The player can step up 20 cm; leave headroom for collision tolerances.
        AttachStairCollision(*Actor, Placement, Cell*3, Cell-6, StoreyHeight, 20);
    }
    if (bAutomaticDoor || (Style && Piece.Kind == EICHousePiece::Window && !bFullPanel))
    {
        const FTransform Slot = PieceTransform(Piece);
        UStaticMesh* Panel = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (!WallMaterial && WallMesh) WallMaterial = WallMesh->GetMaterial(0);
        const auto AddPanel = [Actor,Panel,WallMaterial,&Slot,bFullPanel](double Side,double Height,double Width,double Length)
        {
            auto* Closure = NewObject<UStaticMeshComponent>(Actor);
            Actor->AddInstanceComponent(Closure);
            Closure->SetupAttachment(Actor->GetRootComponent());
            Closure->SetMobility(EComponentMobility::Movable);
            Closure->SetAbsolute(false,false,true);
            Closure->SetStaticMesh(Panel);
            if (WallMaterial) Closure->SetMaterial(0,WallMaterial);
            Closure->SetCollisionProfileName(TEXT("BlockAll"));
            if (bFullPanel) Closure->SetVisibility(false);
            Closure->RegisterComponent();
            Closure->SetWorldTransform(FTransform(Slot.GetRotation(),Slot.TransformPosition(FVector(0,Side,Height)),
                FVector(20,Width,Length)/100.));
        };
        const double ClearWidth = bAutomaticDoor ? (bFullPanel ? 170.0 : 116.0) : 140.0;
        const double PanelWidth = Cell * Piece.Span();
        const double SideWidth = (PanelWidth-ClearWidth)/2;
        AddPanel(-(PanelWidth-SideWidth)/2,StoreyHeight/2,SideWidth,StoreyHeight);
        AddPanel((PanelWidth-SideWidth)/2,StoreyHeight/2,SideWidth,StoreyHeight);
        const double OpeningHeight = bFullPanel ? 210.0 : 226.0;
        AddPanel(0,(StoreyHeight+OpeningHeight)/2,ClearWidth,StoreyHeight-OpeningHeight);
        if (!bAutomaticDoor) AddPanel(0,47,ClearWidth,94);
    }
    if (bAutomaticDoor)
    {
        if (bFullPanel && Piece.Storey == 0 && Piece.Variant != TEXT("STARTER_CottageDoor"))
        {
            constexpr double Run = 180.;
            constexpr double Width = 170.;
            const FVector StepCenter = Placement.GetLocation()+Placement.GetRotation().GetForwardVector()*(Run/2);
            FCollisionQueryParams GroundQuery(SCENE_QUERY_STAT(HouseThreshold), false, Actor);
            GroundQuery.AddIgnoredActor(this);
            for (const auto& Pair : Placed)
                if (Pair.Value) GroundQuery.AddIgnoredActor(Pair.Value);
            FHitResult Ground;
            if (GetWorld()->LineTraceSingleByObjectType(Ground, StepCenter+FVector(0,0,35), StepCenter-FVector(0,0,170),
                FCollisionObjectQueryParams(ECC_WorldStatic), GroundQuery))
            {
                const double Rise = StepCenter.Z-Ground.ImpactPoint.Z;
                if (Rise > 25.)
                {
                    const auto Inward = (Placement.GetRotation()*FRotator(0,180,0).Quaternion());
                    const FVector StepBase(StepCenter.X,StepCenter.Y,Ground.ImpactPoint.Z);
                    FICHousePiece Stair;
                    Stair.Kind = EICHousePiece::Stairs;
                    Stair.Variant = TEXT("STARTER_CottageStairs");
                    if (auto* Treads = GetPieceMesh(Stair))
                    {
                        const auto Box = Treads->GetBoundingBox();
                        const auto Size = Box.GetSize().ComponentMax(FVector(1));
                        const bool bLongX = Size.X >= Size.Y;
                        const auto Rotation = bLongX ? Inward : Inward*FRotator(0,90,0).Quaternion();
                        const auto Scale = (bLongX ? FVector(Run,Width,Rise) : FVector(Width,Run,Rise))/Size;
                        const FVector Pivot(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z);
                        AttachTrimMesh(*Actor, *Treads, FTransform(Rotation, StepBase-Rotation.RotateVector(Pivot*Scale), Scale));
                    }
                    AttachStairCollision(*Actor, FTransform(Inward,StepBase), Run, Width, Rise, FMath::CeilToInt(Rise/20.));
                }
            }
        }
        FTransform DoorTransform = PieceTransform(Piece);
        DoorTransform.ConcatenateRotation(FRotator(0,90,0).Quaternion());
        UClass* DoorBlueprint = LoadClass<AICRoyalCityDoor>(nullptr,
            TEXT("/Game/IsekaiClass/World/Maps/R5_City/Interiors/BP_R05_HouseDoor.BP_R05_HouseDoor_C"));
        if (auto* Door = GetWorld()->SpawnActorDeferred<AICRoyalCityDoor>(DoorBlueprint ? DoorBlueprint : AICRoyalCityDoor::StaticClass(),DoorTransform,
            Actor,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
        {
            Door->FrameMesh = nullptr;
            if (auto* StyledLeaf = Style ? Style->AccessoryMesh.LoadSynchronous() : nullptr)
                Door->DoorMesh = StyledLeaf;
            else if (!Style || !Door->DoorMesh)
                Door->DoorMesh = LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Buildings/HouseModules/Greenhouse/SM_Farm_GlassModule_Door_01.SM_Farm_GlassModule_Door_01"));
            Door->LeafHalfWidth = bFullPanel ? 84.f : 57.f;
            Door->FitLeafHeight = bFullPanel ? 209.f : 225.f;
            Door->FinishSpawning(DoorTransform);
            Door->AttachToActor(Actor,FAttachmentTransformRules::KeepWorldTransform);
            Actor->OnDestroyed.AddDynamic(Door,&AICRoyalCityDoor::DestroyAttachedDoor);
        }
    }
    if (Furnishing && Piece.Kind == EICHousePiece::Window && Piece.Variant.ToString().StartsWith(TEXT("MX_")))
    {
        static const FString Pack(TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm"));
        auto* Glass = LoadObject<UMaterialInterface>(nullptr,*(Pack + TEXT("/Materials/Buildings/MI_Farm_MetalTrim_Glass.MI_Farm_MetalTrim_Glass")));
        if (Glass)
        {
            auto* Pane = NewObject<UStaticMeshComponent>(Actor);
            Actor->AddInstanceComponent(Pane);
            Pane->SetupAttachment(MeshComponent);
            Pane->SetAbsolute(false,false,true);
            Pane->SetMobility(EComponentMobility::Movable);
            Pane->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            Pane->SetMaterial(0,Glass);
            Pane->SetCollisionProfileName(TEXT("NoCollision"));
            Pane->RegisterComponent();
            Pane->SetWorldTransform(FTransform(Placement.GetRotation(),Placement.GetLocation()+FVector(0,0,160),
                FVector(.018,1.34,1.23)));
        }
    }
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
    const FTransform Plot = GetPlotTransform();
    const double NewFloorOffset = MeasureCottageFloorOffset(Plot);
    const bool bSamePlot = RenderedPlot.Equals(Plot, .01) && FMath::IsNearlyEqual(CottageFloorOffset, NewFloorOffset, .01);
    CottageFloorOffset = NewFloorOffset;
    TMap<FGuid, const FICHousePiece*> Desired;
    Desired.Reserve(Layout->Pieces.Num());
    for (const auto& Piece : Layout->Pieces) Desired.Add(Piece.ID, &Piece);
    for (auto It = Placed.CreateIterator(); It; ++It)
    {
        const auto* Found = Desired.Find(It.Key());
        const auto* Before = RenderedPieces.Find(It.Key());
        auto* Actor = It.Value().Get();
        if (bSamePlot && IsValid(Actor) && Found && Before &&
            FICHousePiece::StaticStruct()->CompareScriptStruct(Before, *Found, 0)) continue;
        if (IsValid(Actor)) Actor->Destroy();
        RenderedPieces.Remove(It.Key());
        It.RemoveCurrent();
    }
    for (const auto& Piece : Layout->Pieces)
        if (!Placed.Contains(Piece.ID))
            if (auto* Actor = SpawnPiece(Piece))
            {
                Placed.Add(Piece.ID, Actor);
                RenderedPieces.Add(Piece.ID, Piece);
            }
    RenderedPlot = Plot;
    SetBuildCutaway(BuildCutaway);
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
    const double Now = User->GetPlaySecond();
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
