#pragma once
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"

// 빈 테스트 월드에도 필드 AI가 검사하는 실제 이동 가능 바닥을 제공한다.
inline bool ICBuildMonsterTestFloor(UWorld* World, FAutomationTestBase& Test)
{
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Test.TestNotNull(TEXT("Solid test geometry"), Cube)) return false;

    const auto AddSolid = [&](const FVector& Position, const FVector& Scale)
    {
        auto* Actor = World->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator);
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetStaticMesh(Cube);
        Mesh->SetCollisionProfileName(TEXT("BlockAll"));
        Actor->SetActorScale3D(Scale);
    };
    AddSolid(FVector(0,0,-50), FVector(100,100,1));

    auto* Volume = World->SpawnActor<ANavMeshBoundsVolume>();
    auto* Bounds = NewObject<UBoxComponent>(Volume);
    Volume->AddInstanceComponent(Bounds);
    Bounds->SetupAttachment(Volume->GetRootComponent());
    Bounds->SetBoxExtent(FVector(4950,4950,500));
    Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Bounds->SetCanEverAffectNavigation(false);
    Bounds->RegisterComponent();
    FNavigationSystem::AddNavigationSystemToWorld(*World, FNavigationSystemRunMode::GameMode, nullptr, true, true);
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
    if (!Test.TestNotNull(TEXT("Navigation system"), Nav)) return false;
    FlushAsyncLoading();
    Nav->RemoveNavigationBuildLock(ENavigationBuildLock::AsyncLoadLock, UNavigationSystemV1::ELockRemovalRebuildAction::NoRebuild);
    Nav->OnNavigationBoundsUpdated(Volume);
    Nav->Tick(0.f);
    if (!Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate))
    {
        auto* Recast = World->SpawnActor<ARecastNavMesh>();
        if (!Nav->GetSupportedAgents().IsEmpty()) Recast->SetConfig(Nav->GetSupportedAgents()[0]);
        Nav->RequestRegistrationDeferred(*Recast);
    }
    Nav->Build();
    FNavLocation Floor;
    return Test.TestTrue(TEXT("Test floor is navigable"), Nav->ProjectPointToNavigation(FVector::ZeroVector,Floor,FVector(50,50,150)));
}
