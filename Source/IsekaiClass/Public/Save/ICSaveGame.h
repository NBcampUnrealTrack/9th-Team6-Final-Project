// 저장 슬롯에 들어가는 게임 상태와 미리보기 정보를 정의합니다.
// Unreal의 SaveGame 형식과 프로젝트 저장 데이터가 만나는 자료 구조입니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "World/State/ICWorldStateTypes.h"
#include "ICSaveGame.generated.h"

UCLASS()
class ISEKAICLASS_API UICSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UICSaveGame();
    static constexpr int32 CurrentVersion = 3;
    static bool EncodeForFile(UICSaveGame* Save, TArray<uint8>& Bytes);
    static UICSaveGame* DecodeFile(const TArray<uint8>& Bytes);
    static bool IsFutureFile(const TArray<uint8>& Bytes);
    bool UpgradeFromVersion2();
    UPROPERTY(SaveGame) int32 SaveVersion = CurrentVersion;
    UPROPERTY(SaveGame) int32 Slot = 0;
    UPROPERTY(SaveGame) FDateTime SavedAt;
    UPROPERTY(SaveGame) FICWorldState WorldState;
    UPROPERTY(SaveGame) FICClockState Clock;
    UPROPERTY(SaveGame) FICSavePreview Preview;
};
