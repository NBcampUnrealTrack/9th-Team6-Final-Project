// UI 코드에서 프로젝트 문구를 가져오고 값이 들어가는 문장을 만드는 보조 기능입니다.
// 이름이나 수치가 들어가는 문장도 번역 가능한 형태로 가져옵니다.

#pragma once
#include "CoreMinimal.h"
#include "Data/Text/ICLocalization.h"

/** One localization source for native UI labels and gameplay notices. */
namespace ICText
{
    inline FText Get(const TCHAR* Key)
    {
        return ICLocalization::Localize(FText::FromStringTable(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.ST_IC_UI"), Key));
    }
    inline FFormatArgumentValue Argument(const TCHAR* Value) { return FText::FromString(Value); }
    inline FFormatArgumentValue Argument(const FString& Value) { return FText::FromString(Value); }
    inline FFormatArgumentValue Argument(const FText& Value) { return Value; }
    template<class T> FFormatArgumentValue Argument(T Value) { return FFormatArgumentValue(Value); }
    template<class... T> FText FormatText(const TCHAR* Key,T... Values)
    {
        const FFormatOrderedArguments Arguments{Argument(Values)...};
        return FText::Format(Get(Key),Arguments);
    }
    template<class... T> FString Format(const TCHAR* Key,T... Values)
    {
        return FormatText(Key,Values...).ToString();
    }
}
