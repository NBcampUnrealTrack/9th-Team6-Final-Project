#include "Life/Crafting/ICPetEssenceCombiner.h"
#include "Core/Controller/ICPlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/LocalPlayer.h"
#include "UI/Codex/ICPetActivitiesWidget.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "UI/Framework/ICText.h"

AICPetEssenceCombiner::AICPetEssenceCombiner()
{
    Action=TEXT("PetSynthesis");InteractionText=ICText::Get(TEXT("PetRosterMachine"));
    Shape->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IsekaiClass/Life/Rebuild/Furniture/GemWorkbench/SM_GemWorkbench.SM_GemWorkbench")));
    Label->SetVisibility(false);
}
bool AICPetEssenceCombiner::CanAccess(const AICPlayerController* PC) const
{
    return PC&&PC->GetWorld()==GetWorld()&&PC->GetPawn()&&PC->bCreated&&!PC->IsDead()&&!PC->bInCombat&&!PC->bInDialogue&&!PC->bInEvent
        &&FVector::DistSquared(PC->GetPawn()->GetActorLocation(),GetActorLocation())<=FMath::Square(350.);
}
bool AICPetEssenceCombiner::TryInteract_Implementation(AICPlayerController* PC)
{
    if(!CanAccess(PC)||!PC->Menu.IsEmpty()||!PC->GetLocalPlayer())return false;
    auto* Widget=UICPetActivitiesWidget::Create(PC,EICPetPanel::Synthesis);if(!Widget)return false;
    Widget->SetCombiner(this);
    return PC->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>()->OpenScreen(Widget,true,250);
}

