#pragma once
#include "Commandlets/Commandlet.h"
#include "ICGraphAuditCommandlet.generated.h"

// 에셋을 저장하지 않고 편집기 그래프의 연결을 조사합니다.
UCLASS()
class UICGraphAuditCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UICGraphAuditCommandlet();
    virtual int32 Main(const FString& Params) override;
};
