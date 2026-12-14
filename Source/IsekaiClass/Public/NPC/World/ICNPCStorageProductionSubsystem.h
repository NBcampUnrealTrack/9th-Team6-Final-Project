// 주민의 생산 활동과 보관함에 물품이 생기는 기록을 관리합니다.
// 시간과 생산 규칙에 따라 NPC 저장 상태에 반영합니다.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ICNPCStorageProductionSubsystem.generated.h"

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICNPCStorageProductionRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName ContainerID;
    /** Starts daily production after the resident has actually settled in. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName UnlockQuestID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0", ClampMax="1439")) int32 GameMinuteOfDay = 720;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName ItemID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1", ClampMax="3960")) int32 Count = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1", ClampMax="3960")) int32 MaxStoredCount = 6;
};

/** Settles daily stock against game time, including when the resident and box are unloaded. */
UCLASS()
class ISEKAICLASS_API UICNPCStorageProductionSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    void SettleCurrentMinute();

private:
    UFUNCTION() void HandleMinutesAdvanced(int32 Minutes);
    UFUNCTION() void HandleTimeJump(double FromGameMinute, double ToGameMinute);
    void Settle(double GameMinute, double InitialGameMinute);

    UPROPERTY() TObjectPtr<UDataTable> ProductionTable;
    bool bTriedLoadingTable = false;
};
