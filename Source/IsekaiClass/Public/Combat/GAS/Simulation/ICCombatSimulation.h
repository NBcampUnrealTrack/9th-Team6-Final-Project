// 전투 계산을 플레이와 분리해 확인할 수 있는 시뮬레이션 보조 코드입니다.
// 입력으로 받은 캐릭터·행동 조건을 계산에 사용해 결과를 비교할 수 있게 합니다.

#pragma once
#include "CoreMinimal.h"
#include "World/State/ICWorldStateTypes.h"
class UICDefinitionSubsystem;
namespace ICCombatSimulation
{

    ISEKAICLASS_API bool Advance(FICCharacterState& Character,const FICWorldState& World,UICDefinitionSubsystem* Definitions,double PlaySecond,double GameMinute);
    ISEKAICLASS_API bool PrepareItemStatus(FICCharacterState& Character,FName EffectID,UICDefinitionSubsystem* Definitions,FString& Reason);
    ISEKAICLASS_API bool RecoverFromSleep(FICCharacterState& Character,const FICWorldState& World,UICDefinitionSubsystem* Definitions);
}
