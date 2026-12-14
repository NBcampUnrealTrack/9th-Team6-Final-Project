// 모든 게임 정의가 사용하는 ID, 공통 플래그, 조회 결과 형식을 정의합니다.
// 개별 데이터 표가 공통 기준을 따르도록 하고 ID를 찾지 못했을 때의 이유도 표현합니다.

#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "Debug/ICLog.h"
#include "Data/Validation/ICDefinitionLibrary.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"

EDataValidationResult FICDefinitionRow::IsDataValid(FDataValidationContext& Context) const
{
    IC_TRACE_FUNCTION();
    bool bValid = true;
    if (!UICDefinitionLibrary::IsDefinitionIDValid(ID))
    { Context.AddError(FText::FromString(TEXT("Definition ID must use A-Z, 0-9, underscore, at most 40 characters."))); bValid = false; }
    if (DataVersion < 1)
    { Context.AddError(FText::FromString(TEXT("DataVersion must be positive."))); bValid = false; }
    if(!bValid) UE_LOG(LogICData, Log, TEXT("[Row.Validation] ID=%s DataVersion=%d: ID 형식 또는 버전 검사 실패"),*ID.ToString(),DataVersion);
    return bValid ? EDataValidationResult::Valid : EDataValidationResult::Invalid;
}
#endif
