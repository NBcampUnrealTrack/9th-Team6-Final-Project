// 아틀라스 자료와 관련된 폴리지 배치를 에디터에서 점검·정리합니다.
// 풀과 나무를 한꺼번에 배치하는 폴리지의 대상과 실제 위치를 비교할 때 사용합니다.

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
