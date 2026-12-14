// 플레이어 집 안에서 사용하는 생활 오브젝트를 구현합니다.
// 가구나 설비를 누르면 수면, 보관 등 각 기능의 담당 시스템으로 요청을 전달합니다.

#pragma once
#include "CoreMinimal.h"
#include "Life/World/ICLifeActor.h"
#include "ICPlayerHomeActors.generated.h"
UCLASS(Blueprintable)
class ISEKAICLASS_API AICFarmPlot : public AICLifeActor
{
    GENERATED_BODY()
public:
    AICFarmPlot();
    void ConfigureBuiltPlot(double Width, double GroundZ);
    UStaticMesh* GetTilledSoilMesh() const { return TilledSoilMesh; }
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Soil;
private:
    UPROPERTY() TObjectPtr<UStaticMesh> FurrowMesh;
    UPROPERTY() TObjectPtr<UStaticMesh> TilledSoilMesh;
    UPROPERTY() TObjectPtr<class UMaterialInterface> FarmSoilMaterial;
};
UCLASS(Blueprintable)
class ISEKAICLASS_API AICPlayerBed : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICPlayerBed();
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> BedVisual;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Sleep") FTransform SleepPoseOffset;
};
UCLASS(Blueprintable)
class ISEKAICLASS_API AICPlayerStorage : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICPlayerStorage();
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<class UICChestPresentationComponent> ChestPresentation;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="0",ClampMax="2")) int32 RequiredExtraStorage=0;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
    UFUNCTION(BlueprintCallable) void RefreshAvailability();
private: FTimerHandle RefreshTimer;
};
