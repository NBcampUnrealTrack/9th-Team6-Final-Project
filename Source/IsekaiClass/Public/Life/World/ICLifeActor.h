// 월드에 배치된 생활 오브젝트의 상호작용을 연결합니다.
// 자원이나 낚시 지점의 ID를 읽어 해당 생활 작업을 시작하거나 조건에 맞는 안내를 반환합니다.

#pragma once
#include "CoreMinimal.h"
#include "Interaction/ICInteractionActor.h"
#include "Data/Rows/Life/ICCropRow.h"
#include "ICLifeActor.generated.h"

struct FICFishingCatch;

/** Placeable presentation for a life DT entry; crops use the saved game clock. */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICLifeActor : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICLifeActor();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
    virtual FText GetInteractionText() const override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|Life") EICDefinitionType LifeType=EICDefinitionType::Resource;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|Life") FName DefinitionID;
    /** Give each placed plot/resource a stable unique ID. Falls back to its level actor name. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|Life") FName PointID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|Life") bool bPlantingPlot=false;
    /** Show the first stage before a player has created the saved world state. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|Life|Preview") bool bPreviewUnplantedCrop=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|Life|Presentation") bool bShowLifeLabel=false;
    /** Solid timber/ore while available; gathering plants remain pass-through. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|Life|Presentation") bool bBlocksPawnWhileAvailable=false;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UWidgetComponent> LifeLabel;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UStaticMeshComponent> VisualMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class USkeletalMeshComponent> AnimalMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UGeometryCollectionComponent> OreMesh;
    UFUNCTION(BlueprintCallable, Category="IC|Life") bool Plant(AICPlayerController* Controller);
    bool CanPlantCrop(AICPlayerController* Controller,FName CropID,FText& Failure) const;
    UFUNCTION(BlueprintCallable, Category="IC|Life") virtual void RefreshLife();
    bool CompletePlayerAction(AICPlayerController* Player,FName CropToPlant,FText& Failure,
        int32 FarmWorkDay = INDEX_NONE);
    UFUNCTION(BlueprintPure, Category="IC|Life") int32 GetGrowthStage() const;
    UFUNCTION(BlueprintPure, Category="IC|Life") bool IsHarvestable() const;
    UFUNCTION(BlueprintPure, Category="IC|Life") bool IsResourceAvailable() const;
    /** Uses the placed water mesh bounds, so editing the box/plane also edits the catch area. */
    UFUNCTION(BlueprintPure, Category="IC|Fishing") virtual bool ContainsFishingLanding(FVector Point) const;
    virtual void GetFishingSurface(FVector& Center,FVector& Normal) const;
    /** Perimeter samples on every placed fishing surface, including rotated/child meshes. */
    virtual void GetFishingGuideSamples(const FVector& Origin,TArray<FVector>& Samples) const;
    virtual bool ResolveFishingLanding(const FVector& Origin,const FVector& Direction,FVector& Landing) const;
    static int32 ResolveGrowthStage(const FICCropRow& Crop,double ElapsedMinutes);
private:
    friend class UICGatheringSubsystem;
#if WITH_DEV_AUTOMATION_TESTS
    friend class FICLifeCalendarCheck;
#endif
    bool CompleteResourceGather(AICPlayerController* Controller, FText& Failure);
    bool SelectFishingCatch(AICPlayerController& Controller, FICFishingCatch& Catch) const;
    bool GrantFishingCatch(const FICFishingCatch& Catch, FText& Failure) const;
    FName PointKey() const;
    void GetFishingRegions(TArray<class UStaticMeshComponent*>& Regions) const;
    FTimerHandle RefreshTimer;
    FTimerHandle TreeFallTimer;
    FTransform TreeRestTransform;
    FVector TreeFallAxis;
    FVector TreeHinge;
    double TreeFallStart = 0.0;
    void StartTreeFall(const FVector& PlayerLocation);
    void AnimateTreeFall();
    int32 PresentedStage=INDEX_NONE;
    TOptional<bool> PresentedResourceAvailability;
    FName PresentedResourceID;
    void RefreshScheduledLife();
    UFUNCTION() void GameTimeJumped(double From,double To);
    void EnsureNaturalCrop();
protected:
    double PlantingGroundOffset = 0;
};
