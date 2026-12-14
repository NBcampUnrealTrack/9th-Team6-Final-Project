// 플레이어에게 속하는 게임 상태를 엔진의 PlayerState에 연결합니다.
// 화면이나 조종 캐릭터가 바뀌더라도 플레이어의 정보를 참조할 수 있는 역할입니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "World/State/ICWorldStateTypes.h"
#include "ICPlayerState.generated.h"

class UICWorldStateSubsystem;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FICPlayerSnapshotChanged);


UCLASS(Blueprintable)
class ISEKAICLASS_API AICPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UFUNCTION(BlueprintPure, Category="IC|Player") FICCharacterState GetPlayerSnapshot() const;
    UFUNCTION(BlueprintPure, Category="IC|Player") FICInventoryState GetInventorySnapshot() const;
    UFUNCTION(BlueprintPure, Category="IC|Player") int32 GetGold() const;
    UFUNCTION(BlueprintPure, Category="IC|Player") bool IsPlayerCreated() const;
    UPROPERTY(BlueprintAssignable, Category="IC|Player") FICPlayerSnapshotChanged OnSnapshotChanged;
private:
    UICWorldStateSubsystem* GetWorldState() const;
    UFUNCTION() void HandleCharacterChanged(FName CharacterId);
    UFUNCTION() void HandleSnapshotChanged();
};
