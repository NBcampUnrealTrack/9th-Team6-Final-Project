// 몬스터만 따로 플레이해 보는 시험 맵에서 사용할 게임 모드입니다.
// 전투를 확인할 플레이어와 몬스터의 기본 구성을 빠르게 준비합니다.

#include "Debug/ICMonsterTestGameMode.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

AICMonsterTestGameMode::AICMonsterTestGameMode()
{
    static ConstructorHelpers::FClassFinder<APawn> Pawn(TEXT("/Game/IsekaiClass/Player/Blueprints/BP_ICPlayerCharacter"));
    static ConstructorHelpers::FClassFinder<APlayerController> Controller(TEXT("/Game/IsekaiClass/Core/GameFramework/BP_ICPlayerController"));
    if (Pawn.Succeeded()) DefaultPawnClass = Pawn.Class;
    if (Controller.Succeeded()) PlayerControllerClass = Controller.Class;
}
