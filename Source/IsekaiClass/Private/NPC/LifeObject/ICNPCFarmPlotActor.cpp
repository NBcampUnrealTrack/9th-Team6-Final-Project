// NPC가 일정에 따라 관리하는 밭의 모습과 상호작용을 처리합니다.
// NPC의 밭일 연출과 저장된 작물 외형을 실제 맵에 표시합니다.

#include "NPC/LifeObject/ICNPCFarmPlotActor.h"

#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"

AICNPCFarmPlotActor::AICNPCFarmPlotActor()
{
    ObjectType = EICLifeObjectType::FarmSpot;
    CropVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CropVisual"));
    CropVisual->SetupAttachment(RootComponent);
    CropVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AICNPCFarmPlotActor::BeginPlay()
{
    Super::BeginPlay();
    // 액터를 처음 올릴 때 저장된 외형을 복원합니다. NPC가 도착하면 공용 생활 오브젝트가 애니메이션을 재생합니다.
    RefreshFarmPresentation();
}

FName AICNPCFarmPlotActor::GetPlotKey() const { return PlotID.IsNone() ? GetFName() : PlotID; }

FName AICNPCFarmPlotActor::GetActiveCropID() const
{
    const UGameInstance* GI = GetGameInstance();
    const UICWorldStateSubsystem* State = GI ? GI->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    const FICNPCFarmPlotState* Plot = State ? State->GetNPCFarmPlotRecord(GetPlotKey()) : nullptr;
    return Plot ? Plot->CropID : NAME_None;
}

int32 AICNPCFarmPlotActor::GetStageCount() const
{
    if (const UGameInstance* GI = GetGameInstance())
    {
        FICDefinitionResult Result;
        if (const UICDefinitionSubsystem* Definitions = GI->GetSubsystem<UICDefinitionSubsystem>())
            if (const FICCropRow* Crop = Definitions->Find<FICCropRow>(GetActiveCropID(), Result); Crop && !Crop->GrowthStages.IsEmpty()) return Crop->GrowthStages.Num();
    }
    return FallbackStageMeshes.IsEmpty() ? 5 : FallbackStageMeshes.Num();
}

int32 AICNPCFarmPlotActor::GetNPCGrowthStage() const
{
    const UGameInstance* GI = GetGameInstance();
    const UICWorldStateSubsystem* State = GI ? GI->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    const FICNPCFarmPlotState* Plot = State ? State->GetNPCFarmPlotRecord(GetPlotKey()) : nullptr;
    return Plot ? FMath::Clamp(Plot->GrowthStage, 0, FMath::Max(0, GetStageCount() - 1)) : 0;
}

bool AICNPCFarmPlotActor::IsMature() const { return GetStageCount() > 0 && GetNPCGrowthStage() >= GetStageCount() - 1; }

void AICNPCFarmPlotActor::RefreshFarmPresentation()
{
    if (!CropVisual) return;
    const int32 Stage = GetNPCGrowthStage();
    TSoftObjectPtr<UStaticMesh> Mesh;
    if (UGameInstance* GI = GetGameInstance())
    {
        FICDefinitionResult Result;
        if (UICDefinitionSubsystem* Definitions = GI->GetSubsystem<UICDefinitionSubsystem>())
            if (const FICCropRow* Crop = Definitions->Find<FICCropRow>(GetActiveCropID(), Result); Crop && Crop->GrowthStages.IsValidIndex(Stage)) Mesh = Crop->GrowthStages[Stage].Mesh;
    }
    if (Mesh.IsNull() && FallbackStageMeshes.IsValidIndex(Stage)) Mesh = FallbackStageMeshes[Stage];
    CropVisual->SetStaticMesh(Mesh.LoadSynchronous());
}
