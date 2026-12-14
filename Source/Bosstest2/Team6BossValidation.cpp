// 보스 설정과 테스트 배치에 필요한 연결을 에디터에서 검사합니다.
// 패턴이나 에셋 참조가 있을 것으로 기대하는 항목을 확인하는 검증 도구입니다.

#include "Team6BossValidation.h"
#include "Character/Base/ICCharacterBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "Data/Rows/Combat/ICMonsterRows.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Settings/ICSettingsRows.h"
#include "Core/Controller/ICPlayerController.h"
#include "Save/ICSaveSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ATeam6BossValidationGameMode::ATeam6BossValidationGameMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bTickEvenWhenPaused=true;
    PrimaryActorTick.TickInterval=.1f;
    static ConstructorHelpers::FClassFinder<APawn> Pawn(TEXT("/Game/IsekaiClass/Player/Blueprints/BP_ICPlayerCharacter"));
    static ConstructorHelpers::FClassFinder<APlayerController> Controller(TEXT("/Game/IsekaiClass/Core/GameFramework/BP_ICPlayerController"));
    if(Pawn.Succeeded()) DefaultPawnClass=Pawn.Class;
    if(Controller.Succeeded()) PlayerControllerClass=Controller.Class;
}
AActor* ATeam6BossValidationGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    for(TActorIterator<APlayerStart> It(GetWorld());It;++It)
        if(It->ActorHasTag(TEXT("Team6.BossValidation.Start"))) return *It;
    return Super::ChoosePlayerStart_Implementation(Player);
}
void ATeam6BossValidationGameMode::StartPlay()
{
    if(auto* GI=GetGameInstance())
    if(auto* Saves=GI->GetSubsystem<UICSaveSubsystem>())
    {
        // Configure before actor BeginPlay can request an initial/autosave.
        Saves->ConfigureServices(GI->GetSubsystem<UICWorldStateSubsystem>(),GI->GetSubsystem<UICTimeSubsystem>(),
            TEXT("IC_Test_Boss_")+FGuid::NewGuid().ToString(EGuidFormats::Digits));
        Saves->SetAutoSaveSuspended(true);
    }
    Super::StartPlay();
}

void ATeam6BossValidationGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!bWaitingForTestPlayer) return;
    TestStartupElapsed+=DeltaSeconds;
    auto* PC=Cast<AICPlayerController>(UGameplayStatics::GetPlayerController(this,0));
    APawn* Pawn=PC?PC->GetPawn():nullptr;
    if(!Pawn || !Pawn->HasActorBegunPlay() || !UTeam6BossValidation::RestoreTestPlayer(Pawn))
    {
        if(TestStartupElapsed>30.f)
        { bWaitingForTestPlayer=false;SetActorTickEnabled(false);UE_LOG(LogTemp,Error,TEXT("Boss test player initialization timed out")); }
        return;
    }
    PC->SetMenu(FString());
    if(auto* Flow=GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>()) Flow->CompleteNewGame();
    UGameplayStatics::SetGamePaused(this,false);
    if(auto* Saves=PC->GetSaves()) Saves->SetAutoSaveSuspended(true);
    for(TActorIterator<APlayerStart> It(GetWorld());It;++It)
    {
        if(!It->ActorHasTag(TEXT("Team6.BossEntrance"))) continue;
        if(Pawn->TeleportTo(It->GetActorLocation(),It->GetActorRotation(),false,false))
        {
            if(auto* C=Cast<ACharacter>(Pawn)) C->GetCharacterMovement()->StopMovementImmediately();
            PC->SetControlRotation(It->GetActorRotation());
        }
        break;
    }
    bWaitingForTestPlayer=false;SetActorTickEnabled(false);
    UE_LOG(LogTemp,Display,TEXT("Boss test Team6 player ready; isolated save prefix active"));
}

bool UTeam6BossValidation::EnsureBossDefinition()
{
#if WITH_EDITOR
    auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_Monster.DT_IC_Monster"));
    if(!Table || Table->GetRowStruct()!=FICMonsterRow::StaticStruct()) return false;
    FICMonsterRow Row;Row.ID=TEXT("MON_BOSS_SEVAROG_001");Row.NameKey=TEXT("MON_BOSS_SEVAROG_001.NAME");Row.RegionID=TEXT("R01");Row.Kind=EICMonsterKind::FinalBoss;
    Row.CombatStats.MaxHP=1800;Row.CombatStats.PhysicalAttack=32;Row.CombatStats.MagicAttack=32;
    Row.CombatStats.Defense=0;Row.CombatStats.MoveSpeedCmPerSecond=310;Row.CombatStats.AttackSpeedMultiplier=1;Row.CombatStats.CriticalMultiplier=1.5;
    Row.DetectionRangeCm=6500;Row.ChaseLimitCm=7200; // 피격 거리 판정은 ChaseLimit/Detection 값으로 대체됨
    Row.AttackRangeCm=1800;Row.bImmuneToOrdinaryHitStagger=true;Row.RespawnPlaySeconds=86400;Row.RespawnGameMinutes=86400;
    Row.PawnClass=TSoftClassPtr<APawn>(FSoftObjectPath(TEXT("/Game/Team6BossArena/Combat/BP_ArenaCombatSevarog.BP_ArenaCombatSevarog_C")));
    Row.Mesh=FSoftObjectPath(TEXT("/Game/ParagonSevarog/Characters/Heroes/Sevarog/Meshes/Sevarog.Sevarog"));
    Row.AnimationClass=TSoftClassPtr<UAnimInstance>(FSoftObjectPath(TEXT("/Game/BossTest/Animation/ABP_ResearchSevarog.ABP_ResearchSevarog_C")));
    Row.IdleAnimation=FSoftObjectPath(TEXT("/Game/ParagonSevarog/Characters/Heroes/Sevarog/Animations/Idle.Idle"));
    Row.MoveAnimation=FSoftObjectPath(TEXT("/Game/ParagonSevarog/Characters/Heroes/Sevarog/Animations/Jog_Fwd.Jog_Fwd"));
    Row.DeathAnimation=FSoftObjectPath(TEXT("/Game/ParagonSevarog/Characters/Heroes/Sevarog/Animations/Death_front.Death_front"));
    Table->Modify();Table->AddRow(Row.ID,Row);Table->MarkPackageDirty();return true;
#else
    return false;
#endif
}
float UTeam6BossValidation::ReadGASHealth(AActor* Actor)
{
    auto* C=Cast<AICCharacterBase>(Actor);return C && C->GetICAbilitySystem() ? C->GetICAbilitySystem()->Capture().HP : -1.f;
}
bool UTeam6BossValidation::IsGASAlive(AActor* Actor)
{
    auto* C=Cast<AICCharacterBase>(Actor);return C && C->GetICAbilitySystem() && C->GetICAbilitySystem()->IsAlive();
}
bool UTeam6BossValidation::ApplyGASDamage(AActor* Target,float Amount,AActor* Source)
{
    auto* T=Cast<AICCharacterBase>(Target);auto* S=Cast<AICCharacterBase>(Source);
    if(!T || !T->GetICAbilitySystem()) return false;
    FICAttackCapture Attack;Attack.Magnitude=Amount;
    return T->GetICAbilitySystem()->ApplyDamage(Attack,S ? S->GetICAbilitySystem() : nullptr,false,false,false,false);
}
bool UTeam6BossValidation::RequestPlayerAttack(AActor* Player,AActor* Target)
{
    auto* P=Cast<AICCharacterBase>(Player);auto* T=Cast<AICCharacterBase>(Target);
    return P && P->GetICAbilitySystem() && T && P->GetICAbilitySystem()->RequestAction(TEXT("Attack"),NAME_None,T).bSuccess;
}
bool UTeam6BossValidation::RestoreTestPlayer(AActor* Player)
{
    auto* P=Cast<AICCharacterBase>(Player);if(!P) return false;
    auto* GI=P->GetGameInstance();if(!GI) return false;
    if(auto* Saves=GI->GetSubsystem<UICSaveSubsystem>()) Saves->SetAutoSaveSuspended(true);
    if(!P->GetICAbilitySystem()) P->EnableCombat(true,true);
    auto* ASC=P->GetICAbilitySystem();
    if(!ASC->IsAlive() || ASC->GetEquippedWeaponFamily()==EICWeaponFamily::None)
    {
        auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult Lookup;
        const auto* Rules=Definitions ? Definitions->Find<FICNewGameRow>(TEXT("CFG_NEWGAME_001"),Lookup) : nullptr;
        auto* WorldState=GI->GetSubsystem<UICWorldStateSubsystem>();
        auto* Inventory=P->FindComponentByClass<UICInventoryComponent>();
        if(!Rules || !WorldState || !Inventory || Rules->StartingWeapons.IsEmpty() || Rules->StartingSkills.IsEmpty()) return false;
        auto* Staging=NewObject<UICInventoryComponent>(P);Staging->BeginStaging(Definitions,0);
        if(!Staging->AddItem(Rules->StartingWeapons[0],1,false) || !Staging->Equip(0)) return false;
        auto Initial=WorldState->ExportState();Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("Boss GAS");Initial.Preset=0;Initial.Job=0;
        Initial.FirstSkill=Rules->StartingSkills[0];Initial.PlayerPosition=P->GetActorLocation();Initial.PlayerRotation=P->GetActorRotation();
        Initial.Inventory=Staging->GetSnapshot();Initial.Inventory.bWeaponSheathed=false;Initial.Inventory.QuickSlots=Rules->StartingQuickSlots;
        FICCharacterState State;State.CharacterId=UICWorldStateSubsystem::PlayerId();State.Kind=EICCharacterKind::Player;
        State.MaxHP=State.HP=Rules->InitialMaxHP;State.MaxMP=State.MP=Rules->InitialMaxMP;State.MaxSP=State.SP=Rules->InitialMaxSP;
        State.MainStats.STR=Rules->InitialStats.STR;State.MainStats.DEX=Rules->InitialStats.DEX;State.MainStats.INT=Rules->InitialStats.INT;
        State.MainStats.CON=Rules->InitialStats.CON;State.MainStats.CHA=Rules->InitialStats.CHA;State.MainStats.LUK=Rules->InitialStats.LUK;
        State.UnlockedSkillIDs.Add(Initial.FirstSkill);Initial.Characters.Add(State.CharacterId,State);
        if(!WorldState->RestoreState(Initial)) return false;
        Inventory->BindWorldState(WorldState);P->InitializeState(State.CharacterId);
        if(auto* PC=Cast<AICPlayerController>(P->GetController())) PC->RestoreFromWorldState_Implementation(Initial);
    }
    ASC->SetVitals(ASC->Capture().MaxHP,ASC->Capture().MaxMP,100);
    if(auto* Clock=GI->GetSubsystem<UICTimeSubsystem>()) { Clock->SetRunning(true);Clock->SetMenuPaused(false); }
    return ASC->IsAlive();
}
bool UTeam6BossValidation::IsBossDefeatRecorded(AActor* Boss)
{
    auto* E=Cast<AICEnemyBase>(Boss);
    auto* State=E && E->GetGameInstance() ? E->GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    return State && State->ExportState().DefeatedBosses.Contains(E->GetMonsterDefinition().ID);
}
