// 생활 활동에서 얻는 숙련 경험치와 품질 보너스를 관리합니다.
// 작업에 성공한 기록과 현재 숙련도를 읽어 적용할 혜택을 계산합니다.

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
    /** C/B/A/S/R weights; also used by ranching for existing data compatibility. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(DisplayName="Production grade weights")) TArray<double> RanchGradeWeights;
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
    void Award(FICWorldState& State, FName Track, int32 RecipeXP = 0) const;
    void ConsumeActionBonus(FICWorldState& State, FName Track, double Now, double& SPCost, double& Duration) const;
    static int32 AwardAmount(const FICLifeMasteryRow& Row, int32 RecipeXP);
    static int32 RollMaterialGrade(const FICLifeMasteryRow& Row,double Uniform01);

private:
    UPROPERTY(Transient) TObjectPtr<UDataTable> Rules;
};
