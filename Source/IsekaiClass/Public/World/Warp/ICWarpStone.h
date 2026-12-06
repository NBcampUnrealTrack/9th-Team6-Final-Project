#pragma once

#include "CoreMinimal.h"
#include "Interaction/ICInteractionActor.h"
#include "ICWarpStone.generated.h"

class AICPlayerController;
class AICPlayerCharacter;
class USceneComponent;
class USoundBase;
class UNiagaraSystem;

/** A world interaction actor that unlocks its WarpID when first used. */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICWarpStone : public AICInteractionActor
{
    GENERATED_BODY()

public:
    AICWarpStone();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    UFUNCTION(BlueprintCallable, CallInEditor, Category="IC|Warp") void RefreshPortalAppearance();

    /** Stable endpoint ID authored in DT_IC_Warp. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="IC|Warp", meta=(ExposeOnSpawn="true")) FName WarpID;

    /** Assign R01–R17 on new atlas portals. The matching atlas DT row supplies the WarpID. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="IC|Warp", meta=(GetOptions="GetAtlasRegionOptions")) FName AtlasRegionID;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|Warp") TObjectPtr<USceneComponent> ArrivalPoint;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="IC|Warp", meta=(ClampMin="0")) int32 CostGold = 0;
    UPROPERTY(EditDefaultsOnly, Category="IC|Warp|Presentation") TSoftObjectPtr<UNiagaraSystem> DiscoveryEffect;
    UPROPERTY(EditDefaultsOnly, Category="IC|Warp|Presentation") TSoftObjectPtr<UNiagaraSystem> DiscoveryRingEffect;
    UPROPERTY(EditDefaultsOnly, Category="IC|Warp|Presentation") TSoftObjectPtr<UNiagaraSystem> DiscoverySparkEffect;
    UPROPERTY(EditDefaultsOnly, Category="IC|Warp|Presentation") TSoftObjectPtr<USoundBase> DiscoverySound;

    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
    UFUNCTION(BlueprintPure, Category="IC|Warp") FName GetEffectiveWarpID() const;
    UFUNCTION() TArray<FString> GetAtlasRegionOptions() const;

    UFUNCTION(BlueprintPure, Category="IC|Warp")
    TArray<FName> GetUnlockedDestinations(AICPlayerCharacter* Player) const;

    UFUNCTION(BlueprintCallable, Category="IC|Warp")
    bool WarpToDestination(AICPlayerCharacter* Player, FName DestinationWarpID, FString& OutReason);
private:
    void PlayDiscoveryBurst();
    FTimerHandle DiscoveryMapTimer;
};
