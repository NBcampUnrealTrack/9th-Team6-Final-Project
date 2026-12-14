// 피격·사망 등으로 떨어지는 무기의 시험 동작을 구현합니다.
// 무기 모델과 물리 움직임이 화면에서 어떻게 보이는지 확인하는 데 쓰입니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ResearchDroppedWeapon.generated.h"
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class BOSSTEST2_API AResearchDroppedWeapon : public AActor
{
    GENERATED_BODY()
public:
    AResearchDroppedWeapon();
    void InitializeWeapon(UStaticMesh* Asset,float Lifetime,const FVector& ImpulseDirection);
    UFUNCTION(BlueprintPure,Category="Dropped Weapon")
    UStaticMeshComponent* GetWeaponMesh() const { return Mesh; }
private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Mesh;
};
