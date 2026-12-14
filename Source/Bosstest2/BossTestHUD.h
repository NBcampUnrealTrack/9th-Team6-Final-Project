// 보스 시험 환경에서 화면 위에 정보를 보여 주는 HUD입니다.
// 실험 플레이에서 보스나 캐릭터 상태를 확인하는 데 사용합니다.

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
