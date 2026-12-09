#pragma once

#include "Core/ICGameMode.h"
#include "ICMonsterTestGameMode.generated.h"

// Temporary game mode for the isolated monster recording level.
UCLASS()
class ISEKAICLASS_API AICMonsterTestGameMode : public AICGameMode
{
    GENERATED_BODY()
public:
    AICMonsterTestGameMode();
};
