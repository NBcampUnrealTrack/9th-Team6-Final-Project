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
