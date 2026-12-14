// 물고기를 낚을 수 있는 수역의 구성과 연결 정보를 정의합니다.
// 맵의 낚시 영역이 어느 물고기·시간대 데이터와 연결되는지 조회할 수 있게 합니다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICFishingPointRow.generated.h"

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICFishingSelectionEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fish")
    FName FishID;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fish", meta=(ClampMin="0.0"))
    double Weight = 1.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fish", meta=(ClampMin="1"))
    int32 CatchCount = 1;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fish")
    TArray<FName> AcceptedBaitItemIDs;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fish", meta=(ClampMin="0", ClampMax="1439"))
    int32 OpensAtMinute = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fish", meta=(ClampMin="0", ClampMax="1439"))
    int32 ClosesAtMinute = 0;

    static bool IsWithinHours(double GameMinute, int32 Opens, int32 Closes)
    {
        const double Minute = FMath::Fmod(GameMinute, 1440.0);
        if (Opens == Closes) return true;
        if (Opens < Closes) return Minute >= Opens && Minute < Closes;
        return Minute >= Opens || Minute < Closes;
    }

    double ActiveWeight(double GameMinute) const
    {
        return IsWithinHours(GameMinute, OpensAtMinute, ClosesAtMinute) ? FMath::Max(0., Weight) : 0.;
    }
};


USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICFishingPointRow : public FICDefinitionRow
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing")
    FName RegionID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing")
    FName AnchorID;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing")
    FName ProductionID;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing")
    FName FishingRodItemID;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing")
    TArray<FName> AcceptedBaitItemIDs;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing", meta=(ClampMin="0.0", ClampMax="1.0"))
    double SuccessChance = 1.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing", meta=(ClampMin="0", ClampMax="1439"))
    int32 OpensAtMinute = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing", meta=(ClampMin="0", ClampMax="1439"))
    int32 ClosesAtMinute = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing", meta=(ClampMin="0.0", ClampMax="1.0"))
    double RegionalItemChance = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing")
    TArray<FICItemAmount> RegionalItems;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<double> RegionalItemWeights;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName RecipeClueItemID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 RecipeCluePity = 40;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing", meta=(ClampMin="0", ClampMax="12"))
    int32 DirectionCount = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing", meta=(ClampMin="0.5"))
    float DirectionSeconds = 2.5f;

    bool IsOpen(double GameMinute) const
    {
        return FICFishingSelectionEntry::IsWithinHours(GameMinute, OpensAtMinute, ClosesAtMinute);
    }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing")
    TArray<FICFishingSelectionEntry> FishSelections;

    /** Surveyed areas can be placed before an encounter table is authored. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing")
    bool bWaterArea = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing", meta=(ClampMin="0"))
    float EnvironmentalDamagePerSecond = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
    TSoftClassPtr<AActor> PointActorClass;
};
