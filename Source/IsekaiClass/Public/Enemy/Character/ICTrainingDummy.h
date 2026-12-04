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
