#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/Rows/Life/ICProductionTypes.h"
#include "Data/Rows/Presentation/ICSleepPresentationRow.h"
#include "ICPlayerLifeComponent.generated.h"
class AICPlayerCharacter;
class UAnimMontage;
class UUserWidget;
class UICSleepSummaryWidget;
class UICSleepChoiceWidget;
class AICLifeActor;
class AICFishingLine;
class AICLifeObjectActor;
struct FICProductionRow;
struct FICFishRow;

struct FICSleepSummary
{
    double StartGameMinute = 0;
    double EndGameMinute = 0;
    float RecoveredHP = 0;
    float RecoveredSP = 0;
};

/** Temporary work tools/poses and the player's visible sleep transition. */
UCLASS(ClassGroup=(IC),meta=(BlueprintSpawnableComponent))
class ISEKAICLASS_API UICPlayerLifeComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UICPlayerLifeComponent();
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* Tick) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool BeginWork(EICLifeActivity Activity,const FICProductionRow* Production,AActor* Focus,UAnimMontage* SpecificMontage=nullptr);
    UFUNCTION(BlueprintCallable) void EndWork(bool bKeepFishingRod=false);
    UFUNCTION(BlueprintCallable,Category="Fishing") bool ToggleFishingRod();
    UFUNCTION(BlueprintPure,Category="Fishing") bool IsFishingRodEquipped() const {return bFishingRodEquipped;}
    UFUNCTION(BlueprintPure,Category="Fishing") bool IsFishingRodReady() const {return bFishingRodEquipped && FishingDrawRemaining<=0.f && !bWorking;}
    UFUNCTION(BlueprintCallable) bool BeginSleep(AActor* Bed);
    UFUNCTION(BlueprintPure) bool IsWorking() const {return bWorking;}
    UFUNCTION(BlueprintPure) bool IsSleeping() const {return bSleeping;}
    UFUNCTION(BlueprintPure) bool IsSleepPoseActive() const{return bSleeping&&bSleepPoseActive;}
    bool BeginSeat(AICLifeObjectActor& Seat);
    void RequestStandFromSeat();
    bool IsSeated() const { return SeatMontage != nullptr; }
    AICLifeObjectActor* GetActiveSeat() const { return ActiveSeat.Get(); }
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Sleep") TSoftObjectPtr<UDataTable> SleepPresentationTable;
    UFUNCTION(BlueprintPure,Category="Fishing") AICLifeActor* ResolveFishingCast(FVector& Landing) const;
    UFUNCTION(BlueprintPure,Category="Fishing") AICFishingLine* GetFishingLine() const {return FishingLine;}
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fishing",meta=(ClampMin="100")) float FishingCastRangeCm=1200.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fishing") TSoftClassPtr<AICFishingLine> FishingLineClass;
    bool AttachFishingLine(AICLifeActor* Zone,const FVector& Landing);
    float BeginFishingReel(const FICFishRow* Fish);
    bool HasWorkHandGrip(bool bLeft) const;
    FTransform GetSleepAnchor() const;
private:
    bool bFishingRodEquipped=false;
    float FishingDrawRemaining=0.f;
    float FishingDrawDuration=0.f;
    bool SpawnWorkTool(EICLifeActivity Activity,const FICProductionRow* Production);
    bool bWorking=false,bSleeping=false,bSleepCommitted=false;
    float SleepElapsed=0;
    int32 SleepGameMinutes=0;
    bool bSleepPoseActive=false;
    FICSleepPresentationRow SleepRules;
    TOptional<FICSleepSummary> PendingSleepSummary;
    TWeakObjectPtr<UICSleepSummaryWidget> SleepSummaryWidget;
    TWeakObjectPtr<UICSleepChoiceWidget> SleepChoiceWidget;
    bool CanSleepAt(AActor* Bed) const;
    void StartSleep(AActor* Bed, int32 Minutes);
    void SetSleepPresentation(bool bInBed);
    UPROPERTY(Transient) TObjectPtr<class ACameraActor> SleepCamera;
    TWeakObjectPtr<AActor> SleepPreviousViewTarget;
    FTransform BedTransform;
    FRotator WakeRotation;
    FVector WakePosition;
    TWeakObjectPtr<AICLifeObjectActor> SleepingLifeBed;
    TWeakObjectPtr<AICLifeObjectActor> ActiveSeat;
    UPROPERTY(Transient) TObjectPtr<UAnimMontage> SeatMontage;
    FVector SeatStartPosition = FVector::ZeroVector;
    FVector SeatEntryPosition = FVector::ZeroVector;
    bool bSeatStanding = false;
    float SeatStandSecondsRemaining = 0.f;
    void FinishSeat(bool bUseExit);
    UPROPERTY(Transient) TObjectPtr<UAnimMontage> WorkMontage;
    EICLifeActivity WorkActivity = EICLifeActivity::Gathering;
    void RefreshHeldTool(const AICPlayerCharacter& Player);
    UPROPERTY(Transient) TObjectPtr<AActor> Tool;
    UPROPERTY(Transient) TObjectPtr<UUserWidget> Fade;
    UPROPERTY(Transient) TObjectPtr<AICFishingLine> FishingLine;
};
