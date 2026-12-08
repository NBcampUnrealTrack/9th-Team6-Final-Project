#pragma once
#include "CoreMinimal.h"

/** Korean source text and translated FText for game UI. */
namespace ICLocalization
{
    inline constexpr int32 LanguageCount = 3;
    ISEKAICLASS_API void ApplyLanguage(int32 Language);
    ISEKAICLASS_API FText Localize(const FText& Text);
}
