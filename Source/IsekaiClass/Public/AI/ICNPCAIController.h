// NPC에게 이동을 요청하고 요청의 완료나 실패를 관리합니다.
// NPC 일과에서 받은 목적지를 길찾기에 전달하며, 실제 퀘스트나 대화 내용은 다른 시스템이 결정합니다.

#pragma once

#include "CoreMinimal.h"
#include "AI/ICAIController.h"
#include "ICNPCAIController.generated.h"

/** NPC-only AI controller extension. Keeps NPC life/interactions out of the shared AI controller. */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICNPCAIController : public AICAIController
{
    GENERATED_BODY()

public:
    virtual void StopExecution() override;
};
