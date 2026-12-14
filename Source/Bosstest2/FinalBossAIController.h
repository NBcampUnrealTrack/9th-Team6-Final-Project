// 최종 보스의 대상 선택과 패턴 판단을 담당합니다.
// 보스의 전투 단계와 현재 상태에 맞는 행동을 선택해 실행시킵니다.

#pragma once
#include "SemiBossAIController.h"
#include "FinalBossAIController.generated.h"

UCLASS()
class BOSSTEST2_API AFinalBossAIController : public ASemiBossAIController
{
    GENERATED_BODY()
public:
    AFinalBossAIController();
};
