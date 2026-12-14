// 피격·사망 등으로 떨어지는 무기의 시험 동작을 구현합니다.
// 무기 모델과 물리 움직임이 화면에서 어떻게 보이는지 확인하는 데 쓰입니다.

#include "ResearchDroppedWeapon.h"
#include "Components/StaticMeshComponent.h"

AResearchDroppedWeapon::AResearchDroppedWeapon()
{
    PrimaryActorTick.bCanEverTick=false;
    Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DroppedWeapon"));SetRootComponent(Mesh);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCanEverAffectNavigation(false);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void AResearchDroppedWeapon::InitializeWeapon(UStaticMesh* Asset,float Lifetime,const FVector& Direction)
{
    Mesh->SetStaticMesh(Asset);
    Mesh->SetCollisionObjectType(ECC_PhysicsBody);
    Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    Mesh->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    Mesh->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Mesh->BodyInstance.bUseCCD=true;
    Mesh->SetLinearDamping(0.6f);Mesh->SetAngularDamping(1.2f);
    Mesh->SetSimulatePhysics(true);
    Mesh->SetPhysicsLinearVelocity(Direction.GetSafeNormal2D()*70+FVector(0,0,45));
    Mesh->SetPhysicsAngularVelocityInDegrees(FVector(65,35,90));
    SetLifeSpan(FMath::Max(1.0f,Lifetime));
}
