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
