// 보물상자를 열 수 있는 조건과 보상 지급을 처리합니다.
// 상자 ID로 받을 품목이나 레시피를 찾고 열린 상태를 보존해 중복 수령을 막습니다.

#pragma once

#include "Interaction/ICInteractionActor.h"
#include "World/ICAtlasCatalog.h"
#include "ICTreasureChest.generated.h"

class UNiagaraComponent;
class UPointLightComponent;
class USoundBase;
class UAudioComponent;

UCLASS(Blueprintable)
class ISEKAICLASS_API AICTreasureChest : public AICInteractionActor
{
    GENERATED_BODY()

public:
    AICTreasureChest();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|Treasure") TObjectPtr<USceneComponent> LidHinge;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|Treasure") TObjectPtr<UStaticMeshComponent> Lid;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|Treasure") TObjectPtr<UNiagaraComponent> InteriorSparkles;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|Treasure") TObjectPtr<UPointLightComponent> InteriorLight;
    UPROPERTY(EditDefaultsOnly, Category="IC|Treasure|Animation") TObjectPtr<USoundBase> OpeningSound;
    UPROPERTY(EditDefaultsOnly, Category="IC|Treasure|Animation") FVector GlowOffset = FVector(0, 0, 35);
    UPROPERTY(EditDefaultsOnly, Category="IC|Treasure|Animation") FLinearColor GlowColor = FLinearColor(1.f, .65f, .2f);
    UPROPERTY(EditDefaultsOnly, Category="IC|Treasure|Animation", meta=(ClampMin="0.1")) float RevealSeconds = 1.f;
    UPROPERTY(EditDefaultsOnly, Category="IC|Treasure|Animation") FVector HingeOffset = FVector::ZeroVector;
    UPROPERTY(EditDefaultsOnly, Category="IC|Treasure|Animation") FVector LidClosedOffset = FVector::ZeroVector;
    UPROPERTY(EditDefaultsOnly, Category="IC|Treasure|Animation") FRotator OpenRotation = FRotator(0, 0, -105);
    UPROPERTY(EditDefaultsOnly, Category="IC|Treasure|Animation", meta=(ClampMin="0.1")) float OpeningSeconds = 0.65f;
    UFUNCTION(BlueprintPure, Category="IC|Treasure") float GetOpenAmount() const { return OpenAmount; }

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="IC|Treasure", meta=(GetOptions="GetChestIDOptions")) FName ChestID;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="IC|Treasure") EICTreasureType ChestType = EICTreasureType::A;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="IC|Treasure") bool bRestrictChestType = false;

    UFUNCTION(BlueprintPure, Category="IC|Treasure") bool IsOpened() const;
    UFUNCTION(BlueprintImplementableEvent, Category="IC|Treasure") void OnChestOpened();
    UFUNCTION() TArray<FString> GetChestIDOptions() const;
    UFUNCTION(BlueprintPure, Category="IC|Treasure") EICTreasureType GetTreasureType() const;
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;

    virtual FText GetInteractionText() const override;
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UFUNCTION() void RefreshCollectedVisibility();
    UFUNCTION() void RefreshIfCollected();
    void ApplyLidPose();
    void ResetOpening();
    bool GrantTreasure(AICPlayerController* Controller);

    TWeakObjectPtr<AICPlayerController> OpeningPlayer;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> OpeningAudio;
    float OpenAmount = 0.f;
    float RevealElapsed = 0.f;
    bool bOpening = false;

    bool bHiddenByCollection = false;
    bool bHiddenBeforeCollection = false;
    bool bCollisionBeforeCollection = true;
};
