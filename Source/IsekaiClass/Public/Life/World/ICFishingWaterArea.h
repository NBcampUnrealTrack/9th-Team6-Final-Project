// 낚시할 수 있는 실제 수역 영역을 월드에 표시하고 판정합니다.
// 카메라가 가리킨 점이 수역 안인지 검사하고 해당 영역의 물고기 설정으로 연결합니다.

#pragma once

#include "Life/World/ICLifeActor.h"
#include "ICFishingWaterArea.generated.h"

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICFishingWaterPatch
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category="Fishing")
    TArray<FVector2D> Outline;

    UPROPERTY(EditAnywhere, Category="Fishing")
    double SurfaceHeight = 0;

    /** Surface gradient in world centimetres per centimetre, measured from Outline[0]. */
    UPROPERTY(EditAnywhere, Category="Fishing")
    FVector2D SurfaceGradient = FVector2D::ZeroVector;

    UPROPERTY(EditAnywhere, Category="Fishing")
    bool bClipToLandscape = true;

    double HeightAt(FVector2D Point) const;
    bool Contains(FVector2D Point) const;
};

/** A single fishing table entry may cover multiple separate or sloped pieces of water. */
UCLASS()
class ISEKAICLASS_API AICFishingWaterArea : public AICLifeActor
{
    GENERATED_BODY()

public:
    AICFishingWaterArea();
    void BeginPlay() override;
    void Tick(float DeltaSeconds) override;
    bool ContainsFishingLanding(FVector Point) const override;
    void GetFishingSurface(FVector& Center, FVector& Normal) const override;
    void GetFishingGuideSamples(const FVector& Origin, TArray<FVector>& Samples) const override;
    bool ResolveFishingLanding(const FVector& Origin, const FVector& Direction, FVector& Landing) const override;
    bool HasCatchTable() const { return bHasCatchTable; }

    UPROPERTY(EditAnywhere, Category="Fishing")
    TArray<FICFishingWaterPatch> Patches;

    /** Specific coves take precedence over an overlapping open-water zone. */
    UPROPERTY(EditAnywhere, Category="Fishing")
    int32 WaterPriority = 0;

private:
    bool IsOverWater(const FICFishingWaterPatch& Patch, const FVector& Point) const;
    float DamagePerSecond = 0;
    bool bHasCatchTable = false;
};
