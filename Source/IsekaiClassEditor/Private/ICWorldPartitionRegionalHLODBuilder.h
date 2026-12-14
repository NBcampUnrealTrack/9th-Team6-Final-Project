#pragma once

#include "WorldPartition/WorldPartitionHLODsBuilder.h"
#include "ICWorldPartitionRegionalHLODBuilder.generated.h"

/** Build HLOD proxies only where an explicit world-space rectangle is supplied. */
UCLASS()
class UICWorldPartitionRegionalHLODBuilder : public UWorldPartitionHLODsBuilder
{
    GENERATED_BODY()

public:
    explicit UICWorldPartitionRegionalHLODBuilder(const FObjectInitializer& Initializer)
        : Super(Initializer) {}

    virtual bool PreWorldInitialization(UWorld* InWorld, FPackageSourceControlHelper& PackageHelper) override;
};
