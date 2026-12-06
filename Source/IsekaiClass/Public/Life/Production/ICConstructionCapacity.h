#pragma once
#include "CoreMinimal.h"
struct FICWorldState;

namespace ICConstructionCapacity
{
    /** Running and ready jobs hold capacity across every physical workstation. */
    ISEKAICLASS_API int32 PendingCount(const FICWorldState& State,FName Variant,FGuid IgnoreJob={});
    ISEKAICLASS_API bool CanAdd(const FICWorldState& State,FName Variant,int32 Count,FGuid IgnoreJob={});
}
