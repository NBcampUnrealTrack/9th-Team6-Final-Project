// 수락 여부, 목표 달성량과 완료 등 퀘스트 진행 기록의 자료 형식입니다.
// 저장 후 이어하기에서 퀘스트를 현재 상태로 복원할 때 사용합니다.

#pragma once
#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICQuestStateTypes.generated.h"

USTRUCT(BlueprintType)
struct FICQuestState
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bAccepted = false;
    /** Accepted quests remain in the journal; only the started quest advances. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bStarted = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bCompleted = false;
    // Prevent abandoned auto-accept quests from restarting, including after loading.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bAbandoned = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TMap<FName, int32> Objectives;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bRewardClaimed = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FGuid RewardTransactionID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 CompletionCount = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double AcceptedAtGameMinute = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) double CompletedAtGameMinute = 0;
    /** A normal quest temporarily paused while this trade delivery is underway. */
    UPROPERTY(SaveGame) FName ResumeQuestAfterTrade;
};
