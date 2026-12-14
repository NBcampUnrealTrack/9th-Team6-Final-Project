// 보스 모션과 전투를 검토하는 시험 맵의 시작 설정입니다.
// 테스트에 사용할 캐릭터와 HUD 등 필요한 타입을 정합니다.

#include "BossTestGameMode.h"
#include "BossTestPlayerCharacter.h"
#include "BossTestHUD.h"
#include "MonsterCombatDisplayComponent.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "NavigationData.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "UObject/ConstructorHelpers.h"

ABossTestGameMode::ABossTestGameMode()
{
    DefaultPawnClass = ABossTestPlayerCharacter::StaticClass();
    HUDClass=ABossTestHUD::StaticClass();
    static ConstructorHelpers::FClassFinder<APawn> TemplatePlayer(TEXT("/Game/BossTest/Player/BP_BossTestTemplatePlayer"));
    if (TemplatePlayer.Succeeded()) DefaultPawnClass = TemplatePlayer.Class;
}

void ABossTestGameMode::StartPlay()
{
    Super::StartPlay();
    // The test arenas are always loaded; register their bounds before building runtime paths.
    if (UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
    {
        for (TActorIterator<ANavMeshBoundsVolume> It(GetWorld()); It; ++It)
        {
            Navigation->OnNavigationBoundsUpdated(*It);
        }
        // A newly assembled arena may have bounds but no serialized Recast actor yet.
        // Build() alone has nothing to generate in that case.
        ANavigationData* NavData=Navigation->GetDefaultNavDataInstance(FNavigationSystem::Create);
        UE_LOG(LogTemp,Display,TEXT("Boss test navigation data: %s"),*GetNameSafe(NavData));
        Navigation->Build();
    }
    for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
    {
        ACharacter* Character = *It;
        if (!Character->ActorHasTag(TEXT("ResearchBossPlacement")) ||
            Character->FindComponentByClass<UMonsterCombatDisplayComponent>()) continue;

        UMonsterCombatDisplayComponent* Display = NewObject<UMonsterCombatDisplayComponent>(Character);
        Character->AddInstanceComponent(Display);
        Display->RegisterComponent();
    }
}


