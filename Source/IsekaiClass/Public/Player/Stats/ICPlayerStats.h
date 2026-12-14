// 플레이어의 스탯 종류와 기본 능력치 구조를 정의합니다.
// 직업이나 성장에서 받은 값이 계산과 저장에서 같은 단위로 사용됩니다.

#pragma once
#include "CoreMinimal.h"
#include "Debug/ICLog.h"
#include "ICPlayerStats.generated.h"

UENUM(BlueprintType)
enum class EPlayerMainStat : uint8
{
    Strength ,
    Dexterity ,
    Intelligence ,
    Constitution ,
    Charisma UMETA(Hidden),
    Luck ,
    None
};

USTRUCT(BlueprintType)
struct FPlayerMainStats
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) int32 Strength=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) int32 Dexterity=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) int32 Intelligence=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) int32 Constitution=1;
    UPROPERTY(SaveGame) int32 Charisma=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) int32 Luck=1;

    int32 Get(EPlayerMainStat Stat) const
    {
        IC_TRACE_FUNCTION();
        switch(Stat)
        {
        case EPlayerMainStat::Strength:return Strength;
        case EPlayerMainStat::Dexterity:return Dexterity;
        case EPlayerMainStat::Intelligence:return Intelligence;
        case EPlayerMainStat::Constitution:return Constitution;
        case EPlayerMainStat::Charisma:return 0;
        case EPlayerMainStat::Luck:return Luck;
        default:return 0;
        }
    }

    int32 Add(EPlayerMainStat Stat,int32 Amount)
    {
        IC_TRACE_FUNCTION();
        int32* Value=nullptr;
        switch(Stat)
        {
        case EPlayerMainStat::Strength:Value=&Strength;break;
        case EPlayerMainStat::Dexterity:Value=&Dexterity;break;
        case EPlayerMainStat::Intelligence:Value=&Intelligence;break;
        case EPlayerMainStat::Constitution:Value=&Constitution;break;
        case EPlayerMainStat::Charisma:return 0;
        case EPlayerMainStat::Luck:Value=&Luck;break;
        default:return 0;
        }
        const int32 Before=*Value;*Value=FMath::Clamp(Before+FMath::Max(0,Amount),1,10000);return *Value-Before;
    }

    bool IsValid() const
    {
        IC_TRACE_FUNCTION();
        return Strength>=1&&Strength<=10000&&Dexterity>=1&&Dexterity<=10000&&Intelligence>=1&&Intelligence<=10000&&Constitution>=1&&Constitution<=10000&&Charisma>=1&&Charisma<=10000&&Luck>=1&&Luck<=10000;
    }
};
