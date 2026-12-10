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
