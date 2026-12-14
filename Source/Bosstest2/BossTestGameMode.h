// 보스 모션과 전투를 검토하는 시험 맵의 시작 설정입니다.
// 테스트에 사용할 캐릭터와 HUD 등 필요한 타입을 정합니다.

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

