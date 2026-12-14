#pragma once
#include "CoreMinimal.h"

// 쿠커와 개발용 패키지 검사에서 같은 목록을 사용합니다. 경로로 읽는 에셋은 여기에 추가하세요.
namespace ICContent
{
inline constexpr const TCHAR* RuntimePackages[] =
{
    TEXT("/Game/IsekaiClass/Audio/SampleAudio/Strategy_Game_Sound_Pack/cues/Strategy_Game/Holy_Resurrection-001_Cue"),
    TEXT("/Game/IsekaiClass/Audio/SampleAudio/Strategy_Game_Sound_Pack/wav/Strategy_Game/Axe_Hit_Tree-002"),
    TEXT("/Game/IsekaiClass/Audio/SampleAudio/Strategy_Game_Sound_Pack/wav/Strategy_Game/Leaf_Break_Rip-002"),
    TEXT("/Game/IsekaiClass/Audio/SampleAudio/Strategy_Game_Sound_Pack/wav/Strategy_Game/Ore_Harvest-002"),
    TEXT("/Game/IsekaiClass/Audio/Settings/SM_UserSettings"),
    TEXT("/Game/IsekaiClass/Combat/Effects/M_AttackGlow"),
    TEXT("/Game/IsekaiClass/Enemy/Materials/M_AttackTelegraph"),
    TEXT("/Game/IsekaiClass/Enemy/Materials/M_AttackTelegraphCone"),
    TEXT("/Game/IsekaiClass/Enemy/Materials/M_AttackTelegraphRect"),
    TEXT("/Game/IsekaiClass/Input/Contexts/IMC_Gamepad"),
    TEXT("/Game/IsekaiClass/Life/Fishing/Blueprints/FishingPole/BP_IC_FishingLine"),
    TEXT("/Game/IsekaiClass/Life/Home/Blueprints/BP_IC_PlayerStorage"),
    TEXT("/Game/IsekaiClass/NPC/Blueprints/Interaction/BP_IC_NPCBed"),
    TEXT("/Game/IsekaiClass/UI/SampleUI/FantasyIconPack/Textures/Coin"),
    TEXT("/Game/IsekaiClass/UI/SampleUI/FantasyIconPack/Textures/Light_Leather_Bag"),
    TEXT("/Game/IsekaiClass/UI/SampleUI/FantasyIconPack/Textures/Treasure_Chest"),
    TEXT("/Game/IsekaiClass/UI/SampleUI/FirefightUI/Blueprints/UserInterface/BP_Firefight_HUD"),
    TEXT("/Game/IsekaiClass/UI/SampleUI/MorpheusGUI/textures/Icons/64/t_Scroll_64"),
    TEXT("/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle2"),
    TEXT("/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2"),
    TEXT("/Game/IsekaiClass/World/SampleLevel/Fantastic_Dungeon_Pack/meshes/props/small_deco/SM_PROP_book_dungeon_06"),
    // Bosstest2 런타임 모듈의 전투 및 AI 자산입니다.
    TEXT("/Game/BossTest/AI/BB_SemiBoss"),
    TEXT("/Game/BossTest/AI/BT_FinalBoss"),
    TEXT("/Game/BossTest/AI/BT_SemiBoss"),
    TEXT("/Game/BossTest/Animation/SM_SevarogDroppedHammer"),
    TEXT("/Game/BossTest/Combat/DA_FinalBossPhases"),
    TEXT("/Game/BossTest/Combat/DA_SemiBossPatterns"),
    TEXT("/Game/BossTest/Combat/M_BossPhaseOverlay"),
    TEXT("/Game/BossTest/Combat/P_BossResurrectionSmoke"),
};
}
