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
