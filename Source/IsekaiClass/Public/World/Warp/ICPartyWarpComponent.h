// 워프 요청을 받아 목적지 준비와 플레이어·동료 이동을 조정합니다.
// 도착지 구역이 준비된 뒤 위치를 바꾸어, 로드가 덜 된 바닥에 캐릭터가 놓이는 문제를 피합니다.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ICPartyWarpComponent.generated.h"

class FICDestinationStreaming;

/** Executes a paid warp for the player and every active, living party member. */
UCLASS(ClassGroup=(IC), meta=(BlueprintSpawnableComponent))
class ISEKAICLASS_API UICPartyWarpComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UICPartyWarpComponent();

    /** Registers one visited Warp Stone when the player is beside the supplied stone location. */
    UFUNCTION(BlueprintCallable, Category="IC|Warp")
    bool UnlockWarp(FName WarpID, FVector StoneLocation, FString& OutReason);

    UFUNCTION(BlueprintPure, Category="IC|Warp")
    bool IsWarpUnlocked(FName WarpID) const;

    UFUNCTION(BlueprintCallable, Category="IC|Warp")
    bool CanWarp(FName DestinationWarpID, int32 CostGold, FString& OutReason) const;

    /** Warps the owning player and active living companions. Gold is charged only on success. */
    UFUNCTION(BlueprintCallable, Category="IC|Warp")
    bool WarpParty(FName DestinationWarpID, int32 CostGold, FString& OutReason);
    TSharedPtr<FICDestinationStreaming> PrepareDestination(FName DestinationWarpID) const;
    bool WarpPartyPrepared(FName DestinationWarpID, int32 CostGold, FString& OutReason);

#if !UE_BUILD_SHIPPING
    /** Uses the normal arrival and party placement for a locked or unlocked destination. */
    bool DebugWarpParty(FName DestinationWarpID, FString& OutReason);
#endif

    /** Returns the player to the village home. Companions can catch up if their placement is unavailable. */
    bool GetHomeRecoveryLocation(FVector& Location) const;
    bool RecoverToHome(FString& OutReason, bool bDestinationReady = false);

    /** A UI helper: all saved unlocked destination IDs. */
    UFUNCTION(BlueprintPure, Category="IC|Warp")
    TArray<FName> GetUnlockedWarpIDs() const;

protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    TSharedPtr<FICDestinationStreaming> BorderStreaming;
    double BorderExpiresAt = 0.;
    class AICPlayerCharacter* GetPlayerCharacter() const;
    class UICWorldStateSubsystem* GetWorldState() const;
    bool ResolveWarp(FName WarpID, struct FICWarpRow& OutWarp, FString& OutReason) const;
    bool CanWarpInternal(FName DestinationWarpID, int32 CostGold, FString& OutReason, bool bRequireUnlock) const;
    bool WarpPartyInternal(FName DestinationWarpID, int32 CostGold, FString& OutReason, bool bRecoveringHome,
        bool bDestinationReady = false, bool bRequireUnlock = true);
};
