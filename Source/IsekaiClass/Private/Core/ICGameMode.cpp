// 게임이 시작될 때 적용할 서버 쪽 게임 규칙과 기본 타입을 정합니다.
// 플레이어와 컨트롤러를 준비하고 현재 맵에서 플레이가 시작되는 흐름에 연결됩니다.

#include "Core/ICGameMode.h"
#include "Debug/ICLog.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/ICGameState.h"
#include "Core/ICPlayerState.h"
#include "Engine/World.h"
#include "Core/Flow/ICGameFlowSubsystem.h"

AICGameMode::AICGameMode()
{
    IC_TRACE_FUNCTION();
    DefaultPawnClass=AICPlayerCharacter::StaticClass();
    PlayerControllerClass=AICPlayerController::StaticClass();
    GameStateClass=AICGameState::StaticClass();
    PlayerStateClass=AICPlayerState::StaticClass();
    MainMenuMap=GetDefault<UICGameFlowSettings>()->TitleMap;
    UE_LOG(LogICCore, VeryVerbose, TEXT("[GameMode.Defaults] Class=%s Pawn=%s Controller=%s GameState=%s PlayerState=%s"),*GetNameSafe(GetClass()),*GetNameSafe(DefaultPawnClass.Get()),*GetNameSafe(PlayerControllerClass.Get()),*GetNameSafe(GameStateClass.Get()),*GetNameSafe(PlayerStateClass.Get()));
}

void AICGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    IC_TRACE_FUNCTION();
    Super::InitGame(MapName, Options, ErrorMessage);
    if (IsMainMenuLevel()) DefaultPawnClass = nullptr;
    UE_LOG(LogICCore, Log, TEXT("[GameMode.Level] Map=%s MainMenu=%d Pawn=%s Controller=%s"),
        *MapName, IsMainMenuLevel(), *GetNameSafe(DefaultPawnClass.Get()), *GetNameSafe(PlayerControllerClass.Get()));
}

bool AICGameMode::IsMainMenuLevel() const
{
    IC_TRACE_FUNCTION();
    const UWorld* World = GetWorld();
    return World && !MainMenuMap.IsNull()
        && UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) == MainMenuMap.GetLongPackageName();
}

void AICGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
    IC_TRACE_FUNCTION();

    if (IsMainMenuLevel()) return;
    Super::HandleStartingNewPlayer_Implementation(NewPlayer);
}
