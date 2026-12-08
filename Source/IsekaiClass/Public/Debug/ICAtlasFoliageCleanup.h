#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ICAtlasFoliageCleanup.generated.h"

/** Editor-only inspection and exact-type cleanup for the atlas placement audit. */
UCLASS()
class ISEKAICLASS_API UICAtlasFoliageCleanup : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="IC|Editor|Atlas", meta=(WorldContext="WorldContext"))
    static TArray<FString> InspectAtlasFoliage(UObject* WorldContext);

    /** Refuses to edit unless both exact asset paths and total instance count match. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor|Atlas", meta=(WorldContext="WorldContext"))
    static bool RemoveAtlasFoliage(UObject* WorldContext, const TArray<FString>& ExpectedPaths, int32 ExpectedInstances);

    /** Edit the authored foliage list using exact, unique matches from a placement audit. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor|Atlas")
    static bool RemoveFoliageAt(AActor* Actor, const TArray<FVector>& Positions);
};
