#include "Life/Crafting/ICCraftingStation.h"
#include "UI/Life/ICCraftingStationWidget.h"
#include "Core/Controller/ICPlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"

AICCraftingStation::AICCraftingStation()
{
    Action=TEXT("Forge");WorkAnchorID=TEXT("ANC_FORGE_001");
    InteractionText=NSLOCTEXT("ICCraft","Workbench","제작대");
    Shape->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Shape->SetRelativeScale3D(FVector(1.6,1.1,.8));
    Label->SetText(FText::FromString(TEXT("CRAFT [F]")));
    VisualChild=CreateDefaultSubobject<UChildActorComponent>(TEXT("StationVisual"));
    VisualChild->SetupAttachment(GetRootComponent());
}
void AICCraftingStation::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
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
bool AICCraftingStation::TryInteract_Implementation(AICPlayerController* Controller)
{
    if(!Controller||!Controller->bCreated||Controller->IsDead()||Controller->bInCombat||Controller->bInDialogue||Controller->bInEvent||!Controller->Menu.IsEmpty()||WorkAnchorID.IsNone())return false;
    if(!OpenWidget||!OpenWidget->IsOpen())
    {
        auto* Type=StationWidgetClass?StationWidgetClass.Get():LoadClass<UICCraftingStationWidget>(nullptr,TEXT("/Game/IsekaiClass/Life/Crafting/WBP_IC_CraftingStation.WBP_IC_CraftingStation_C"));
        OpenWidget=Type?CreateWidget<UICCraftingStationWidget>(Controller,Type):nullptr;
    }
    if(!OpenWidget)return false;
    OpenWidget->OpenStation(this);return OpenWidget->IsOpen();
}
