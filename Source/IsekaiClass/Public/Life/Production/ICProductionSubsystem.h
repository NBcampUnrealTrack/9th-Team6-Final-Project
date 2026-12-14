// 제작·강화 등 시간이 걸리는 작업을 등록하고 완료합니다.
// 재료·조건 검증과 작업 상태를 관리하며 완료된 결과만 가방에 지급합니다.

#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Life/Crafting/ICCraftingComponent.h"
#include "ICProductionSubsystem.generated.h"
class UICDefinitionSubsystem;
class UICWorldStateSubsystem;
class UICTimeSubsystem;
class UICInventoryComponent;
struct FICItemAmount;
struct FICRecipeRow;
struct FICWorldState;
struct FICLifeSkillBonuses;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FICProductionChanged,FGuid,JobID,const FString&,Message);

UCLASS()
class ISEKAICLASS_API UICProductionSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    void ConfigureServices(UICDefinitionSubsystem* Definitions,UICWorldStateSubsystem* State,UICTimeSubsystem* Clock);
    UPROPERTY(BlueprintAssignable) FICProductionChanged OnProductionChanged;
    UFUNCTION(BlueprintCallable,Category="IC|Production") bool StartRecipe(FName RecipeID,FName WorkAnchorID,UICInventoryComponent* Inventory,FGuid& JobID,FString& Reason);
    UFUNCTION(BlueprintCallable,Category="IC|Production") bool StartExperiment(const TArray<FName>& Ingredients,
        EPlayerRecipeType Type,FName WorkAnchorID,UICInventoryComponent* Inventory,FGuid& JobID,FString& Reason);
    UFUNCTION(BlueprintCallable,Category="IC|Production") bool CompleteJob(FGuid JobID,UICInventoryComponent* Inventory,FString& Reason);
    bool CompleteJobWithReceipt(FGuid JobID,UICInventoryComponent* Inventory,FString& Reason,TArray<FICItemAmount>& Rewards);
    void PreviewRecipeWork(const FICRecipeRow& Recipe,double& SPCost,double& Duration) const;
    UFUNCTION(BlueprintCallable,Category="IC|Production") bool CancelJob(FGuid JobID);
    UFUNCTION(BlueprintCallable,Category="IC|Production") bool StartEnhancement(FGuid WeaponID,FName OreID,FName WorkAnchorID,UICInventoryComponent* Inventory,FGuid& JobID,FText& Reason);
    bool CompleteEnhancement(FGuid JobID,UICInventoryComponent* Inventory,FString& Reason);
    UFUNCTION() void PlaySecondsAdvanced(double Seconds);
private:
    bool CompleteJobInternal(FGuid JobID,UICInventoryComponent* Inventory,FString& Reason,TArray<FICItemAmount>* Receipt);
    bool StartRecipeInternal(FName RecipeID,FName WorkAnchorID,UICInventoryComponent* Inventory,
        FGuid& JobID,FString& Reason,bool bExperiment);
    FICLifeSkillBonuses ResolveRecipeWork(const FICRecipeRow& Recipe,FICWorldState& Candidate,double& SPCost,double& Duration) const;
    UPROPERTY() TObjectPtr<UICDefinitionSubsystem> Definitions;
    UPROPERTY() TObjectPtr<UICWorldStateSubsystem> State;
    UPROPERTY() TObjectPtr<UICTimeSubsystem> Clock;
    TWeakObjectPtr<UICInventoryComponent> RuntimeInventory;
};
