// 최종 보스가 사용하는 영혼탄 투사체의 이동과 충돌을 처리합니다.
// 발사된 공격이 월드의 대상과 만나면 해당 전투 효과를 요청합니다.

#include "FinalBossSoulBolt.h"
#include "FinalBossCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "NiagaraComponent.h"

AFinalBossSoulBolt::AFinalBossSoulBolt()
{
    Collision=CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));SetRootComponent(Collision);
    Collision->InitSphereRadius(65);Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Collision->SetCanEverAffectNavigation(false);
    Collision->OnComponentHit.AddDynamic(this,&AFinalBossSoulBolt::HandleHit);
    Visual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));Visual->SetupAttachment(Collision);
    Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);Visual->SetRelativeScale3D(FVector(1.3f));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(Sphere.Succeeded()) Visual->SetStaticMesh(Sphere.Object);
    Movement=CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
    Movement->UpdatedComponent=Collision;Movement->InitialSpeed=1100;Movement->MaxSpeed=1100;Movement->ProjectileGravityScale=0;
    Trail=CreateDefaultSubobject<UNiagaraComponent>(TEXT("SoulTrail"));Trail->SetupAttachment(Collision);
    Trail->SetAutoActivate(false);Trail->SetCanEverAffectNavigation(false);Trail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void AFinalBossSoulBolt::InitializeBolt(AFinalBossCharacter* Boss,float Damage,int32 Serial,float LifeSeconds,const FLinearColor& Color,UNiagaraSystem* TrailSystem)
{
    Source=Boss;HitDamage=Damage;AttackSerial=Serial;SetLifeSpan(LifeSeconds);
    Collision->IgnoreActorWhenMoving(Boss,true);
    if(TrailSystem)
    {
        Trail->SetAsset(TrailSystem);
        Trail->SetVariableFloat(TEXT("User.Ribbon Radius"),75.0f);
        Trail->SetVariableFloat(TEXT("User.Particulate Radius"),65.0f);
        Trail->SetVariableFloat(TEXT("User.Haze Radius"),45.0f);
        Trail->SetVariableFloat(TEXT("User.Haze Size"),30.0f);
        Trail->SetVariableFloat(TEXT("User.Core ColorBoost"),0.5f);
        Trail->Activate(true);
    }
    if(UMaterialInterface* Material=Boss->PhaseOverlayMaterial.LoadSynchronous())
    {
        UMaterialInstanceDynamic* MID=Visual->CreateDynamicMaterialInstance(0,Material);
        MID->SetVectorParameterValue(TEXT("PhaseColor"),Color);
        MID->SetScalarParameterValue(TEXT("Opacity"),0.95f);
    }
}
void AFinalBossSoulBolt::HandleHit(UPrimitiveComponent* Component,AActor* Other,UPrimitiveComponent* OtherComponent,FVector Impulse,const FHitResult& Hit)
{
    if(Other==Source.Get()) return;
    if(AFinalBossCharacter* Boss=Source.Get()) Boss->ResolveBoltHit(Other,HitDamage,AttackSerial);
    Destroy();
}
