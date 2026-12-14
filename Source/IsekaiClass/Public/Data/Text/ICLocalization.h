// 같은 게임 문구를 선택한 언어에 맞게 찾도록 연결합니다.
// 문구의 원본 ID와 실행 중 사용하는 번역 자료를 분리해 관리합니다.

#pragma once
#include "CoreMinimal.h"

/** Korean source text and translated FText for game UI. */
namespace ICLocalization
{
    inline constexpr int32 LanguageCount = 3;
    ISEKAICLASS_API void ApplyLanguage(int32 Language);
    ISEKAICLASS_API FText Localize(const FText& Text);
}
