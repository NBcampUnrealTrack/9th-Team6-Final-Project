#pragma once

#include "CoreMinimal.h"

/** Sale pricing for quality-bearing materials. Seed definitions already contain
 * their grade-specific price and must be quoted without a second multiplier. */
namespace ICGradePricing
{
inline int32 MaterialSalePrice(int32 BasePrice, int32 Grade)
{
    if (BasePrice <= 0) return 0;
    const int32 Index = FMath::Clamp(Grade, 0, 4);
    constexpr int32 Percent[] = {100, 135, 180, 250, 360};
    const int64 Scaled = (int64(BasePrice) * Percent[Index] + 99) / 100;
    return static_cast<int32>(FMath::Min<int64>(MAX_int32, FMath::Max<int64>(Scaled, int64(BasePrice) + Index)));
}
}
