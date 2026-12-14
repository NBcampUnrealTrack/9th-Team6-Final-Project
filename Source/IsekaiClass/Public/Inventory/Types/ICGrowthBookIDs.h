// 성장책을 구분할 때 쓰는 아이템 ID의 공통 판별 기준입니다.
// 가방이나 성장 시스템이 동일한 품목을 같은 방식으로 찾을 수 있게 합니다.

#pragma once
#include "CoreMinimal.h"

/** Save-only aliases: retain every old book's amount without retaining elixir gameplay. */
namespace ICGrowthBooks
{
inline FName CanonicalID(FName ID)
{
    const FString Name=ID.ToString();
    static const TCHAR* Stats[]={TEXT("STR"),TEXT("DEX"),TEXT("INT"),TEXT("CON"),TEXT("LUK")};
    static constexpr int32 Starts[]={1,4,7,10,16};
    static constexpr int32 Amounts[]={1,3,5};
    for(int32 Stat=0;Stat<5;++Stat)
    {
        if(Name==FString(TEXT("ITM_TREASURE_BOOK_"))+Stats[Stat])return FName(*FString::Printf(TEXT("ITM_GROWTH_%s_01"),Stats[Stat]));
        for(int32 Tier=0;Tier<3;++Tier)
            if(Name==FString::Printf(TEXT("ITM_ELIXIR_%03d"),Starts[Stat]+Tier))
                return FName(*FString::Printf(TEXT("ITM_GROWTH_%s_%02d"),Stats[Stat],Amounts[Tier]));
    }
    return ID;
}
}
