// 채집의 작업 시간, 중단 조건, 보상과 자원 재생을 관리합니다.
// 작업을 시작한 즉시 보상하는 대신 성공적으로 끝났을 때 산출물과 재생 상태를 기록합니다.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "InputCoreTypes.h"
#include "Life/World/ICFishingCatch.h"
#include "Data/Rows/Life/ICProductionTypes.h"
#include "ICGatheringSubsystem.generated.h"

class AICLifeActor;
class AICRanchAnimal;
class AICPlayerController;
class APawn;
class UICGatherProgressWidget;
class USoundBase;

/** A cancellable gathering action. Only its final reward changes saved world state. */
UCLASS()
class ISEKAICLASS_API UICGatheringSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override;
    virtual bool IsTickableWhenPaused() const override { return true; }
    virtual UWorld* GetTickableGameObjectWorld() const override { return GetWorld(); }
    virtual TStatId GetStatId() const override;
    UFUNCTION(BlueprintCallable, Category="IC|Life") bool StartGather(AICLifeActor* Resource, AICPlayerController* Player);
    UFUNCTION(BlueprintCallable, Category="IC|Life") bool StartRanchHarvest(AICRanchAnimal* Animal, AICPlayerController* Player);
    UFUNCTION(BlueprintCallable, Category="IC|Life") bool StartPlant(AICLifeActor* Plot,AICPlayerController* Player,FName CropID);
    UFUNCTION(BlueprintCallable, Category="IC|Fishing") bool StartFishing(AICLifeActor* Zone,AICPlayerController* Player,FVector Landing);
    UFUNCTION(BlueprintCallable, Category="IC|Life") void CancelGather();
    UFUNCTION(BlueprintPure, Category="IC|Life") bool IsGathering() const { return ActiveResource.IsValid() || ActiveAnimal.IsValid(); }
    UFUNCTION(BlueprintPure, Category="IC|Life") float GetProgress() const;
    UFUNCTION(BlueprintPure, Category="IC|Life") UICGatherProgressWidget* GetProgressWidget() const { return ProgressWidget; }
    bool HandleFishingKey(const FKey& Key, bool Pressed);
private:
    bool StartAction(AICLifeActor* Resource,AICPlayerController* Player,FName CropID,const FVector* FishingLanding=nullptr);
    FName PendingCrop;
    UFUNCTION() void OnDamaged(AActor* Victim, float Amount);
    TWeakObjectPtr<AICLifeActor> ActiveResource;
    TWeakObjectPtr<AICRanchAnimal> ActiveAnimal;
    TWeakObjectPtr<AICPlayerController> Controller;
    TWeakObjectPtr<APawn> GatheringPawn;
    UPROPERTY(Transient) TObjectPtr<UICGatherProgressWidget> ProgressWidget;
    UPROPERTY(Transient) TSubclassOf<UICGatherProgressWidget> ProgressWidgetClass;
    UPROPERTY(Transient) TMap<EICLifeActivity, TObjectPtr<USoundBase>> WorkSounds;
    UPROPERTY(Transient) TObjectPtr<USoundBase> ActiveWorkSound;
    double NextWorkSoundAt = 0.;
    double WorkSoundInterval = 0.;
    FVector StartLocation = FVector::ZeroVector;
    FName GatheringDefinition;
    FName GatheringPoint;
    double StartedAt = 0;
    double Duration = 5;
    bool bAwaitingFishingLanding = false;
    TOptional<FICFishingCatch> PendingFishingCatch;
    TOptional<FICFishingCatch> SelectedFishingCatch;
    bool bPerfectFishing = false;
    double ReelStartedAt = 0.;
    float ReelDuration = 1.7f;
    int32 DirectionsRemaining = 0;
    int32 DirectionsTotal = 0;
    int32 DirectionIndex = INDEX_NONE;
    float DirectionSeconds = 2.5f;
    double DirectionEndsAt = 0;
    bool bSavedMouseCursor = false;
    void NextFishingDirection(double Now);
    void FinishActiveAction();
    void BeginFishingReel();
    void CompleteFishingReel();
};
