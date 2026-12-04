#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ICLifeMasterySubsystem.generated.h"

struct FICWorldState;

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICLifeMasteryRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Track;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Level = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 RequiresXP = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 GrantedXP = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) double ExtraYieldChance = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) double RareHatchBonus = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) double GemSuccessChance = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<double> RanchGradeWeights;
};

UCLASS()
class ISEKAICLASS_API UICLifeMasterySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    UFUNCTION(BlueprintPure, Category="IC|Life") FICLifeMasteryRow GetMastery(FName Track) const;
    UFUNCTION(BlueprintPure, Category="IC|Life") int32 GetExperience(FName Track) const;

    FICLifeMasteryRow Resolve(const FICWorldState& State, FName Track) const;
    void Award(FICWorldState& State, FName Track) const;

private:
    UPROPERTY(Transient) TObjectPtr<UDataTable> Rules;
};
