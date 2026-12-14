// 게임이 사용할 현지화 문구를 ID로 찾는 공통 기능을 제공합니다.
// UI가 문장 자체를 제각각 작성하지 않고 프로젝트 문구 자료에서 가져오도록 합니다.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ICTextLibrary.generated.h"

class UStringTable;

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICTextLookupResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) bool bSuccess = false;
    UPROPERTY(BlueprintReadOnly) FText Text;
    UPROPERTY(BlueprintReadOnly) FString FailureReason;
};

UCLASS()
class ISEKAICLASS_API UICTextLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:

    UFUNCTION(BlueprintPure, Category="IC|Text")
    static FICTextLookupResult ResolveText(UStringTable* Table, const FString& Key);
    static FICTextLookupResult ResolveQuestText(const FString& Key, UStringTable* LegacyTable = nullptr);

    UFUNCTION(BlueprintCallable, Category="IC|Text|Authoring", meta=(DevelopmentOnly))
    static bool ReplaceTextSources(UStringTable* Table, const TMap<FString,FString>& Sources);
};
