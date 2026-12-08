#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Types/SlateEnums.h"
#include "UI/Framework/ICActionButtonWidget.h"
#include "ICCraftingStationWidget.generated.h"
class AICCraftingStation;
class UWidgetTree;
class UICCraftingStationWidget;
struct FICItemAmount;
struct FICProductionJobState;

UCLASS()
class ISEKAICLASS_API UICRecipeChoiceButton : public UICActionButtonWidget
{
    GENERATED_BODY()
public:
    static void BuildLayout(UWidgetTree* Tree);
    FName RecipeID;
    FName IngredientID;
    FGuid QueuedJobID;
    TWeakObjectPtr<UICCraftingStationWidget> StationUI;
    UFUNCTION() void Choose();
};

/** BuildLayout is an editor authoring utility. Runtime layout comes exclusively from the saved WBP. */
UCLASS(Blueprintable)
class ISEKAICLASS_API UICCraftingStationWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UICCraftingStationWidget(const FObjectInitializer& Initializer);
    static void BuildLayout(UWidgetTree* Tree,FName Processing=NAME_None);
    UFUNCTION(BlueprintCallable) void OpenStation(AICCraftingStation* Station);
    UFUNCTION(BlueprintCallable) void SelectRecipe(FName RecipeID);
    UFUNCTION(BlueprintCallable) void ShowRecipeList();
    UFUNCTION(BlueprintCallable) void MakeRecipe();
    void SelectQueuedJob(FGuid JobID);
    void AddExperimentIngredient(FName IngredientID);
    UFUNCTION() void OpenExperiment();
    UFUNCTION() void ResetExperiment();
    UFUNCTION() void SubmitExperiment();
    UFUNCTION(BlueprintCallable) void CloseStation();
    UFUNCTION(BlueprintCallable) void CraftTab();
    UFUNCTION(BlueprintCallable) void EnhanceTab();
    UFUNCTION(BlueprintPure) bool IsOpen() const {return bOpen;}
    bool HandleStationKey(FKey Key);
    virtual void NativeTick(const FGeometry& Geometry,float DeltaSeconds) override;
    UPROPERTY(BlueprintReadOnly) FName SelectedRecipe;
    UPROPERTY(BlueprintReadOnly) FGuid ActiveJob;
    UPROPERTY(BlueprintReadOnly) bool bDetails=false;
protected:
    virtual void NativeConstruct() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
private:
    UPROPERTY(Transient) TObjectPtr<AICCraftingStation> Workstation;
    UPROPERTY(Transient) TObjectPtr<class UICEnhancementWidget> EnhancementScreen;
    TArray<FName> Recipes;
    TArray<FName> ExperimentIngredients;
    TArray<FName> RegionOptions;
    FName SelectedRegion;
    bool bExperimentPage=false;
    bool bReceiptPage=false;
    bool bOpen=false;
    float RefreshAt=0;
    void RefreshList();
    void RefreshDetails();
    void RefreshProgress();
    void RefreshExperiment();
    void ShowReceipt(const FICProductionJobState& Job,const TArray<FICItemAmount>& Rewards);
    UFUNCTION() void RegionChanged(FString Option,ESelectInfo::Type Selection);
    UFUNCTION() UWidget* RegionOptionWidget(FString Option);
    void SetPage(int32 Page);
    void Highlight(int32 Index);
};
