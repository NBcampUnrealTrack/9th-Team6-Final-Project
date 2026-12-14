// 문구 키와 번역에 필요한 자료의 연결 상태를 검사합니다.
// 표시하려는 내용이 빠졌거나 지정한 서식에 맞지 않는 항목을 발견하는 데 쓰입니다.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Data/Validation/ICDefinitionLibrary.h"
#include "ICTextValidationLibrary.generated.h"

class UStringTable;
class UDataTable;

UCLASS()
class ISEKAICLASS_API UICTextValidationLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:

    UFUNCTION(BlueprintCallable, Category="IC|Data|Validation")
    static TArray<FICDefinitionIssue> ValidateDialogueText(UDataTable* DialogueTable, UStringTable* Strings);
};
