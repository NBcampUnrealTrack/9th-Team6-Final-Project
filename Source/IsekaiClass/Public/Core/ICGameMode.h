// 게임이 시작될 때 적용할 서버 쪽 게임 규칙과 기본 타입을 정합니다.
// 플레이어와 컨트롤러를 준비하고 현재 맵에서 플레이가 시작되는 흐름에 연결됩니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ICGameMode.generated.h"

UCLASS(Blueprintable)
class ISEKAICLASS_API AICGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AICGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="IC|Main Menu")
    TSoftObjectPtr<UWorld> MainMenuMap;

    UFUNCTION(BlueprintPure, Category="IC|Main Menu")
    bool IsMainMenuLevel() const;
};
