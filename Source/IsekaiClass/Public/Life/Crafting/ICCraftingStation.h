// 맵에 배치하는 작업대를 나타냅니다.
// 플레이어가 접근했을 때 작업대 종류와 제작에 사용할 위치를 알려 줍니다.

#pragma once
#include "CoreMinimal.h"
#include "Interaction/ICInteractionActor.h"
#include "Life/Crafting/ICCraftingComponent.h"
#include "ICCraftingStation.generated.h"
class UICCraftingStationWidget;

/** A workbench or kitchen. Geometry and widget class remain editable in BP. */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICCraftingStation : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICCraftingStation();
    virtual void BeginPlay() override;
    virtual void OnConstruction(const FTransform& Transform) override;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Crafting") EPlayerRecipeType RecipeType=EPlayerRecipeType::Craft;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Crafting") TSubclassOf<UICCraftingStationWidget> StationWidgetClass;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Crafting") FName StationTrack;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Crafting") FName StationType;
    UPROPERTY(VisibleInstanceOnly,Category="IC|Crafting") FGuid StationInstanceID;
    virtual void PostDuplicate(EDuplicateMode::Type DuplicateMode) override;
    virtual void PostEditImport() override;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Crafting",meta=(ClampMin="1",ClampMax="3")) int32 StationTier = 1;
    FName RecipeAnchorID;
    int32 ExperimentIngredientLimit() const;
    bool SupportsGemcraft() const;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="IC|Crafting") TSoftClassPtr<AActor> VisualBlueprint;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="IC|Crafting") TObjectPtr<class UChildActorComponent> VisualChild;
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
private:
    UPROPERTY(Transient) TObjectPtr<UICCraftingStationWidget> OpenWidget;
};
