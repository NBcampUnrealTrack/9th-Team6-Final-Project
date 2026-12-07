#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BossTestGameMode.generated.h"

UCLASS(Blueprintable)
class BOSSTEST2_API ABossTestGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ABossTestGameMode();
    virtual void StartPlay() override;
};

