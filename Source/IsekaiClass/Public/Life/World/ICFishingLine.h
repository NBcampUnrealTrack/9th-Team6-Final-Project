// 낚싯줄과 찌가 시전되어 물에 닿고 회수되는 움직임을 담당합니다.
// 낚싯대 끝과 착수 지점을 연결하고 감아들이는 애니메이션에 맞게 표시합니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ICFishingLine.generated.h"
class AICWeaponActor;
class AICLifeActor;
class UStaticMeshComponent;
class USkeletalMeshComponent;
struct FICFishRow;

/** A rod-tip tether and float that settles on the aimed fishing surface. */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICFishingLine : public AActor
{
    GENERATED_BODY()
public:
    AICFishingLine();
    virtual void Tick(float DeltaSeconds) override;
    void InitializeLine(AICWeaponActor* Rod, AICLifeActor* Zone, const FVector& Landing, double ReleaseDelay);
    bool AdvanceCast(double Seconds);
    float GetWindupProgress() const;
    void BeginReeling(const FICFishRow* Fish);
    void SetReelProgress(float Progress);
    float GetReelProgress() const { return ReelProgress; }
    UFUNCTION(BlueprintPure,Category="Fishing") bool IsReeling() const { return bReeling; }
    double GetLandedAt() const { return LandedAt; }
    UFUNCTION(BlueprintPure,Category="Fishing") bool HasLanded() const { return LandedAt >= 0; }
    UFUNCTION(BlueprintPure,Category="Fishing") bool HasValidLanding() const;
    UFUNCTION(BlueprintPure,Category="Fishing") FVector GetLandingPoint() const {return LandingPoint;}
    UFUNCTION(BlueprintPure,Category="Fishing") FVector GetRodTip() const;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fishing",meta=(ClampMin="0.05")) float LineRadiusCm=.22f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fishing",meta=(ClampMin="0")) float SagCm=18.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fishing",meta=(ClampMin="1")) float FloatDiameterCm=7.f;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> FloatMesh;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<USkeletalMeshComponent> HookedFishMesh;
private:
    UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> Segments;
    TWeakObjectPtr<AICWeaponActor> SourceRod;
    TWeakObjectPtr<AICLifeActor> FishingZone;
    FVector LandingPoint=FVector::ZeroVector;
    FVector CastOrigin=FVector::ZeroVector;
    FVector FloatPosition=FVector::ZeroVector;
    double ReleaseAt=0;
    double FlightDuration=0;
    double CastClock=0;
    double FlightProgress=0;
    double LandedAt=-1;
    bool bReeling=false;
    float ReelProgress=0.f;
    float FishScale=1.f;
    FVector FishMouth=FVector::ZeroVector;
    FVector FishHeadDirection=FVector::ForwardVector;
};
