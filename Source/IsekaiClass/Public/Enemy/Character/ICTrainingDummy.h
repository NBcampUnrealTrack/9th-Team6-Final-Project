// 플레이어가 플레이 중 공격을 시험할 수 있는 훈련용 대상입니다.
// 다른 몬스터의 일과나 이동에 의존하지 않고 타격·수치 확인을 돕습니다.

#pragma once

#include "Enemy/Character/ICEnemyBase.h"
#include "ICTrainingDummy.generated.h"

UCLASS(Blueprintable)
class ISEKAICLASS_API AICTrainingDummy : public AICEnemyBase
{
    GENERATED_BODY()
public:
    AICTrainingDummy();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void HandleZeroHP() override;
    virtual bool ShouldShowHealthBar() const override;
};
