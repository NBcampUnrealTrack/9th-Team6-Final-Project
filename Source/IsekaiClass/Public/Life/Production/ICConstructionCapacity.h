// 가구·건축을 배치할 수 있는 수량이나 공간 조건을 계산합니다.
// 새 배치를 시작하거나 확정하기 전에 집에 남은 여유를 판단합니다.

#pragma once
#include "CoreMinimal.h"
struct FICWorldState;

namespace ICConstructionCapacity
{
    /** Running and ready jobs hold capacity across every physical workstation. */
    ISEKAICLASS_API int32 PendingCount(const FICWorldState& State,FName Variant,FGuid IgnoreJob={});
    ISEKAICLASS_API bool CanAdd(const FICWorldState& State,FName Variant,int32 Count,FGuid IgnoreJob={});
}
