#pragma once

#include "CoreMinimal.h"

class APawn;
class ARecastNavMesh;
class UNavigationSystemV1;

namespace ICQuestGuideRoads
{
    bool BuildPath(const APawn& Pawn, UNavigationSystemV1* Navigation, const ARecastNavMesh* Mesh,
        const FVector& Start, const FVector& Goal, double DirectLength, double VisibleDistance, TArray<FVector>& Points);
}
