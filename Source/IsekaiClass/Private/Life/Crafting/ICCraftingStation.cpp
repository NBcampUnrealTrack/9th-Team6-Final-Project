// 맵에 배치하는 작업대를 나타냅니다.
// 플레이어가 접근했을 때 작업대 종류와 제작에 사용할 위치를 알려 줍니다.

#include "Life/Crafting/ICCraftingStation.h"
#include "UI/Life/ICCraftingStationWidget.h"
#include "Core/Controller/ICPlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Life/World/ICHouseStyleRow.h"

AICCraftingStation::AICCraftingStation()
{
    Action=TEXT("Forge");WorkAnchorID=TEXT("ANC_FORGE_001");
    InteractionText=NSLOCTEXT("ICCraft","Workbench","제작대");
    Shape->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Shape->SetRelativeScale3D(FVector(1.6,1.1,.8));
    Label->SetVisibility(false);
    VisualChild=CreateDefaultSubobject<UChildActorComponent>(TEXT("StationVisual"));
    VisualChild->SetupAttachment(GetRootComponent());
}
void AICCraftingStation::BeginPlay()
{
    Super::BeginPlay();
    // Existing station blueprints can serialize an older visible label.
    Label->SetVisibility(false);
    Label->SetHiddenInGame(true);
}
void AICCraftingStation::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Label->SetVisibility(false);
    if(!StationType.IsNone())
    {
        if(!StationInstanceID.IsValid())StationInstanceID=FGuid::NewGuid();
        WorkAnchorID=FName(*(TEXT("ATLAS_WORK_")+StationInstanceID.ToString(EGuidFormats::Digits)));
        RecipeAnchorID=FName(*FString::Printf(TEXT("ANC_ATLAS_%s_%02d"),*StationType.ToString(),StationTier));
        const FName Variant(*FString::Printf(TEXT("ATLAS_STATION_%s_%02d"),*StationType.ToString(),StationTier));
        if(const auto* Table=FICHouseStyleRow::GetTable())if(const auto* Style=Table->FindRow<FICHouseStyleRow>(Variant,TEXT("Station name"),false))InteractionText=Style->DisplayName;
    }
    if (VisualBlueprint.IsNull()) return;
    if (UClass* Class = VisualBlueprint.LoadSynchronous())
    {
        VisualChild->SetChildActorClass(Class);
        Shape->SetVisibility(false,false);
        if (auto* Actor = VisualChild->GetChildActor())
        {
            FVector Center, Extent;
            Actor->GetActorBounds(false,Center,Extent);
            VisualChild->AddWorldOffset(FVector(0,0,GetActorLocation().Z-(Center.Z-Extent.Z)));
        }
    }
}
int32 AICCraftingStation::ExperimentIngredientLimit() const
{
    return RecipeType==EPlayerRecipeType::Cook&&(StationType.IsNone()||StationType==TEXT("COOK"))?5:1;
}

bool AICCraftingStation::SupportsGemcraft() const
{
    return StationType == TEXT("CRAFT") || StationType == TEXT("ENHANCE");
}

bool AICCraftingStation::TryInteract_Implementation(AICPlayerController* Controller)
{
    if(!Controller||!Controller->bCreated||Controller->IsDead()||Controller->bInCombat||Controller->bInDialogue||Controller->bInEvent||!Controller->Menu.IsEmpty()||WorkAnchorID.IsNone())return false;
    if(!OpenWidget||!OpenWidget->IsOpen())
    {
        const TCHAR* ProcessingWidget=StationType==TEXT("SMOKE")?TEXT("WBP_IC_SmokeStation"):
            StationType==TEXT("FERMENT")?TEXT("WBP_IC_FermentStation"):StationType==TEXT("DRY")?TEXT("WBP_IC_DryStation"):nullptr;
        auto* Type=ProcessingWidget?LoadClass<UICCraftingStationWidget>(nullptr,
            *FString::Printf(TEXT("/Game/IsekaiClass/UI/Widget/%s.%s_C"),ProcessingWidget,ProcessingWidget)):StationWidgetClass.Get();
        if(!Type)Type=LoadClass<UICCraftingStationWidget>(nullptr,TEXT("/Game/IsekaiClass/Life/Crafting/WBP_IC_CraftingStation.WBP_IC_CraftingStation_C"));
        OpenWidget=Type?CreateWidget<UICCraftingStationWidget>(Controller,Type):nullptr;
    }
    if(!OpenWidget)return false;
    OpenWidget->OpenStation(this);return OpenWidget->IsOpen();
}

void AICCraftingStation::PostDuplicate(EDuplicateMode::Type Mode)
{
    Super::PostDuplicate(Mode);if(Mode!=EDuplicateMode::PIE&&!StationType.IsNone())StationInstanceID.Invalidate();
}
void AICCraftingStation::PostEditImport()
{
    Super::PostEditImport();if(!StationType.IsNone())StationInstanceID.Invalidate();
}
