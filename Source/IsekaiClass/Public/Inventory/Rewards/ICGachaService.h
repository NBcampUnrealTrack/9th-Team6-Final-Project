// 뽑기 요청의 비용과 유효성을 확인하고 보상을 결정합니다.
// 결과를 가방과 월드 상태에 등록하여 진행 중 지급이나 결제가 불일치하지 않게 합니다.

#pragma once
#include "World/State/ICWorldStateTypes.h"
#include "Data/Rows/Life/ICGachaMachineRow.h"
class UICDefinitionSubsystem;

struct FICGachaDrawResult
{
    FICItemAmount Prize;
    int32 ReceivedCount=0;
    int32 DroppedCount=0;
    FText Failure;
};

class ISEKAICLASS_API FICGachaService
{
public:
    /** Stages payment, prize and overflow together. Caller commits the candidate once. */
    static bool PrepareDraw(FICWorldState& Candidate,const FICGachaMachineRow& Rule,UICDefinitionSubsystem* Definitions,FRandomStream& Random,const FVector& Position,double PlaySecond,FICGachaDrawResult& Result);
};
