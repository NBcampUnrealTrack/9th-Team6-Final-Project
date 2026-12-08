#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BossTestHUD.generated.h"

UCLASS()
class BOSSTEST2_API ABossTestHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
