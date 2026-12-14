// 플레이어 집 안에서 사용하는 생활 오브젝트를 구현합니다.
// 가구나 설비를 누르면 수면, 보관 등 각 기능의 담당 시스템으로 요청을 전달합니다.

#include "Life/World/ICPlayerHomeActors.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Core/Controller/ICPlayerController.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "TimerManager.h"
#include "Inventory/Actors/ICChestPresentationComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
AICFarmPlot::AICFarmPlot()
{
    LifeType=EICDefinitionType::Crop;bPlantingPlot=true;DefinitionID=NAME_None;
    InteractionText=NSLOCTEXT("ICFarm","EmptyPlot","빈 밭 · 씨앗 심기");
    Soil=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Soil"));Soil->SetupAttachment(Shape);
    Soil->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Soil->SetAbsolute(false,false,true);Soil->SetRelativeScale3D(FVector(2.1,2.1,.12));Soil->SetRelativeLocation(FVector(0,0,-80));Soil->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    VisualMesh->SetRelativeLocation(FVector(0,0,-83.333));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Furrow(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Tilth(
        TEXT("/Game/IsekaiClass/Life/Farming/Meshes/SM_IC_TilledGarden.SM_IC_TilledGarden"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> VillageSoil(TEXT("/Game/IsekaiClass/World/SampleLevel/Asian_Village/materials/building_materials/base_materials/MI_soil_01_Inst.MI_soil_01_Inst"));
    FurrowMesh = Furrow.Object;
    TilledSoilMesh = Tilth.Object;
    FarmSoilMaterial = VillageSoil.Object;
}

void AICFarmPlot::ConfigureBuiltPlot(double Width, double GroundZ)
{
    const FVector Center(GetActorLocation().X, GetActorLocation().Y, GroundZ);
    Soil->SetWorldLocation(Center);
    Soil->SetRelativeScale3D(FVector(Width / 100, Width / 100, .24));
    if (FarmSoilMaterial) Soil->SetMaterial(0, FarmSoilMaterial);
    Soil->SetCanEverAffectNavigation(false);
    Soil->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Soil->SetCollisionResponseToAllChannels(ECR_Ignore);
    Soil->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

    if (TilledSoilMesh)
    {
        Soil->SetStaticMesh(TilledSoilMesh);
        Soil->SetMaterial(0, TilledSoilMesh->GetMaterial(0));
        Soil->SetWorldScale3D(FVector(Width / 100, Width / 100, 1));
        // Root the crop on the central ridge, independently of the interaction cube's scale.
        PlantingGroundOffset = GroundZ + 14 - (GetActorLocation().Z - 83.333 * Shape->GetComponentScale().Z);
        RefreshLife();
        return;
    }
    if (!FurrowMesh || !FarmSoilMaterial) return;
    constexpr int32 RowCount = 5;
    const double Spacing = Width / RowCount;
    const FQuat Rotation = GetActorQuat() * FRotator(90, 0, 0).Quaternion();
    for (int32 Row = 0; Row < RowCount; ++Row)
    {
        auto* Ridge = NewObject<UStaticMeshComponent>(this);
        AddInstanceComponent(Ridge);
        Ridge->SetupAttachment(Shape);
        Ridge->SetAbsolute(true, true, true);
        Ridge->SetStaticMesh(FurrowMesh);
        Ridge->SetMaterial(0, FarmSoilMaterial);
        Ridge->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Ridge->SetCanEverAffectNavigation(false);
        const FVector Offset = GetActorQuat().RotateVector({0, (Row - (RowCount - 1) * .5) * Spacing, 9});
        Ridge->SetWorldTransform(FTransform(Rotation, Center + Offset, {.35, Spacing * .0082, (Width - 28) / 100}));
        Ridge->RegisterComponent();
    }
    PlantingGroundOffset = 19;
    RefreshLife();
}
AICPlayerStorage::AICPlayerStorage(){Action=TEXT("Storage");ContainerID=TEXT("PlayerHome");InteractionText=NSLOCTEXT("ICHome","Storage","개인 창고");ChestPresentation=CreateDefaultSubobject<UICChestPresentationComponent>(TEXT("ChestPresentation"));ChestPresentation->SetupAttachment(Shape);}
AICPlayerBed::AICPlayerBed()
{
    Action=TEXT("Sleep");InteractionText=NSLOCTEXT("ICHome","Bed","플레이어 침대 · 잠자기");Label->SetVisibility(false);
    Shape->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));Shape->SetVisibility(false,false);Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Shape->SetCollisionResponseToAllChannels(ECR_Ignore);Shape->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    BedVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BedVisual"));BedVisual->SetupAttachment(Shape);BedVisual->SetRelativeLocation(FVector(0,0,-96));BedVisual->SetCollisionProfileName(TEXT("BlockAll"));
}
void AICPlayerStorage::BeginPlay(){Super::BeginPlay();RefreshAvailability();GetWorldTimerManager().SetTimer(RefreshTimer,this,&ThisClass::RefreshAvailability,.25f,true);}
void AICPlayerStorage::EndPlay(const EEndPlayReason::Type Reason){GetWorldTimerManager().ClearTimer(RefreshTimer);Super::EndPlay(Reason);}
void AICPlayerStorage::RefreshAvailability()
{
    auto* State=GetGameInstance()?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    const bool Available=RequiredExtraStorage==0||(State&&State->ExportState().ProgressionStages.FindRef(TEXT("PLAYER_STORAGE"))>=RequiredExtraStorage);
    SetActorHiddenInGame(!Available);SetActorEnableCollision(Available);
}
bool AICPlayerStorage::TryInteract_Implementation(AICPlayerController* Controller)
{RefreshAvailability();return !IsHidden()&&ChestPresentation->OpenForPlayer(Controller,ContainerID,bHome);}
