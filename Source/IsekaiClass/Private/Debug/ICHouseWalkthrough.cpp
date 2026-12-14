// 집 내부의 이동과 구성을 검토하기 위한 테스트 도구입니다.
// 지정한 위치와 시점에서 집 안을 확인하는 데 사용됩니다.

#include "Debug/ICCharacterSetupLibrary.h"

#include "Components/StaticMeshComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Life/World/ICHouseStyleRow.h"
#include "Life/World/ICPlayerHouse.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "StaticMeshResources.h"

AICPlayerHouse* UICCharacterSetupLibrary::PrepareHousingWalkthrough(UWorld* World,FName Theme)
{
#if WITH_EDITOR
    if (!World || World->WorldType != EWorldType::PIE || Theme.IsNone()) return nullptr;
    auto* Controller = Cast<AICPlayerController>(World->GetFirstPlayerController());
    auto* State = Controller ? Controller->GetWorldState() : nullptr;
    if (!State) return nullptr;
    static const FName ReviewTag(TEXT("IC.HouseExpansionWalkthrough"));
    for (TActorIterator<AActor> It(World);It;++It)
        if (It->ActorHasTag(ReviewTag)) It->Destroy();
    constexpr double Cell = FICHouseBuildState::CellSize;
    const FVector Origin(21000.,13000.,1320.);
    auto* House = World->SpawnActorDeferred<AICPlayerHouse>(AICPlayerHouse::StaticClass(),FTransform(Origin),
        nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!House) return nullptr;
    House->Tags.Add(ReviewTag);
    House->PlotOffset = FVector::ZeroVector;
    FICHouseBuildState Layout;
    const auto Add = [&Layout,Theme](EICHousePiece Kind,FIntPoint Cell,uint8 Storey=0,uint8 Rotation=0)
    {
        FICHousePiece Part;
        Part.ID=FGuid::NewGuid(); Part.Cell=Cell; Part.Storey=Storey; Part.Rotation=Rotation; Part.Kind=Kind;
        Part.SetPlacementSize();
        const UEnum* Types = StaticEnum<EICHousePiece>();
        const FString KindKey = Types->GetNameStringByValue(int64(Kind));
        Part.Variant = Theme == TEXT("Original") ? FName(*(TEXT("BASE_") + KindKey + TEXT("_01"))) :
            FName(*(TEXT("MX_") + Theme.ToString() + TEXT("_") + KindKey));
        if (!FICHouseStyleRow::Find(Part))
        {
            Part.Variant = FName(*(Theme.ToString()+TEXT("_")+Types->GetNameStringByValue(int64(Kind))));
            if (!FICHouseStyleRow::Find(Part)) Part.Variant = NAME_None;
        }
        if (Part.Variant.IsNone() && Kind != EICHousePiece::Floor && Kind != EICHousePiece::Wall) return false;
        if (!Layout.CanPlace(Part)) return false;
        Layout.Pieces.Add(Part);
        return true;
    };
    for (int32 X=20;X<=28;++X)
        for (int32 Y=-11;Y<=-6;++Y)
            if (!Add(EICHousePiece::Floor,{X,Y})) return nullptr;
    for (int32 X=25;X<=28;++X)
    {
        if (!Add(EICHousePiece::Wall,{X,-8},0,1) || !Add(EICHousePiece::Floor,{X,-8},1) ||
            !Add(EICHousePiece::Wall,{X,-9},0,3) || !Add(EICHousePiece::Floor,{X,-9},1))
            return nullptr;
    }
    if (!Add(EICHousePiece::Stairs,{22,-8})) return nullptr;
    Add(EICHousePiece::Railing,{26,-8},1,1);
    Add(EICHousePiece::Window,{25,-11},0,3);
    Add(EICHousePiece::Curtain,{25,-11},0,3);
    Add(EICHousePiece::Doorway,{20,-7},0,2);
    Add(EICHousePiece::Bed,{21,-10});
    Add(EICHousePiece::Bath,{24,-10});
    Add(EICHousePiece::Desk,{25,-10});
    Add(EICHousePiece::Wardrobe,{26,-10});
    Add(EICHousePiece::Dresser,{26,-9});
    Add(EICHousePiece::Sofa,{24,-7});
    Add(EICHousePiece::Chair,{28,-6});
    Add(EICHousePiece::Lamp,{26,-7});
    Add(EICHousePiece::Doll,{27,-7});
    Add(EICHousePiece::Bookcase,{27,-9},1);
    const FVector Ground = Origin + FVector(Cell*24.5,-Cell*8.5,-30);
    auto* Platform = World->SpawnActor<AStaticMeshActor>(Ground,FRotator::ZeroRotator);
    if (!Platform) return nullptr;
    Platform->Tags.Add(ReviewTag);
    auto* Base = Platform->GetStaticMeshComponent();
    Base->SetMobility(EComponentMobility::Movable);
    Base->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Platform->SetActorScale3D(FVector(22,15,.6));
    Base->SetCollisionProfileName(TEXT("BlockAll"));
    if (!State->SetPlayerHouse(Layout)) return nullptr;
    House->FinishSpawning(FTransform(Origin));
    return House;
#else
    return nullptr;
#endif
}

AActor* UICCharacterSetupLibrary::GetHousingReviewPiece(AICPlayerHouse* House,FName Kind)
{
#if WITH_EDITOR
    const auto* Layout = House && House->GetWorld()->WorldType==EWorldType::PIE ? House->GetHouseState() : nullptr;
    if (!Layout) return nullptr;
    const UEnum* Types = StaticEnum<EICHousePiece>();
    for (const auto& Piece : Layout->Pieces)
        if (FName(*Types->GetNameStringByValue(int64(Piece.Kind)))==Kind)
            if (const auto* Found = House->Placed.Find(Piece.ID)) return Found->Get();
#endif
    return nullptr;
}

FVector UICCharacterSetupLibrary::MeasureHousingStair(UStaticMesh* Mesh)
{
#if WITH_EDITOR
    if (!Mesh || !Mesh->GetRenderData() || Mesh->GetRenderData()->LODResources.IsEmpty())
        return FVector::ZeroVector;
    const auto& LOD = Mesh->GetRenderData()->LODResources[0];
    const FIndexArrayView Indices = LOD.IndexBuffer.GetArrayView();
    const auto& Vertices = LOD.VertexBuffers.PositionVertexBuffer;
    const FBox Bounds = Mesh->GetBoundingBox();
    const FVector Size = Bounds.GetSize().ComponentMax(FVector(1.));
    const FVector Center = Bounds.GetCenter();
    const bool bLongX = Size.X >= Size.Y;
    const int32 Long = bLongX ? 0 : 1;
    const int32 Short = 1-Long;
    double Ends[2] = {Bounds.Min.Z,Bounds.Min.Z};
    for (int32 I=0;I+2<Indices.Num();I+=3)
    {
        const FVector P(Vertices.VertexPosition(Indices[I]));
        const FVector Q(Vertices.VertexPosition(Indices[I+1]));
        const FVector R(Vertices.VertexPosition(Indices[I+2]));
        const FVector Normal = FVector::CrossProduct(Q-P,R-P);
        if (Normal.SizeSquared() < 1.0 || FMath::Abs(Normal.GetSafeNormal().Z) < .79) continue;
        const FVector At = (P+Q+R)/3.;
        if (FMath::Abs(At[Short]-Center[Short]) > Size[Short]*.32) continue;
        const double Along = (At[Long]-Bounds.Min[Long])/Size[Long];
        if (Along < .24) Ends[0] = FMath::Max(Ends[0],At.Z);
        if (Along > .76) Ends[1] = FMath::Max(Ends[1],At.Z);
    }
    if (FMath::Abs(Ends[1]-Ends[0]) < Size.Z*.25) return FVector::ZeroVector;
    const bool bReverse = bLongX ? Ends[0]>Ends[1] : Ends[0]<Ends[1];
    const double Ratio = FMath::Clamp((FMath::Max(Ends[0],Ends[1])-Bounds.Min.Z)/Size.Z,.5,1.);
    return FVector(bReverse ? 1. : 0.,Ratio,FMath::Abs(Ends[1]-Ends[0]));
#else
    return FVector::ZeroVector;
#endif
}

bool UICCharacterSetupLibrary::PreserveHousingSourceMesh(UStaticMesh* Mesh)
{
#if WITH_EDITOR
    if (!Mesh || !Mesh->IsSourceModelValid(0)) return false;
    auto& Build = Mesh->GetSourceModel(0).BuildSettings;
    auto& Nanite = Mesh->GetNaniteSettings();
    if (!Nanite.bEnabled && Nanite.FallbackPercentTriangles == 1.f && Nanite.FallbackRelativeError == 0.f &&
        Build.bUseFullPrecisionUVs && Build.bUseHighPrecisionTangentBasis && Build.bRecomputeTangents && !Build.bRecomputeNormals)
        return false;
    Nanite.bEnabled = false;
    Nanite.FallbackTarget = ENaniteFallbackTarget::PercentTriangles;
    Nanite.FallbackPercentTriangles = 1.f;
    Nanite.FallbackRelativeError = 0.f;
    Build.bUseFullPrecisionUVs = true;
    Build.bUseHighPrecisionTangentBasis = true;
    Build.bRecomputeNormals = false;
    Build.bRecomputeTangents = true;
    Build.bUseMikkTSpace = true;
    Mesh->Build(true);
    Mesh->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}
