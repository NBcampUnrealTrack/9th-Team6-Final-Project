// 아이템과 골드 등 보상을 가방과 월드 상태에 지급합니다.
// 보상 출처가 달라도 정해진 지급 경로를 써서 가방 공간이나 기록을 일관되게 처리합니다.

#pragma once
#include "CoreMinimal.h"
#include "World/State/ICWorldStateTypes.h"
class UICDefinitionSubsystem;
struct FICMonsterRow;
struct FICRewardRow;
class ISEKAICLASS_API FICRewardService
{
public:
    static bool ApplyFixedReward(FICWorldState& Candidate, const FICRewardRow& Reward,
        UICDefinitionSubsystem* Definitions, bool bApplyRewardBonus = true);

    static bool PrepareMonsterDefeat(FICWorldState& Candidate,FName SpawnKey,const FICMonsterRow& Monster,UICDefinitionSubsystem* Definitions,double PlaySecond,FString& Reason);
    static bool PrepareLifeLoot(FICWorldState& Candidate,FName DropTableID,const FGuid& Receipt,UICDefinitionSubsystem* Definitions,const FVector& Position,double PlaySecond,TArray<FICItemAmount>& Received,FString& Reason);
};
