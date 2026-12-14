// 이전 버전 저장 파일의 자료 구조를 읽기 위한 호환용 정의입니다.
// 옛 저장을 불러온 뒤 현행 구조로 바꾸려면 당시 필드의 이름과 형식이 필요합니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Inventory/Types/ICPlayerItemTypes.h"
#include "Life/Survival/ICPlayerSurvival.h"
#include "ICLegacyPlayerSaveGame.generated.h"

UCLASS()
class ISEKAICLASS_API UICLegacyPlayerSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 Version=8;

    UPROPERTY(SaveGame) float HP=60.f;
    UPROPERTY(SaveGame) float SP=70.f;
    UPROPERTY(SaveGame) int32 Strength=1;
    UPROPERTY(SaveGame) FString PlayerName;
    UPROPERTY(SaveGame) int32 Preset=0;
    UPROPERTY(SaveGame) int32 Job=0;
    UPROPERTY(SaveGame) FName FirstSkill;
    UPROPERTY(SaveGame) FPlayerContainer Bag;
    UPROPERTY(SaveGame) TArray<FPlayerItemInstance> QuestItems;
    UPROPERTY(SaveGame) TArray<FPlayerItemInstance> Equipment;
    UPROPERTY(SaveGame) TArray<FName> QuickSlots;
    UPROPERTY(SaveGame) TMap<FName,FPlayerContainer> Storage;
    UPROPERTY(SaveGame) FVector Position;
    UPROPERTY(SaveGame) FRotator Rotation;
    UPROPERTY(SaveGame) FPlayerSurvivalState Survival;
    UPROPERTY(SaveGame) int32 GameMinute=480;
    UPROPERTY(SaveGame) float PlaySeconds=0.f;
    UPROPERTY(SaveGame) FPlayerMainStats MainStats;
    UPROPERTY(SaveGame) int32 Gold=0;
};


UCLASS(NotBlueprintable)
class ISEKAICLASS_API UPlayerPrototypeSave : public UICLegacyPlayerSaveGame
{
    GENERATED_BODY()
};
