// 개발·검증용 콘솔 치트의 요청을 처리합니다.
// 돈, 이름이나 ID, 아이템 등 입력을 읽어 캐릭터와 월드 상태가 검사 가능한 형태로 바뀌게 합니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "ICDebugCheatManager.generated.h"

UCLASS() 
class ISEKAICLASS_API UICDebugCheatManager : public UCheatManager
{
    GENERATED_BODY()
public:
    UFUNCTION(Exec) void ICCreateTestPlayer();
    UFUNCTION(Exec) void ICAddGameMinutes(double Minutes);
    /** Advance the game calendar by hours, including fractional hours. */
    UFUNCTION(Exec) void ICAddGameHours(double Hours);
    UFUNCTION(Exec) void ICGiveItem(FName ItemId, int32 Count);
    /** Give one of each starter weapon together. Requires room for all four. */
    UFUNCTION(Exec) void ICGiveStarterWeapons();
    UFUNCTION(Exec) void ICEquipStarterWeapons();
    UFUNCTION(Exec) void ICRecruitTestParty();
    /** 촬영·테스트용: 플레이어와 파티 동료 능력치를 세미보스(R01급)를 잡을 수준으로 임시 설정하고 HP·MP를 채운다. 0이면 기본 120. */
    UFUNCTION(Exec) void ICCombatReady(int32 MainStat);
    /** Unlock every registered pet by bringing its essence count to at least 100. */
    UFUNCTION(Exec) void ICGiveAllPetEssence();
    /** Assign unlocked pets to the player and current companions for a follow preview. */
    UFUNCTION(Exec) void ICEquipTestPets();
    UFUNCTION(Exec) void ICGiveGold();
    UFUNCTION(Exec) void ICDepositGold();
    UFUNCTION(Exec) void ICGiveRanchPets();
    UFUNCTION(Exec) void ICGiveRanchPet(const FString& Number);
    UFUNCTION(Exec) void ICRanchPets();
    UFUNCTION(Exec) void ICWarp(const FString& Region);
    UFUNCTION(Exec) void ICMaxAffinity(const FString& Region);
    UFUNCTION(Exec) void ICGiveRegionRecipes(const FString& Region);
    UFUNCTION(Exec) void ICGiveRegionItems(const FString& Region);
    UFUNCTION(Exec) void ICSetStat(FName Stat, const FString& Value);
    UFUNCTION(Exec) void ICStats();
    UFUNCTION(Exec) void ICSetAffinity(FName NpcId, int32 Value);
    /** Increase a registered NPC's current affinity, capped at five hearts (500). */
    UFUNCTION(Exec) void ICAddAffinity(FName NpcId, int32 Amount);
    UFUNCTION(Exec) void ICTeleport(float X, float Y, float Z);
    /** 세바로그 보스 검증 맵(L_OpenWorld_BossValidation)을 열거나, 그 맵 안에서는 보스룸 입구 앞으로 이동한다. */
    UFUNCTION(Exec) void ICBossEntrance();
    /** ICBossEntrance를 쓰기 직전 위치로 돌아간다. 같은 맵이면 순간이동, 보스 검증 맵이면 원래 맵으로 이동(위치를 모르면 메인 맵 PlayerStart). */
    UFUNCTION(Exec) void ICBossReturn();
    /** 보스 테스트 맵(L_BossArena_CombatTest)의 세미보스 방으로 이동. 예: ICSemiRoom R02 */
    UFUNCTION(Exec) void ICSemiRoom(const FString& Region);
    UFUNCTION(Exec) void ICCompleteActiveQuests();
    UFUNCTION(Exec) void ICInteractNearestNPC();
    UFUNCTION(Exec) void ICEndNPCInteraction();
    UFUNCTION(Exec) void ICShopOffers(FName ServiceID);
    UFUNCTION(Exec) void ICShopBuy(FName ServiceID, FName ItemID, int32 Count);
    UFUNCTION(Exec) void ICShopSell(FName ServiceID, FName ItemID, int32 Count);
    /** 모든 생활 오브젝트의 슬롯 점유 상태와 사용 NPC ID를 Output Log에 출력한다. */
    UFUNCTION(Exec) void ICLifeObjectDump();
    /** 1이면 생활 오브젝트 머리 위에 점유 상태를 표시한다(ic.LifeObject.Debug와 같음). */
    UFUNCTION(Exec) void ICLifeObjectDebug(int32 bEnabled);
    /** 가장 가까운 NPC 액터를 제거한다(제거 후 점유가 남지 않는지 확인용). */
    UFUNCTION(Exec) void ICDestroyNearestNPC();
private:
    void GrantGold(int32 Amount);
    TWeakObjectPtr<class AICNPCBase> DebugInteractingNPC;
};
