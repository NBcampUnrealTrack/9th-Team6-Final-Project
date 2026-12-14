// 월드 상태를 읽고 저장에 참여할 오브젝트에 공통 계약을 제공합니다.
// NPC 등 서로 다른 오브젝트가 같은 방식으로 현재 상태를 내보내거나 복원할 수 있게 합니다.

#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "World/State/ICWorldStateTypes.h"
#include "ICStateParticipant.generated.h"

class UICWorldStateSubsystem;

UINTERFACE(BlueprintType)
class ISEKAICLASS_API UICStateParticipant : public UInterface
{
    GENERATED_BODY()
};

class ISEKAICLASS_API IICStateParticipant
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="IC|State")
    bool ReadLiveState(FName CharacterId, FICCharacterState& Snapshot) const;
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="IC|State")
    bool FlushToWorldState(UICWorldStateSubsystem* WorldState);
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="IC|State")
    bool CanRestoreWorldState(const FICWorldState& Candidate) const;
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="IC|State")
    void RestoreFromWorldState(const FICWorldState& Candidate);
};
