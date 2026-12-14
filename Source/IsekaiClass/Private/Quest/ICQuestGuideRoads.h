// 기존 도로나 경로의 연결 정보를 퀘스트 안내에 사용합니다.
// 도로를 통해 어느 지점으로 이어지는지 정리해 경로 판단을 도와줍니다.

#pragma once

#include "CoreMinimal.h"

class APawn;
class ARecastNavMesh;
class UNavigationSystemV1;

namespace ICQuestGuideRoads
{
    bool BuildPath(const APawn& Pawn, UNavigationSystemV1* Navigation, const ARecastNavMesh* Mesh,
        const FVector& Start, const FVector& Goal, double VisibleDistance, TArray<FVector>& Points);
}
