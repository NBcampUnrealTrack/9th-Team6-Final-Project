// 번역 자료의 키와 문구를 검사하거나 내보내는 에디터용 명령입니다.
// 게임을 직접 플레이하지 않고 커맨드렛으로 실행해 한국어 원문과 번역 연결을 확인합니다.

#pragma once

#include "Commandlets/Commandlet.h"
#include "ICLocalizationAuditCommandlet.generated.h"

/** Checks Korean source text, English and Japanese catalogues, and formatting arguments. */
UCLASS()
class UICLocalizationAuditCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    UICLocalizationAuditCommandlet();
    virtual int32 Main(const FString& Params) override;
};
