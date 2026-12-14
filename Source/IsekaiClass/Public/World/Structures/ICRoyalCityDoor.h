// 왕도에 배치한 문 오브젝트와 열고 닫는 상호작용을 구현합니다.
// 플레이어가 가까이 왔을 때 문 상태와 이동·충돌에 필요한 부분을 함께 관리합니다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ICRoyalCityDoor.generated.h"

class ACharacter;
class UBoxComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** A hinged door for the original medieval village doorway kit. */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICRoyalCityDoor : public AActor
{
    GENERATED_BODY()

public:
    AICRoyalCityDoor();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door|Appearance")
    TObjectPtr<UStaticMesh> DoorMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door|Appearance")
    TObjectPtr<UStaticMesh> FrameMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door|Appearance", meta = (ClampMin = "0"))
    float LeafHalfWidth = 70.f;
    UPROPERTY(EditAnywhere, Category="Door|Appearance") float FitLeafHeight = 0.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door|Movement")
    bool bOpenInward = true;

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;
    UFUNCTION() void DestroyAttachedDoor(AActor* Parent);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY(VisibleAnywhere, Category = "Door")
    TObjectPtr<USceneComponent> Hinge;

    UPROPERTY(VisibleAnywhere, Category = "Door")
    TObjectPtr<UStaticMeshComponent> Leaf;

    UPROPERTY(VisibleAnywhere, Category = "Door")
    TObjectPtr<UStaticMeshComponent> Frame;

    UPROPERTY(VisibleAnywhere, Category = "Door")
    TObjectPtr<UBoxComponent> Approach;

    FTimerHandle CloseTimer;
    float TargetAngle = 0.f;

    UFUNCTION()
    void OnApproachBegin(UPrimitiveComponent* Trigger, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
        int32 BodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    UFUNCTION()
    void OnApproachEnd(UPrimitiveComponent* Trigger, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
        int32 BodyIndex);

    bool HasApproachingCharacter() const;
    void Open();
    void CloseIfClear();
};
