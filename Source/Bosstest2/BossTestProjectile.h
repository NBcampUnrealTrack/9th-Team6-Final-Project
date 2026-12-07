#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BossTestProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;

UCLASS()
class BOSSTEST2_API ABossTestProjectile : public AActor
{
    GENERATED_BODY()

public:
    ABossTestProjectile();

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category="Projectile")
    TObjectPtr<USphereComponent> CollisionSphere;

    UPROPERTY(VisibleAnywhere, Category="Projectile")
    TObjectPtr<UStaticMeshComponent> VisualMesh;

    UPROPERTY(VisibleAnywhere, Category="Projectile")
    TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

    UPROPERTY(EditDefaultsOnly, Category="Projectile|Combat", meta=(ClampMin="0.0"))
    float Damage = 100.0f;

    UPROPERTY(EditDefaultsOnly, Category="Projectile|Combat", meta=(ClampMin="0.0", Units="Seconds"))
    float LifeSeconds = 5.0f;

    UFUNCTION()
    void HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);
};
