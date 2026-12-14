// 플레이어와 목표 사이에서 안내에 사용할 경로를 계산합니다.
// 맵의 길찾기 데이터를 이용해 이동할 수 있는 경로를 찾는 부분입니다.

#pragma once

#include "CoreMinimal.h"
#include "AI/Navigation/NavigationTypes.h"

class ARecastNavMesh;
class UWorld;

namespace ICQuestGuidePath
{
    // Route points use ground coordinates, including optional step bridges. The caller adds VisualHeight.
    bool BuildStepBridge(UWorld& World, const FVector& From, const FVector& To,
        float VisualHeight, const AActor* Owner, TArray<FVector>& Points);
    bool FindAcrossSteps(UWorld& World, const ARecastNavMesh& Mesh,
        const FNavLocation& Start, const FNavLocation& Goal, float MaxHorizontalGap,
        float VisualHeight, const AActor* Owner, TArray<FVector>& Points);
}
