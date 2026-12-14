// 몬스터만 따로 플레이해 보는 시험 맵에서 사용할 게임 모드입니다.
// 전투를 확인할 플레이어와 몬스터의 기본 구성을 빠르게 준비합니다.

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
