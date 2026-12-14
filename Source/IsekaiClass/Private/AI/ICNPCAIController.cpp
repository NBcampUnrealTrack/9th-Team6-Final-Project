// NPC에게 이동을 요청하고 요청의 완료나 실패를 관리합니다.
// NPC 일과에서 받은 목적지를 길찾기에 전달하며, 실제 퀘스트나 대화 내용은 다른 시스템이 결정합니다.

#include "AI/ICNPCAIController.h"

#include "NPC/Character/ICNPCBase.h"
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"

void AICNPCAIController::StopExecution()
{
    // NPC만 생활 오브젝트 예약/점유를 정리한다. 몬스터는 공용 컨트롤러 경로만 사용한다.
    if (AICNPCBase* NPC = Cast<AICNPCBase>(GetPawn()))
    {
        if (UICLifeObjectUserComponent* LifeObjectUser = NPC->GetLifeObjectUser())
        {
            LifeObjectUser->ReleaseAll(TEXT("StopExecution"));
        }
    }

    Super::StopExecution();
}
