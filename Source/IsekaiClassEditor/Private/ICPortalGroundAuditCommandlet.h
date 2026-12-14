// 월드 파티션 포탈의 바닥 높이와 배치를 검사합니다.
// 기본 실행은 확인만 하며, 적용 모드에서는 선택한 위치를 조정하고 전후 결과를 기록합니다.

#pragma once
#include "Commandlets/Commandlet.h"
#include "ICPortalGroundAuditCommandlet.generated.h"

/** Measure WP portals; explicit -Apply aligns their height and preserves warp arrivals. */
UCLASS()
class UICPortalGroundAuditCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UICPortalGroundAuditCommandlet();
    virtual int32 Main(const FString& Params) override;
};
