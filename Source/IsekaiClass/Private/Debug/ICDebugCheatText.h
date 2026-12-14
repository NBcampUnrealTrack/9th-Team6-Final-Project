// 치트 결과를 확인할 때 쓰는 메시지와 출력 표현을 처리합니다.
// 명령 실행 결과와 조건 안내를 개발자가 읽을 수 있는 형태로 정리합니다.

#pragma once

#include "UI/Framework/ICText.h"

namespace ICCheatText
{
inline FText Get(const TCHAR* Key)
{
    return ICLocalization::Localize(FText::FromStringTable(
        TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Cheats.ST_IC_Cheats"), Key));
}

template<class... T>
FText Format(const TCHAR* Key, T... Values)
{
    const FFormatOrderedArguments Arguments{ICText::Argument(Values)...};
    return FText::Format(Get(Key), Arguments);
}
}
