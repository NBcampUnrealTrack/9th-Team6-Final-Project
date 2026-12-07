#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ICAtlasAchievementLibrary.generated.h"

struct FICWorldState;
struct FICLifeAchievementRow;

/** Gameplay receipts are recorded inside the same transaction as their rewards. */
USTRUCT(BlueprintType)
struct FICAtlasAchievementEvent
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FGuid ActionID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Event;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName TargetID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Origin = TEXT("direct");
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSuccess = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FString, FString> Values;
};

UCLASS()
class ISEKAICLASS_API UICAtlasAchievementLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    static void BeginEncounter(UObject* Context, FName SpawnKey);
    static void CombatMetric(UObject* Context, FName Metric);
    static void CombatMetric(FICWorldState& State, FName Metric);
    static FICAtlasAchievementEvent Make(FGuid Action, FName Event, FName Target, FName Region, int32 Quantity, int32 Grade, double GameMinute);
    static void ObserveTransaction(FICWorldState& Next, const FICWorldState& Before, FGuid Transaction, class UGameInstance* GI);
    static void Record(FICWorldState& State, const FICAtlasAchievementEvent& Event);
    static FIntPoint Progress(const FICLifeAchievementRow& Row, const FICWorldState& State);
    UFUNCTION(BlueprintCallable, Category="IC|Achievements", meta=(WorldContext="WorldContext"))
    static bool ReportEvent(UObject* WorldContext, const FICAtlasAchievementEvent& Event);
};
