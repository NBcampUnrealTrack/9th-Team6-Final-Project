// 플레이어가 집에 놓은 가구의 설치·표시·상호작용을 다룹니다.
// 저장된 품목과 위치를 실제 맵 오브젝트로 연결하는 코드입니다.

#pragma once

#include "CoreMinimal.h"
#include "Interaction/ICInteractionActor.h"
#include "Life/World/ICHouseBuildTypes.h"
#include "ICHouseFurnishing.generated.h"

class AICPlayerCharacter;
class UPointLightComponent;

UCLASS()
class ISEKAICLASS_API AICHouseFurnishing : public AICInteractionActor
{
    GENERATED_BODY()

public:
    AICHouseFurnishing();
    static bool Supports(EICHousePiece Kind);
    void Configure(const FICHousePiece& Piece, const FTransform& Placement, const FTransform& Appearance);
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
    virtual FText GetInteractionText() const override;
    virtual void Tick(float DeltaTime) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void ApplyInteraction();
    void FinishInteraction();
    FName MotionName() const;

    UPROPERTY() TObjectPtr<UPointLightComponent> Light;
    UPROPERTY() TObjectPtr<AActor> BookInHand;
    TWeakObjectPtr<AICPlayerCharacter> User;
    FTimerHandle ContactTimer;
    FTimerHandle FinishTimer;
    FTransform InstalledPose;
    FTransform PlacementPose;
    EICHousePiece Kind = EICHousePiece::Decor;
    FGuid PieceID;
    float MoveProgress = 0.f;
    float MoveStart = 0.f;
    float MoveEnd = 0.f;
    bool bOn = false;
};
