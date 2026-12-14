// 이름 입력 화면에서 입력 문자를 조합하고 수정합니다.
// 키보드 방식과 화면 내 키 선택을 통해 받은 입력을 실제 이름 문자열로 정리합니다.

#pragma once
#include "CoreMinimal.h"

/** Two-set Hangul composition, independent of the OS IME and physical keyboard. */
class ISEKAICLASS_API FICNameComposer
{
public:
    FString Text;
    bool Append(TCHAR Character);
    void Backspace();
    void Clear() { Text.Empty(); History.Reset(); }
private:
    TArray<FString> History;
};
