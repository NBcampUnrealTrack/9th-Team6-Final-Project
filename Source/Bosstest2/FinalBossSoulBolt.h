#pragma once
#include "GameFramework/Actor.h"
#include "FinalBossSoulBolt.generated.h"
class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class AFinalBossCharacter;
class UNiagaraComponent;
class UNiagaraSystem;

UCLASS()
class BOSSTEST2_API AFinalBossSoulBolt : public AActor
{
    GENERATED_BODY()
public:
    AFinalBossSoulBolt();
    void InitializeBolt(AFinalBossCharacter* Boss,float Damage,int32 Serial,float LifeSeconds,const FLinearColor& Color,UNiagaraSystem* TrailSystem);
private:
    UFUNCTION()
    void HandleHit(UPrimitiveComponent* Component,AActor* Other,UPrimitiveComponent* OtherComponent,FVector Impulse,const FHitResult& Hit);
    UPROPERTY() TObjectPtr<USphereComponent> Collision;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
    UPROPERTY() TObjectPtr<UProjectileMovementComponent> Movement;
    UPROPERTY() TObjectPtr<UNiagaraComponent> Trail;
    TWeakObjectPtr<AFinalBossCharacter> Source;
    float HitDamage=0;
    int32 AttackSerial=0;
};
