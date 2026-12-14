#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ICWorldSurfaceCommandlet.generated.h"

UCLASS()
class UICWorldSurfaceCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UICWorldSurfaceCommandlet();
    virtual int32 Main(const FString& Params) override;
};

