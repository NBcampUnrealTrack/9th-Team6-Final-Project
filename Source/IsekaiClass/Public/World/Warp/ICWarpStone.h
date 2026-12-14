// 맵에서 사용할 수 있는 워프 오브젝트와 지역 이동 안내를 연결합니다.
// 플레이어의 상호작용이 안전하게 목적지 선택과 파티 이동 요청으로 이어지도록 합니다.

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
