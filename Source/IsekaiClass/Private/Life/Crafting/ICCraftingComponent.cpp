// 플레이어가 작업대에서 제작을 요청하는 흐름을 연결합니다.
// 레시피를 선택하면 재료와 도구 조건을 확인하고 생산 시스템에 실제 작업을 맡깁니다.

#include "Life/Crafting/ICCraftingComponent.h"
#include "UI/Framework/ICText.h"
#include "Debug/ICLog.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Life/Production/ICProductionSubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Life/World/ICHouseBuildTypes.h"

UICCraftingComponent::UICCraftingComponent() { IC_TRACE_FUNCTION(); PrimaryComponentTick.bCanEverTick=false; }
const FICRecipeRow* UICCraftingComponent::Find(FName RecipeID) const
{
    IC_TRACE_FUNCTION();
    auto* GI=GetWorld()?GetWorld()->GetGameInstance():nullptr;
    auto* Service=GI?GI->GetSubsystem<UICDefinitionSubsystem>():nullptr;FICDefinitionResult Result;
    return Service?Service->Find<FICRecipeRow>(RecipeID,Result):nullptr;
}
TArray<FName> UICCraftingComponent::GetRecipes(EPlayerRecipeType Type) const
{
    IC_TRACE_FUNCTION();
    TArray<FName> IDs;auto* GI=GetWorld()?GetWorld()->GetGameInstance():nullptr;
    auto* Service=GI?GI->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    if(!Service || !Service->GetDefinitionIDs(EICDefinitionType::Recipe,IDs).bSuccess)return {};
    IDs.RemoveAll([&](FName ID)
    {
        const auto* Row = Find(ID);
        return !Row || Row->Type != Type || FICHouseBuildState::IsRetiredConstructionRecipe(*Row);
    });
    return IDs;
}
bool UICCraftingComponent::StartCraft(FName RecipeID,FName WorkAnchorID,UICInventoryComponent* Inventory,FGuid& JobID,FString& Reason)
{
    IC_TRACE_FUNCTION();
    auto* GI=GetWorld()?GetWorld()->GetGameInstance():nullptr;
    auto* Service=GI?GI->GetSubsystem<UICProductionSubsystem>():nullptr;
    if(!Service){JobID.Invalidate();Reason=ICText::Get(TEXT("Craft_NotReady")).ToString();UE_LOG(LogICProduction, Warning, TEXT("[Craft.Start.Rejected] Recipe=%s Anchor=%s: %s"),*RecipeID.ToString(),*WorkAnchorID.ToString(),*Reason);return false;}
    return Service->StartRecipe(RecipeID,WorkAnchorID,Inventory,JobID,Reason);
}
bool UICCraftingComponent::GetRecipeDefinition(FName RecipeID,FPlayerRecipeDefinition& Definition) const
{
    IC_TRACE_FUNCTION();
    Definition=FPlayerRecipeDefinition();if(const auto* Row=Find(RecipeID)){Definition=*Row;return true;}return false;
}
bool UICCraftingComponent::ValidateDefinitions() const
{
    IC_TRACE_FUNCTION();
    auto* GI=GetWorld()?GetWorld()->GetGameInstance():nullptr;
    auto* Service=GI?GI->GetSubsystem<UICDefinitionSubsystem>():nullptr;TArray<FName> IDs;
    if(!Service || !Service->GetDefinitionIDs(EICDefinitionType::Recipe,IDs).bSuccess)return false;
    for(FName ID:IDs){const auto* Row=Find(ID);if(!Row||Row->RecipeID!=ID||(Row->Ingredients.IsEmpty()&&Row->IngredientGroups.IsEmpty())||(Row->ResultKind==EICProductionResultKind::BagItems&&Row->Results.IsEmpty())||Row->ProductionID.IsNone())return false;}
    return true;
}
