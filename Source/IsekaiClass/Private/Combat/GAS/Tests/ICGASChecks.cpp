// Unreal 전투 시스템의 스탯·스킬·행동이 함께 작동하는지 검사합니다.
// 실제 전투 컴포넌트와 입력을 준비한 뒤 상태 전이와 계산 결과를 비교합니다.

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Character/Animation/ICCharacterAnimationProfile.h"
#include "Character/Animation/ICCharacterAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Save/ICSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "NPC/Character/ICNPCBase.h"
#include "AI/ICAIController.h"
#include "World/Anchors/ICWorldAnchor.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "Inventory/Use/ICItemUseService.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/Attributes/ICAttributeSets.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "Combat/GAS/Abilities/ICGameplayAbility.h"
#include "Combat/GAS/Effects/ICGameplayEffects.h"
#include "Combat/GAS/Cues/ICCombatCueNotify.h"
#include "Combat/Actors/ICProjectile.h"
#include "Combat/Actors/ICWeaponActor.h"
#include "Combat/Actors/ICAttackEffect.h"
#include "NiagaraComponent.h"
#include "Camera/CameraComponent.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "EngineUtils.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Combat/GAS/Simulation/ICCombatSimulation.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Debug/ICLog.h"
#include "Core/Controller/ICPlayerController.h"
namespace
{
struct FGASFixture
{
    UGameInstance* GI;
    UWorld* World;
    UICDefinitionCatalog* Catalog;
    UICDefinitionSubsystem* Definitions;
    UICWorldStateSubsystem* State;
    UICTimeSubsystem* Time;
    AICPlayerCharacter* Player;
    UICAbilitySystemComponent* ASC;
    UDataTable* Skills;
    UDataTable* Status;
    FName SkillID=TEXT("SKL_GAS_998");
    template<class T> UDataTable* Table(EICDefinitionType Type,const TArray<T>& Rows)
    {
        IC_TRACE_FUNCTION();auto* Data=NewObject<UDataTable>();Data->RowStruct=T::StaticStruct();for(const auto& Row:Rows)Data->AddRow(Row.ID,Row);
        FICDefinitionBinding B;B.Type=Type;B.RowStruct=T::StaticStruct();B.Table=Data;Catalog->Tables.Add(B);return Data;
    }
    FGASFixture()
    {
        IC_TRACE_FUNCTION();GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();World=GI->GetWorld();Catalog=NewObject<UICDefinitionCatalog>(GI);
        Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();State=GI->GetSubsystem<UICWorldStateSubsystem>();Time=GI->GetSubsystem<UICTimeSubsystem>();
        Table<FICQuestRow>(EICDefinitionType::Quest,{});
        FICStatSettingsRow Stats;Stats.ID=TEXT("CFG_STAT_001");Table<FICStatSettingsRow>(EICDefinitionType::Settings,{Stats});
        FICCombatSettingsRow Combat;Combat.ID=TEXT("CFG_COMBAT_001");Table<FICCombatSettingsRow>(EICDefinitionType::Settings,{Combat});
        FICNewGameRow NewGame;NewGame.ID=TEXT("CFG_NEWGAME_001");NewGame.InitialMaxHP=100;NewGame.InitialMaxMP=100;NewGame.InitialMaxSP=100;Table<FICNewGameRow>(EICDefinitionType::Settings,{NewGame});
        FICClassRow Class;Class.ID=TEXT("CLS_GAS_998");Class.CharacterClass=EICCharacterClass::Warrior;Table<FICClassRow>(EICDefinitionType::Class,{Class});
        FICSkillEffectRow Effect;Effect.ID=TEXT("SFX_GAS_998");Effect.Kind=EICSkillEffectKind::Heal;Effect.Magnitude.FlatAmount=10;Effect.bCanCritical=false;Table<FICSkillEffectRow>(EICDefinitionType::SkillEffect,{Effect});
        FICSkillRow Skill;Skill.ID=SkillID;Skill.ClassID=Class.ID;Skill.bInitiallyUnlocked=true;Skill.bRequiresEquippedWeapon=false;Skill.TargetRules.Target=EICCombatTarget::Self;Skill.TargetRules.bAllowCaster=true;Skill.TargetRules.bRequireLineOfSight=false;
        Skill.MPCost=10;Skill.CastPlaySeconds=.1;Skill.RecoveryPlaySeconds=.5;Skill.CooldownPlaySeconds=5;Skill.FirstEffectEvent=EICFirstEffectEvent::FirstRecovery;
        FICSkillHitDefinition Hit;Hit.EffectID=Effect.ID;Hit.StartOffsetPlaySeconds=.1;Hit.RepeatCount=2;Hit.RepeatIntervalPlaySeconds=.1;Skill.Hits={Hit};Skills=Table<FICSkillRow>(EICDefinitionType::Skill,{Skill});
        FICStatusEffectRow Shield;Shield.ID=TEXT("STE_GAS_998");Shield.Kind=EICStatusKind::Shield;Shield.DurationPlaySeconds=30;Shield.InitialShieldMagnitude.FlatAmount=20;
        FICStatusEffectRow Poison;Poison.ID=TEXT("STE_GAS_997");Poison.Kind=EICStatusKind::DamageOverTime;Poison.DurationPlaySeconds=3;Poison.TickIntervalPlaySeconds=1;Poison.PeriodicMagnitude.FlatAmount=10;Poison.bPeriodicCanCritical=false;Poison.bPeriodicCanBeAutoDodged=false;
        Status=Table<FICStatusEffectRow>(EICDefinitionType::StatusEffect,{Shield,Poison});Definitions->ConfigureCatalog(Catalog);
        World->InitializeActorsForPlay(FURL(),false);
        Player=World->SpawnActor<AICPlayerCharacter>();Player->EnableCombat(true,true);ASC=Player->GetICAbilitySystem();
        auto* Inventory=Player->Inventory.Get();auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(Definitions,0);FICWorldState S;S.bPlayerCreated=true;S.PlayerName=TEXT("GAS 검증");S.FirstSkill=SkillID;S.Inventory=Staging->GetSnapshot();
        FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;P.UnlockedSkillIDs.Add(SkillID);S.Characters.Add(P.CharacterId,P);State->RestoreState(S);Player->InitializeState(P.CharacterId);Inventory->BindWorldState(State);
        Time->SetRunning(true);Time->SetMenuPaused(false);
    }
    ~FGASFixture() { IC_TRACE_FUNCTION();Player->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false); }
    void Step(double Seconds) { IC_TRACE_FUNCTION();Time->AdvanceClock(Seconds,false);ASC->TickComponent(Seconds,LEVELTICK_All,nullptr); }
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASCommitCheck,"IC.GAS.FirstEffectCommit",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASCommitCheck::RunTest(const FString& Parameters)
{
    IC_TRACE_FUNCTION();FGASFixture F;const auto Before=F.ASC->Capture();auto A=F.ASC->RequestAction(TEXT("Skill"),F.SkillID,F.Player);
    if(!TestTrue(TEXT("Real GAS ability activates"),A.bSuccess)){AddError(A.Reason);return false;}
    TestEqual(TEXT("Preparation costs no MP"),F.ASC->Capture().MP,Before.MP);F.ASC->CancelAction();TestEqual(TEXT("Pre-effect cancel costs no MP"),F.ASC->Capture().MP,Before.MP);
    TestFalse(TEXT("Retry delay blocks immediate recast"),F.ASC->RequestAction(TEXT("Skill"),F.SkillID,F.Player).bSuccess);F.Step(1.1);
    A=F.ASC->RequestAction(TEXT("Skill"),F.SkillID,F.Player);TestTrue(TEXT("Retry ready"),A.bSuccess);
    TestTrue(TEXT("First hit commits"),F.ASC->NotifyCombatEvent(A.ActionID,TEXT("AN_HitStart"),0));TestEqual(TEXT("MP paid once"),F.ASC->Capture().MP,90.f);TestEqual(TEXT("First recovery applies once"),F.ASC->Capture().HP,70.f);
    TestFalse(TEXT("Duplicate notify rejected"),F.ASC->NotifyCombatEvent(A.ActionID,TEXT("AN_HitStart"),0));TestTrue(TEXT("Next repeat hits"),F.ASC->NotifyCombatEvent(A.ActionID,TEXT("AN_HitStart"),1));TestEqual(TEXT("Repeat does not charge again"),F.ASC->Capture().MP,90.f);TestEqual(TEXT("Two distinct recoveries"),F.ASC->Capture().HP,80.f);
    F.ASC->CancelAction();TestFalse(TEXT("Old action notify rejected"),F.ASC->NotifyCombatEvent(A.ActionID,TEXT("AN_HitStart"),2));TestFalse(TEXT("Full cooldown persists after committed cancellation"),F.ASC->RequestAction(TEXT("Skill"),F.SkillID,F.Player).bSuccess);TestTrue(TEXT("Cooldown is captured by definition ID"),F.ASC->Capture().Combat.SkillReadyAtPlaySecond.FindRef(F.SkillID)>F.Time->GetClock().PlaySecond);
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASSkillMovementCheck,"IC.GAS.SkillMovementDurationCollisionCancel",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASSkillMovementCheck::RunTest(const FString&)
{
    FGASFixture F;F.Player->SetActorLocation(FVector(0,0,100));F.Player->SetActorRotation(FRotator::ZeroRotator);
    FICSkillEffectRow Movement;Movement.Kind=EICSkillEffectKind::Movement;Movement.MovementDistanceCm=600;Movement.MovementPlaySeconds=.3;
    TestTrue(TEXT("Movement is scheduled"),F.ASC->ExecuteEffect(Movement,F.ASC));
    TestEqual(TEXT("No instant teleport"),F.Player->GetActorLocation().X,0.);
    F.Step(.15);TestTrue(TEXT("Half duration reaches half distance"),FMath::IsNearlyEqual(F.Player->GetActorLocation().X,300.,1.));
    F.ASC->CancelAction();const double CancelX=F.Player->GetActorLocation().X;F.Step(.3);
    TestEqual(TEXT("Cancellation stops remaining displacement"),F.Player->GetActorLocation().X,CancelX);
    auto* Obstacle=F.World->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Obstacle);
    Obstacle->SetRootComponent(Box);Box->SetBoxExtent(FVector(20,200,200));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Obstacle->SetActorLocation(FVector(500,0,100));
    TestTrue(TEXT("Second movement begins"),F.ASC->ExecuteEffect(Movement,F.ASC));F.Step(.3);
    TestTrue(TEXT("Collision prevents crossing the wall"),F.Player->GetActorLocation().X<480.);
    const double WallX=F.Player->GetActorLocation().X;F.Step(.3);TestEqual(TEXT("No travel remains after wall impact"),F.Player->GetActorLocation().X,WallX);
    Movement.MovementPlaySeconds=0;TestFalse(TEXT("Zero-duration movement is rejected"),F.ASC->ExecuteEffect(Movement,F.ASC));
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASDataTimingCheck,"IC.GAS.DataTableCastTimingAndFinalRepeat",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASDataTimingCheck::RunTest(const FString&)
{
    FGASFixture F;
    auto* Skill=F.Skills->FindRow<FICSkillRow>(F.SkillID,TEXT("DT timing test"));
    Skill->bUseDataTableTiming=true;Skill->CastPlaySeconds=.9;Skill->FirstEffectOffsetPlaySeconds=.9;
    Skill->FirstEffectEvent=EICFirstEffectEvent::EffectCommit;Skill->RecoveryPlaySeconds=.05;
    Skill->Hits[0].StartOffsetPlaySeconds=.9;Skill->Hits[0].RepeatCount=3;Skill->Hits[0].RepeatIntervalPlaySeconds=.2;
    auto Vitals=F.ASC->Capture();Vitals.HP=40;F.ASC->Restore(Vitals);
    const auto Action=F.ASC->RequestAction(TEXT("Skill"),F.SkillID,F.Player);
    if(!TestTrue(TEXT("Timed skill starts"),Action.bSuccess))return false;
    TestFalse(TEXT("Early montage hit cannot bypass DT cast time"),F.ASC->NotifyCombatEvent(Action.ActionID,TEXT("AN_HitStart"),0));
    TestFalse(TEXT("Early commit cannot charge MP"),F.ASC->NotifyCombatEvent(Action.ActionID,TEXT("AN_EffectCommit"),0));
    F.Step(.89);TestEqual(TEXT("No recovery before cast time"),F.ASC->Capture().HP,40.f);TestEqual(TEXT("No early MP charge"),F.ASC->Capture().MP,100.f);
    F.Step(.02);TestEqual(TEXT("First hit releases at the DT time"),F.ASC->Capture().HP,50.f);TestEqual(TEXT("One MP charge"),F.ASC->Capture().MP,90.f);
    F.Step(.2);TestEqual(TEXT("Second timed repeat applies"),F.ASC->Capture().HP,60.f);
    TestTrue(TEXT("Action survives beyond cast plus short recovery until final repeat"),F.ASC->GetActionID().IsValid());
    F.Step(.2);TestEqual(TEXT("Third timed repeat is not cut off"),F.ASC->Capture().HP,70.f);
    TestEqual(TEXT("Repeats never pay MP again"),F.ASC->Capture().MP,90.f);
    F.Step(.1);TestFalse(TEXT("Action ends after last repeat and recovery"),F.ASC->GetActionID().IsValid());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASSkillEventCheck,"IC.GAS.SkillGameplayEventAndCooldownEffect",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASSkillEventCheck::RunTest(const FString& Parameters)
{
    FGASFixture F;
    const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TEXT("IC.Cooldown.SKL_NPC_R01_002"));
    auto* Row = F.Skills->FindRow<FICSkillRow>(F.SkillID,TEXT("GAS test"));
    if (!TestNotNull(TEXT("Fixture skill"),Row)) return false;
    Row->CooldownTag=Tag;
    const auto Action=F.ASC->RequestAction(TEXT("Skill"),F.SkillID,F.Player);
    if (!TestTrue(TEXT("Dedicated skill ability starts"),Action.bSuccess)) return false;
    FGameplayEventData Event;Event.EventTag=ICTags::HitStartEvent;Event.Instigator=F.Player;Event.EventMagnitude=0;
    UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(F.Player,ICTags::HitStartEvent,Event);
    TestEqual(TEXT("Gameplay Event reaches skill ability and commits MP"),F.ASC->Capture().MP,90.f);
    TestTrue(TEXT("Cooldown GE grants only this skill tag"),F.ASC->HasMatchingGameplayTag(Tag));
    const auto Saved=F.ASC->Capture();
    F.ASC->CancelAction();
    TestTrue(TEXT("Committed cooldown restores"),F.ASC->Restore(Saved));
    TestTrue(TEXT("Restored cooldown GE grants tag"),F.ASC->HasMatchingGameplayTag(Tag));
    F.Step(5.1);
    TestFalse(TEXT("PlayClock expiry removes cooldown GE tag"),F.ASC->HasMatchingGameplayTag(Tag));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASSkillAssetCheck,"IC.GAS.SkillAssets",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASSkillAssetCheck::RunTest(const FString& Parameters)
{
    auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_Skill.DT_IC_Skill"));
    if (!TestNotNull(TEXT("Skill data table"),Table)) return false;
    TArray<FICSkillRow*> Rows;Table->GetAllRows(TEXT("GAS asset validation"),Rows);
    TestEqual(TEXT("Players and NPCs share exactly eleven skill definitions"),Rows.Num(),11);
    auto* Recruits=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Character/DT_IC_RecruitCombat"));
    if(!TestNotNull(TEXT("NPC skill ownership table"),Recruits))return false;
    for(int32 Index=1;Index<=11;++Index)
    {
        const FName SkillID(*FString::Printf(TEXT("SKL_NPC_R01_%03d"),Index));
        const FName NPCID(*FString::Printf(TEXT("NPC_R01_%03d"),Index));
        const auto* Row=Table->FindRow<FICSkillRow>(SkillID,TEXT("Shared NPC skill"));
        if(!TestNotNull(SkillID.ToString(),Row))continue;
        TestTrue(TEXT("Shared skills retain NPC ownership"),Row->OwnerType==EICSkillOwner::RecruitUnique&&Row->NPCID==NPCID);
        bool Linked=false;
        for(const auto& Pair:Recruits->GetRowMap())
            if(const auto* Recruit=reinterpret_cast<const FICRecruitCombatRow*>(Pair.Value);Recruit->NPCID==NPCID)Linked=Recruit->UniqueSkillID==SkillID;
        TestTrue(SkillID.ToString()+TEXT(" is the NPC's actual unique skill"),Linked);
    }
    auto* NewGame=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Settings/DT_IC_NewGame"));
    const auto* Rules=NewGame?NewGame->FindRow<FICNewGameRow>(TEXT("CFG_NEWGAME_001"),TEXT("Shared initial skills")):nullptr;
    if(TestNotNull(TEXT("New-game skill choices"),Rules))
        for(FName ID:Rules->StartingSkills)
            TestTrue(TEXT("New players start with an existing NPC skill"),ID.ToString().StartsWith(TEXT("SKL_NPC_"))&&Table->FindRow<FICSkillRow>(ID,TEXT("Initial skill")));
    for (const auto* Row:Rows)
    {
        const FString Label=Row->ID.ToString();
        auto* AbilityClass=Row->AbilityClass.LoadSynchronous();
        const auto* Effect=Row->CooldownEffectClass.LoadSynchronous();
        if (!TestNotNull(Label+TEXT(" ability class"),AbilityClass) || !TestNotNull(Label+TEXT(" effect"),Effect)) continue;
        const auto* Ability=Cast<UICSkillGameplayAbility>(AbilityClass->GetDefaultObject());
        if (!TestNotNull(Label+TEXT(" skill ability"),Ability)) continue;
        TestEqual(Label+TEXT(" ability ID"),Ability->SkillID,Row->ID);
        TestTrue(Label+TEXT(" cooldown tag"),Row->CooldownTag.IsValid()&&Ability->CooldownTag==Row->CooldownTag);
        TestTrue(Label+TEXT(" duration GE"),Effect->IsChildOf(UICSkillCooldownEffect::StaticClass()));
    }
    for (const TCHAR* Path:{TEXT("/Game/IsekaiClass/Combat/GAS/Cues/GC_IC_Combat_Cast.GC_IC_Combat_Cast_C"),TEXT("/Game/IsekaiClass/Combat/GAS/Cues/GC_IC_Combat_Impact.GC_IC_Combat_Impact_C")})
    {
        auto* Cue=LoadClass<UICCombatCueNotify>(nullptr,Path);
        if (TestNotNull(Path,Cue))
        {
            const auto* Defaults=Cue->GetDefaultObject<UICCombatCueNotify>();
            TestTrue(TEXT("Cue has a gameplay tag"),Defaults->GameplayCueTag.IsValid());
            TestFalse(TEXT("Cue has a default Niagara effect"),Defaults->DefaultVFX.IsNull());
            TestFalse(TEXT("Cue has a default sound"),Defaults->DefaultSound.IsNull());
        }
    }
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASResourcesCheck,"IC.GAS.ResourcesAndPause",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASResourcesCheck::RunTest(const FString& Parameters)
{
    IC_TRACE_FUNCTION();FGASFixture F;F.ASC->ChangeResource(TEXT("HP"),10000);TestEqual(TEXT("Instant GE clamps healing"),F.ASC->Capture().HP,100.f);F.ASC->ChangeResource(TEXT("MP"),-10000);TestEqual(TEXT("Instant GE clamps costs"),F.ASC->Capture().MP,0.f);
    F.ASC->AdvanceNaturalSP(9);TestEqual(TEXT("Incomplete SP interval"),F.ASC->Capture().SP,70.f);F.ASC->AdvanceNaturalSP(1);TestEqual(TEXT("Ten seconds cost one SP"),F.ASC->Capture().SP,69.f);
    auto* Pause=NewObject<UICDefinitionCatalog>(F.GI);F.Time->SetPauseRequest(Pause,TEXT("Menu"),true);const double Before=F.Time->GetClock().PlaySecond;F.Step(10);TestEqual(TEXT("Menus freeze PlayClock"),F.Time->GetClock().PlaySecond,Before);F.Time->ReleasePauseRequests(Pause);
    const auto Original=F.ASC->Capture();auto Stats=Original.MainStats;Stats.CON=100;F.ASC->SetBaseStats(Stats);TestEqual(TEXT("Max resource growth does not heal"),F.ASC->Capture().HP,Original.HP);F.ASC->SetBaseStats(Original.MainStats);TestTrue(TEXT("Current value clamps when maximum shrinks"),F.ASC->Capture().HP<=F.ASC->Capture().MaxHP);
    const auto Dodge=F.ASC->RequestAction(TEXT("Dodge"),NAME_None,nullptr);TestTrue(TEXT("Dodge starts without SP cost"),Dodge.bSuccess);TestTrue(TEXT("Dodge has invulnerability"),F.ASC->HasMatchingGameplayTag(ICTags::Invulnerable));F.ASC->CancelAction();TestFalse(TEXT("Interrupted dodge always clears invulnerability"),F.ASC->HasMatchingGameplayTag(ICTags::Invulnerable));
    F.ASC->SetGuarding(true);F.ASC->ResetExecutionForLoad();TestFalse(TEXT("Load clears transient guard"),F.ASC->HasMatchingGameplayTag(ICTags::Guarding));
    TestTrue(TEXT("Load clears unsaved dodge retry"),F.ASC->RequestAction(TEXT("Dodge"),NAME_None,nullptr).bSuccess);F.ASC->CancelAction();
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICDodgeRecoveryCheck,"IC.GAS.DodgeAnimationAndRecovery",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICDodgeRecoveryCheck::RunTest(const FString&)
{
    FGASFixture F;
    for(const FString Gender:{FString(TEXT("Male")),FString(TEXT("Female"))})
    {
        const FString Suffix=Gender==TEXT("Male")?TEXT("M"):TEXT("F");
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Player/SamplePlayer/%s/SK_Player_%s"),*Gender,*Suffix));
        auto* Profile=LoadObject<UICCharacterAnimationProfile>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Animation/Player/Main%s/DA_ANIM_PLAYER_%s"),*Gender,*Suffix));
        if(!TestNotNull(TEXT("Dodge mesh"),Mesh)||!TestNotNull(TEXT("Dodge animation profile"),Profile))return false;
        F.Player->AnimationProfile=Profile;F.Player->GetMesh()->SetSkeletalMesh(Mesh);F.Player->GetMesh()->SetAnimInstanceClass(UICCharacterAnimInstance::StaticClass());
        auto* Anim=F.Player->GetMesh()->GetAnimInstance();
        if(!TestNotNull(TEXT("Dodge anim instance"),Anim))return false;
        for(int32 Direction=0;Direction<8;++Direction)
        {
            F.ASC->ResetExecutionForLoad();F.Player->SetActorLocation({0,0,100});F.Player->SetActorRotation(FRotator::ZeroRotator);
            F.Player->MovementIntent=FRotator(0,45.f*Direction,0).Vector();
            const auto Action=F.ASC->RequestAction(TEXT("Dodge"),NAME_None,nullptr);
            if(!TestTrue(TEXT("Directional dodge starts"),Action.bSuccess))return false;
            auto* Montage=Anim->GetCurrentActiveMontage();
            if(!TestNotNull(TEXT("Directional dodge montage plays"),Montage))return false;
            auto* MontageInstance=Anim->GetActiveInstanceForMontage(Montage);
            if(!TestNotNull(TEXT("Directional dodge montage instance"),MontageInstance))return false;
            const int32 MontageInstanceID=MontageInstance->GetInstanceID();
            TestEqual(TEXT("Input selects the matching directional clip"),Montage,Profile->Unarmed.DirectionalDodges[Direction].Get());
            TestEqual(TEXT("Dodge runs the authored clip at double speed"),Anim->Montage_GetPlayRate(Montage),2.f);
            const double AuthoredDuration=Montage->GetPlayLength()/(Montage->RateScale*2.);
            const auto& Segment=Montage->SlotAnimTracks[0].AnimTrack.AnimSegments[0];
            const auto* Sequence=Cast<UAnimSequence>(Segment.GetAnimReference());
            if(!TestNotNull(TEXT("Authored dodge sequence"),Sequence))return false;
            const FVector RootEnd=Sequence->ExtractRootMotionFromRange(0,Sequence->GetPlayLength(),FAnimExtractContext()).GetTranslation();
            const double DistanceScale=FICCombatSettingsRow().PlayerDodgeDistanceScale;
            const double AuthoredDistance=RootEnd.Size2D()*DistanceScale;
            const auto Step=[&](double Seconds)
            {
                const int32 Frames=FMath::RoundToInt(Seconds/.025);
                for(int32 Frame=0;Frame<Frames;++Frame)
                {
                    F.Step(.025);F.Player->GetMesh()->TickAnimation(.025f,false);F.Player->GetMesh()->RefreshBoneTransforms();
                }
            };
            const FVector Start=F.Player->GetActorLocation();const auto SP=F.ASC->Capture().SP;
            Step(.125);const double Early=FVector::Dist2D(Start,F.Player->GetActorLocation());
            const FVector EarlyRoot=Sequence->ExtractRootMotionFromRange(0,.25*Montage->RateScale,FAnimExtractContext()).GetTranslation();
            TestTrue(TEXT("Dodge anticipation follows the scaled authored root curve at double speed"),FMath::IsNearlyEqual(Early,FVector::DotProduct(EarlyRoot,RootEnd.GetSafeNormal2D())*DistanceScale,DistanceScale));
            F.Time->SetMenuPaused(true);const FVector Paused=F.Player->GetActorLocation();F.Step(1);
            TestEqual(TEXT("Menu pause preserves the dodge position"),F.Player->GetActorLocation(),Paused);
            TestEqual(TEXT("Menu pause preserves the action"),F.ASC->GetActionID(),Action.ActionID);F.Time->SetMenuPaused(false);
            Step(.15);
            TestTrue(TEXT("Animation remains active beyond the old .25s cut"),Anim->Montage_IsPlaying(Montage));
            TestEqual(TEXT("Recovery still belongs to this dodge"),F.ASC->GetActionID(),Action.ActionID);
            const FVector RootNow=Sequence->ExtractRootMotionFromRange(0,.55*Montage->RateScale,FAnimExtractContext()).GetTranslation();
            const double Expected=FVector::DotProduct(RootNow,RootEnd.GetSafeNormal2D())*DistanceScale;
            TestTrue(TEXT("Capsule follows the scaled root distance at the matching animation time"),FMath::IsNearlyEqual(FVector::Dist2D(Start,F.Player->GetActorLocation()),Expected,DistanceScale));
            Step(AuthoredDuration-.325);
            TestFalse(TEXT("Planted recovery is vulnerable"),F.ASC->HasMatchingGameplayTag(ICTags::Invulnerable));
            TestTrue(TEXT("Planted recovery blends back into movement before the clip ends"),F.ASC->CanAcceptMovementInput());
            TestTrue(TEXT("Recovery keeps the combat movement context until the action ends"),F.ASC->HasRecentCombat());
            const auto* Blending=Anim->GetMontageInstanceForID(MontageInstanceID);
            TestTrue(TEXT("Recovery keeps a fading montage pose while movement resumes"),Blending&&Blending->GetWeight()>0.f&&Blending->GetWeight()<1.f);
            FICAttackCapture Damage;Damage.Magnitude=1;
            TestTrue(TEXT("Recovery can take damage after invulnerability"),F.ASC->ApplyDamage(Damage,nullptr,false,false,false,false));
            Step(.10);TestTrue(TEXT("Dodge applies the configured 15 percent travel extension"),FMath::IsNearlyEqual(FVector::Dist2D(Start,F.Player->GetActorLocation()),AuthoredDistance,.1));
            TestTrue(TEXT("Dodge direction preserves actor facing"),F.Player->GetActorRotation().IsNearlyZero());
            const FVector Recovery=F.Player->GetActorLocation();Step(.125);
            TestEqual(TEXT("Recovery does not add sliding"),F.Player->GetActorLocation(),Recovery);
            TestFalse(TEXT("Dodge finishes after recovery"),F.ASC->GetActionID().IsValid());
            TestFalse(TEXT("Dodge clears its movement lock"),F.ASC->HasMatchingGameplayTag(ICTags::Dodging));
            TestEqual(TEXT("Dodge has no SP cost"),F.ASC->Capture().SP,SP);
        }
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASEffectCheck,"IC.GAS.EffectCaptureAndOffline",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASEffectCheck::RunTest(const FString& Parameters)
{
    IC_TRACE_FUNCTION();FGASFixture F;F.ASC->SetVitals(60,100,70);TestTrue(TEXT("Shield applies through GAS"),F.ASC->ApplyStatus(TEXT("STE_GAS_998"),F.ASC));TestTrue(TEXT("Same shield refreshes"),F.ASC->ApplyStatus(TEXT("STE_GAS_998"),F.ASC));TestEqual(TEXT("Same shield ID is not duplicated"),F.ASC->Capture().Combat.Effects.Num(),1);
    FICAttackCapture Attack;Attack.Magnitude=10;TestTrue(TEXT("Effective shield hit accepted"),F.ASC->ApplyDamage(Attack,nullptr,false,false,false,false));TestEqual(TEXT("Shield protects HP"),F.ASC->Capture().HP,60.f);TestTrue(TEXT("Shield amount consumed"),F.ASC->Capture().Combat.Effects[0].RemainingShield<20);
    auto Captured=F.ASC->Capture();F.ASC->RemoveStatus(Captured.Combat.Effects[0].InstanceID);TestTrue(TEXT("Persistent capture restores GAS marker"),F.ASC->Restore(Captured));TestEqual(TEXT("Remaining shield survives restoration"),F.ASC->Capture().Combat.Effects[0].RemainingShield,Captured.Combat.Effects[0].RemainingShield);
    Captured.Combat.Effects[0].EffectID=TEXT("STE_MISSING");FString Reason;TestFalse(TEXT("Missing definition rejects restore before applying"),F.ASC->CanRestore(Captured,Reason));TestTrue(TEXT("Restore failure explains reason"),!Reason.IsEmpty());
    FICCharacterState NPC;NPC.CharacterId=TEXT("NPC_R08_001");NPC.Kind=EICCharacterKind::Recruitable;NPC.MaxHP=NPC.HP=300;NPC.MaxMP=NPC.MP=80;NPC.MaxSP=1;NPC.SP=0;
    FICActiveEffectState DOT;DOT.InstanceID=FGuid::NewGuid();DOT.EffectID=TEXT("STE_GAS_997");DOT.bHarmful=true;DOT.ExpiresAtPlaySecond=3;DOT.NextTickPlaySecond=1;DOT.CapturedMagnitudes.Add(TEXT("Magnitude"),10);DOT.CapturedMagnitudes.Add(TEXT("Output"),1);NPC.Combat.Effects.Add(DOT);
    auto W=F.State->ExportState();TestTrue(TEXT("Offscreen simulation needs no actor"),ICCombatSimulation::Advance(NPC,W,F.Definitions,3,480));TestEqual(TEXT("Each elapsed DOT tick executes once"),NPC.HP,270.f);TestEqual(TEXT("Expired effect is removed"),NPC.Combat.Effects.Num(),0);TestTrue(TEXT("Same timestamp is safe"),ICCombatSimulation::Advance(NPC,W,F.Definitions,3,480));TestEqual(TEXT("Repeated query cannot repeat damage"),NPC.HP,270.f);
    NPC.HP=2;NPC.Combat.Effects={DOT};NPC.LastSimPlaySecond=0;ICCombatSimulation::Advance(NPC,W,F.Definitions,3,480);TestEqual(TEXT("Scheduled recruit DOT floor is one HP"),NPC.HP,1.f);
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICMainNPCBuffCheck,"IC.GAS.MainNPCBuffs",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICMainNPCBuffCheck::RunTest(const FString& Parameters)
{
    FGASFixture F;
    const auto* Source=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_StatusEffect.DT_IC_StatusEffect"));
    if(!TestNotNull(TEXT("Saved main NPC status table"),Source))return false;
    const FName Leon=TEXT("STE_MAIN_LEON"),Violette=TEXT("STE_MAIN_VIOLETTE");
    const FName Rena=TEXT("STE_MAIN_RENA"),Jinwoo=TEXT("STE_MAIN_JINWOO");
    for(FName ID:{Leon,Violette,Rena,Jinwoo})
    {
        const auto* Rule=Source->FindRow<FICStatusEffectRow>(ID,TEXT("Main NPC buff test"));
        if(!TestNotNull(ID.ToString(),Rule))return false;
        F.Status->AddRow(ID,*Rule);
    }
    F.ASC->SetVitals(60,100,70);
    const auto Initial=F.ASC->Capture();
    const double Physical=F.ASC->Stat(EICStat::PhysicalAttack),Magic=F.ASC->Stat(EICStat::MagicAttack);
    const double Speed=F.ASC->Stat(EICStat::MoveSpeed);
    for(FName ID:{Leon,Violette,Rena,Jinwoo})
        if(!TestTrue(ID.ToString(),F.ASC->ApplyStatus(ID,F.ASC)))return false;
    TestEqual(TEXT("Physical attack doubles"),F.ASC->Stat(EICStat::PhysicalAttack),Physical*2);
    TestEqual(TEXT("Magic attack doubles"),F.ASC->Stat(EICStat::MagicAttack),Magic*2);
    TestEqual(TEXT("Movement doubles after the normal cap"),F.ASC->Stat(EICStat::MoveSpeed),Speed*2);
    TestEqual(TEXT("Maximum HP quadruples"),F.ASC->Capture().MaxHP,Initial.MaxHP*4);
    TestEqual(TEXT("Current HP retains its fraction"),F.ASC->Capture().HP,Initial.HP*4);
    F.ASC->ApplyStatus(Violette,F.ASC);
    TestEqual(TEXT("Recasting refreshes the timer and keeps the same HP"),F.ASC->Capture().HP,Initial.HP*4);
    auto World=F.State->ExportState();
    World.Characters.Add(Initial.CharacterId,F.ASC->Capture());
    const int32 OriginalGold=World.Gold;
    FICRewardRow Reward;
    Reward.Gold=25;
    TestTrue(TEXT("Gold reward can be processed"),FICRewardService::ApplyFixedReward(World,Reward,F.Definitions));
    TestEqual(TEXT("Gold reward doubles"),World.Gold,OriginalGold+50);
    TestTrue(TEXT("A refund can be processed"),FICRewardService::ApplyFixedReward(World,Reward,F.Definitions,false));
    TestEqual(TEXT("Refund is credited once"),World.Gold,OriginalGold+75);
    F.Step(20);
    TestEqual(TEXT("Maximum HP returns after expiry"),F.ASC->Capture().MaxHP,Initial.MaxHP);
    TestEqual(TEXT("Current HP returns to the same fraction"),F.ASC->Capture().HP,Initial.HP);
    TestEqual(TEXT("Movement returns after expiry"),F.ASC->Stat(EICStat::MoveSpeed),Speed);
    F.Step(90);
    TestTrue(TEXT("A stale reward snapshot remains valid"),FICRewardService::ApplyFixedReward(World,Reward,F.Definitions));
    TestEqual(TEXT("Expired bonus cannot double a later reward"),World.Gold,OriginalGold+100);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICLibrarySkillStatusesCheck,"IC.GAS.LibrarySkillStatuses",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICLibrarySkillStatusesCheck::RunTest(const FString&)
{
    FGASFixture F;
    const auto* Statuses=LoadObject<UDataTable>(nullptr,
        TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_StatusEffect"));
    const auto* Effects=LoadObject<UDataTable>(nullptr,
        TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_SkillEffect"));
    if (!TestNotNull(TEXT("Status definitions"),Statuses) || !TestNotNull(TEXT("Hit definitions"),Effects)) return false;

    const FName Frost=TEXT("STE_LIB_S03_FROST"), Chill=TEXT("STE_LIB_S03_CHILL");
    const FName Dawn=TEXT("STE_LIB_S30_DAWN"), Lightfoot=TEXT("STE_LIB_S30_LIGHTFOOT");
    for (const FName ID : {Frost,Chill,Dawn,Lightfoot})
    {
        const auto* Rule=Statuses->FindRow<FICStatusEffectRow>(ID,TEXT("Featured statuses"));
        if (!TestNotNull(ID.ToString(),Rule)) return false;
        TestFalse(TEXT("Icon assigned"),Rule->Presentation.Icon.IsNull());
        F.Status->AddRow(ID,*Rule);
    }

    auto* Enemy=F.World->SpawnActor<AICEnemyBase>(F.Player->GetActorLocation()+FVector(95,0,0),FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("Nearby enemy"),Enemy)) return false;
    Enemy->Tags.Add(TEXT("IC.Enemy"));
    Enemy->EnableCombat(false,false);
    auto* Target=Enemy->GetICAbilitySystem();
    Target->SetCombatBase(10000,0,1,1,100,350,1,0,1);
    FICCharacterState TargetState;
    TargetState.CharacterId=TEXT("SKILL_STATUS_TEST_TARGET");
    TargetState.Kind=EICCharacterKind::Background;
    TargetState.MaxHP=TargetState.HP=10000;
    if (!TestTrue(TEXT("Enemy state restored"),Target->Restore(TargetState))) return false;
    Target->SetNumericAttributeBase(UICCombatAttributeSet::GetAutoDodgeChanceAttribute(),0);
    const double InitialDefense=Target->Stat(EICStat::Defense);
    for (int32 Hit=1;Hit<=4;++Hit)
    {
        const FName ID(*FString::Printf(TEXT("SFE_LIB_S03_%02d"),Hit));
        const auto* Effect=Effects->FindRow<FICSkillEffectRow>(ID,TEXT("Four strikes"));
        if (!TestNotNull(ID.ToString(),Effect)) return false;
        TestTrue(TEXT("Apply hit to enemy"),F.ASC->ExecuteEffect(*Effect,Target));
    }
    const auto Captured=Target->Capture();
    const auto FindStatus=[](const FICCharacterState& State,FName ID)
    {
        return State.Combat.Effects.FindByPredicate([ID](const FICActiveEffectState& Effect){return Effect.EffectID==ID;});
    };
    const auto* FrostState=FindStatus(Captured,Frost);
    if (!TestNotNull(TEXT("Frost was applied"),FrostState)) return false;
    TestEqual(TEXT("Four hits are capped at three stacks"),FrostState->Stacks,3);
    TestNotNull(TEXT("Final hit applies its second debuff"),FindStatus(Captured,Chill));
    TestTrue(TEXT("Defense changes with the stacks"),Target->Stat(EICStat::Defense)<InitialDefense);

    const auto* Heal=Effects->FindRow<FICSkillEffectRow>(TEXT("SFE_LIB_S30_03"),TEXT("Final heal"));
    if (!TestNotNull(TEXT("Lantern final heal"),Heal)) return false;
    F.ASC->SetVitals(60,100,70);
    TestTrue(TEXT("Lantern heal succeeds"),F.ASC->ExecuteEffect(*Heal,F.ASC));
    const auto Ally=F.ASC->Capture();
    TestTrue(TEXT("The same hit restores HP"),Ally.HP>60.f);
    TestNotNull(TEXT("Healing received buff applies"),FindStatus(Ally,Dawn));
    TestNotNull(TEXT("Movement buff applies"),FindStatus(Ally,Lightfoot));
    F.Step(11);
    const auto Expired=F.ASC->Capture();
    TestNull(TEXT("Healing received buff expires"),FindStatus(Expired,Dawn));
    TestNull(TEXT("Movement buff expires"),FindStatus(Expired,Lightfoot));

    const auto* Templates=LoadObject<UDataTable>(nullptr,
        TEXT("/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/DT_IC_UnassignedSkill"));
    if (!TestNotNull(TEXT("Skill templates"),Templates)) return false;
    const auto* Lantern=Templates->FindRow<FICSkillRow>(TEXT("SKL_LIB_S30"),TEXT("Party heal"));
    if (!TestNotNull(TEXT("Lantern skill"),Lantern)) return false;
    FICSkillRow Equipped=*Lantern;
    Equipped.ID=F.SkillID;
    Equipped.bRequiresEquippedWeapon=false;
    Equipped.RequiredWeaponFamily=EICWeaponFamily::None;
    Equipped.Montage.Reset();
    F.Skills->AddRow(Equipped.ID,Equipped);
    TArray<FICSkillEffectRow> HitEffects;
    for (const auto& Hit : Equipped.Hits)
    {
        const auto* Effect=Effects->FindRow<FICSkillEffectRow>(Hit.EffectID,TEXT("Lantern phases"));
        if (!TestNotNull(Hit.EffectID.ToString(),Effect)) return false;
        HitEffects.Add(*Effect);
    }
    F.Table<FICSkillEffectRow>(EICDefinitionType::SkillEffect,HitEffects);
    auto* Companion=F.World->SpawnActor<AICNPCBase>(F.Player->GetActorLocation()+FVector(0,145,0),FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("Nearby party member"),Companion)) return false;
    Companion->EnableCombat(true,false);
    auto* Partner=Companion->GetICAbilitySystem();
    FICCharacterState PartnerState;
    PartnerState.CharacterId=TEXT("NPC_SKILL_TEST_PARTNER");
    PartnerState.Kind=EICCharacterKind::Recruitable;
    PartnerState.PartySlot=0;
    PartnerState.MaxHP=100;
    PartnerState.HP=50;
    if (!TestTrue(TEXT("Party member restored"),Partner->Restore(PartnerState))) return false;
    F.ASC->SetVitals(60,100,70);
    const auto Action=F.ASC->RequestAction(TEXT("Skill"),F.SkillID,nullptr);
    if (!TestTrue(TEXT("Party cast starts"),Action.bSuccess))
    {
        AddError(Action.Reason);
        return false;
    }
    F.Step(Equipped.Hits.Last().StartOffsetPlaySeconds+.02);
    const auto Recipients=Partner->Capture();
    TestTrue(TEXT("Nearby party member receives the same heal"),Recipients.HP>PartnerState.HP);
    TestNotNull(TEXT("Nearby party member receives the final status"),FindStatus(Recipients,Dawn));
    const auto Caster=F.ASC->Capture();
    TestNotNull(TEXT("Caster receives the same final status"),FindStatus(Caster,Dawn));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASItemCheck,"IC.GAS.AtomicItemStatus",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASItemCheck::RunTest(const FString& Parameters)
{
    IC_TRACE_FUNCTION();FGASFixture F;FICItemRow Food;Food.ID=TEXT("ITM_GAS_998");Food.Kind=EPlayerItemKind::Consumable;Food.UseTarget=EICItemTarget::PlayerOnly;Food.UseEffect=EICItemEffect::None;Food.StatusEffectIDs={TEXT("STE_GAS_998")};
    FICItemRow Recovery;Recovery.ID=TEXT("ITM_GAS_997");Recovery.Kind=EPlayerItemKind::Consumable;Recovery.UseEffect=EICItemEffect::Recovery;Recovery.UseTarget=EICItemTarget::LivingParty;Recovery.RestoreSP=10;
    F.Table<FICItemRow>(EICDefinitionType::Item,{Food,Recovery});F.Definitions->ConfigureCatalog(F.Catalog);
    auto* Inventory=F.Player->Inventory.Get();TestTrue(TEXT("Test item is staged into inventory"),Inventory->AddItem(Food.ID,2,false));
    const auto Prepared=UICItemUseService::Prepare(Inventory,F.Definitions,Food.ID,F.ASC->Capture());TestTrue(TEXT("Food prepares its status effect"),Prepared.bSuccess);
    TestEqual(TEXT("Preparation never consumes original item"),Inventory->CountItem(Food.ID),2);TestEqual(TEXT("Preparation never modifies live effect cache"),F.ASC->Capture().Combat.Effects.Num(),0);TestEqual(TEXT("Candidate contains one shield"),Prepared.Character.Combat.Effects.Num(),1);
    auto Candidate=F.State->ExportState();Candidate.Characters.Add(Prepared.TargetID,Prepared.Character);Candidate.Inventory=Prepared.Inventory;
    TestTrue(TEXT("Effect and item consumption commit atomically"),F.State->CommitGameplayTransaction(Candidate,FGuid::NewGuid()));TestEqual(TEXT("Exactly one item consumed"),Inventory->CountItem(Food.ID),1);TestEqual(TEXT("Committed status reaches GAS"),F.ASC->Capture().Combat.Effects.Num(),1);
    Inventory->AddItem(Recovery.ID,1,false);auto NPC=F.ASC->Capture();NPC.CharacterId=TEXT("NPC_R08_001");NPC.Kind=EICCharacterKind::Recruitable;NPC.Mode=EICCharacterMode::Companion;NPC.PartySlot=0;NPC.SP=0;NPC.MaxSP=1;NPC.Combat.Effects.Reset();
    TestFalse(TEXT("SP-only item cannot change a companion or consume the item"),UICItemUseService::Prepare(Inventory,F.Definitions,Recovery.ID,NPC).bSuccess);TestEqual(TEXT("Companion has no SP recovery consumption"),Inventory->CountItem(Recovery.ID),1);
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASBindingsCheck,"IC.GAS.FrameworkAssetBindings",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASBindingsCheck::RunTest(const FString& Parameters)
{
    IC_TRACE_FUNCTION();
    for(const TCHAR* Path:{TEXT("/Game/IsekaiClass/Player/Blueprints/BP_ICPlayerCharacter.BP_ICPlayerCharacter_C"),TEXT("/Game/IsekaiClass/Enemy/Blueprints/BP_ICEnemyBase.BP_ICEnemyBase_C")})
    {
        auto* Type=LoadClass<AICCharacterBase>(nullptr,Path);if(!TestNotNull(Path,Type))continue;auto* ASC=Type->GetDefaultObject<AICCharacterBase>()->GetICAbilitySystem();if(!TestNotNull(TEXT("Native ASC survives BP save/reload"),ASC))continue;
        TestTrue(TEXT("Action GA asset is assigned"),ASC->ActionAbilityClass&&ASC->ActionAbilityClass->GetPathName().Contains(TEXT("GA_IC_Action_C")));
        TestTrue(TEXT("HP GE asset is assigned"),ASC->HealthEffectClass&&ASC->HealthEffectClass->GetPathName().Contains(TEXT("GE_IC_Health_C")));
        TestTrue(TEXT("MP GE asset is assigned"),ASC->ManaEffectClass&&ASC->ManaEffectClass->GetPathName().Contains(TEXT("GE_IC_Mana_C")));
        TestTrue(TEXT("SP GE asset is assigned"),ASC->SPEffectClass&&ASC->SPEffectClass->GetPathName().Contains(TEXT("GE_IC_SP_C")));
        TestTrue(TEXT("Status GE asset is assigned"),ASC->StatusEffectClass&&ASC->StatusEffectClass->GetPathName().Contains(TEXT("GE_IC_Status_C")));
        if(Type->IsChildOf(AICEnemyBase::StaticClass()))TestTrue(TEXT("Enemy has authored AI BP"),Type->GetDefaultObject<AICEnemyBase>()->AIControllerClass->GetPathName().Contains(TEXT("BP_ICAIController_C")));
    }
    auto* NPC=LoadClass<AICNPCBase>(nullptr,TEXT("/Game/IsekaiClass/NPC/Blueprints/BP_ICNPCBase.BP_ICNPCBase_C"));if(TestNotNull(TEXT("NPC BP loads"),NPC))
    {TestNull(TEXT("Default non-recruit NPC has no ASC"),NPC->GetDefaultObject<AICNPCBase>()->GetICAbilitySystem());TestTrue(TEXT("NPC has authored NPC-specific AI BP"),NPC->GetDefaultObject<AICNPCBase>()->AIControllerClass->GetPathName().Contains(TEXT("BP_ICNPCAIController_C")));}
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASSpawnCheck,"IC.GAS.SpawnDeathRewardLifecycle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASSpawnCheck::RunTest(const FString& Parameters)
{
    IC_TRACE_FUNCTION();FGASFixture F;FICAnchorRow Anchor;Anchor.ID=TEXT("ANC_GAS_998");F.Table<FICAnchorRow>(EICDefinitionType::Anchor,{Anchor});
    FICMonsterRow Monster;Monster.ID=TEXT("MON_GAS_998");Monster.CombatStats.MaxHP=100;Monster.RespawnPlaySeconds=90;
    F.Table<FICMonsterRow>(EICDefinitionType::Monster,{Monster});FICSpawnSlotDefinition Slot;Slot.MonsterID=Monster.ID;Slot.OriginAnchorID=Anchor.ID;
    FICSpawnerRow Spawner;Spawner.ID=TEXT("SPN_GAS_998");Spawner.Slots={Slot};F.Table<FICSpawnerRow>(EICDefinitionType::Spawner,{Spawner});F.Definitions->ConfigureCatalog(F.Catalog);
    auto* Spawn=F.World->GetSubsystem<UICSpawnSubsystem>();if(!TestNotNull(TEXT("Game world creates spawn subsystem"),Spawn))return false;
    Spawn->OnWorldBeginPlay(*F.World);auto* A=F.World->SpawnActor<AICWorldAnchor>();A->AnchorID=Anchor.ID;TestTrue(TEXT("Definition anchor registers"),Spawn->RegisterAnchor(A));Spawn->RefreshSpawns();
    const FName Key(*(Spawner.ID.ToString()+TEXT(":0")));auto* Enemy=Cast<AICEnemyBase>(Spawn->FindCharacter(Key));if(!TestNotNull(TEXT("Loaded anchor creates enemy"),Enemy))return false;
    auto* ASC=Enemy->GetICAbilitySystem();TestFalse(TEXT("Monster has no primary attributes"),ASC->HasAttributeSetForAttribute(UICPrimaryAttributeSet::GetSTRAttribute()));TestFalse(TEXT("Monster has no SP attributes"),ASC->HasAttributeSetForAttribute(UICSurvivalAttributeSet::GetSPAttribute()));
    ASC->ChangeResource(TEXT("HP"),-25);Spawn->UnregisterAnchor(A);auto Alive=F.State->ExportState().SpawnSlots.FindChecked(Key);TestEqual(TEXT("Alive unload restores full HP"),Alive.HP,100.f);TestEqual(TEXT("Alive unload clears effects"),Alive.Combat.Effects.Num(),0);
    Spawn->RegisterAnchor(A);Spawn->RefreshSpawns();Enemy=Cast<AICEnemyBase>(Spawn->FindCharacter(Key));if(!TestNotNull(TEXT("Anchor reload creates new incarnation"),Enemy))return false;
    ASC=Enemy->GetICAbilitySystem();ASC->ChangeResource(TEXT("HP"),-1000);ASC->TickComponent(.1f,LEVELTICK_All,nullptr);auto Dead=F.State->ExportState().SpawnSlots.FindChecked(Key);
    TestTrue(TEXT("Defeat is persistent"),Dead.bDefeated);TestFalse(TEXT("Empty reward still finishes receipt"),Dead.bRewardPending);TestTrue(TEXT("Reward receipt prevents duplicate kill reward"),F.State->ExportState().CompletedTransactionIDs.Contains(Dead.IncarnationID));TestEqual(TEXT("Respawn deadline is PlayClock 90 seconds"),Dead.RespawnReadyAtPlaySecond,90.);
    Enemy->HandleZeroHP();TestEqual(TEXT("Duplicate death preserves receipt"),F.State->ExportState().SpawnSlots.FindChecked(Key).IncarnationID,Dead.IncarnationID);
    TestEqual(TEXT("Respawn also records the calendar one-hour deadline"),Dead.RespawnReadyAtGameMinute,F.Time->GetClock().GameMinute+60.);
    F.Time->JumpGameMinutes(59);Spawn->RefreshSpawns();TestTrue(TEXT("Before one game hour the slot remains defeated"),F.State->ExportState().SpawnSlots.FindChecked(Key).bDefeated);
    F.Time->JumpGameMinutes(1);Spawn->RefreshSpawns();auto* Respawned=Cast<AICEnemyBase>(Spawn->FindCharacter(Key));
    TestNotNull(TEXT("A game-hour jump respawns even while the corpse exists"),Respawned);TestTrue(TEXT("Respawn is a new actor"),Respawned!=Enemy);
    TestFalse(TEXT("Calendar respawn clears defeat"),F.State->ExportState().SpawnSlots.FindChecked(Key).bDefeated);
    TestEqual(TEXT("Sleeping needs no play-clock advance"),F.Time->GetClock().PlaySecond,0.);
    if(Respawned)
    {
        Respawned->GetICAbilitySystem()->ChangeResource(TEXT("HP"),-1000);Respawned->GetICAbilitySystem()->TickComponent(.1f,LEVELTICK_All,nullptr);
        auto Legacy=F.State->ExportState();Legacy.SpawnSlots[Key].RespawnReadyAtGameMinute=-1;TestTrue(TEXT("Old saves without a calendar deadline remain valid"),F.State->ApplyWorldProgress(Legacy));Spawn->RefreshSpawns();
        TestEqual(TEXT("Legacy cooldown migrates to one hour from current calendar"),F.State->ExportState().SpawnSlots.FindChecked(Key).RespawnReadyAtGameMinute,F.Time->GetClock().GameMinute+60.);
    }
    Spawn->UnregisterAnchor(A);A->Destroy();
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGASNPCCheck,"IC.GAS.NPCStateAndSafeRevive",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGASNPCCheck::RunTest(const FString& Parameters)
{
    IC_TRACE_FUNCTION();FGASFixture F;FICAnchorRow Anchor;Anchor.ID=TEXT("ANC_GAS_998");F.Table<FICAnchorRow>(EICDefinitionType::Anchor,{Anchor});
    FICNPCRow Recruit;Recruit.ID=TEXT("NPC_R08_001");Recruit.Type=EICNPCType::Recruitable;Recruit.InitialAnchorID=Anchor.ID;Recruit.ClassID=TEXT("CLS_GAS_998");Recruit.RecruitCombatID=TEXT("RCB_GAS_998");
    FICNPCRow Resident;Resident.ID=TEXT("NPC_R08_101");Resident.Type=EICNPCType::Resident;Resident.InitialAnchorID=Anchor.ID;
    F.Table<FICNPCRow>(EICDefinitionType::NPC,{Recruit,Resident});FICRecruitCombatRow Combat;Combat.ID=Recruit.RecruitCombatID;Combat.NPCID=Recruit.ID;Combat.ClassID=Recruit.ClassID;Combat.UniqueSkillID=F.SkillID;F.Table<FICRecruitCombatRow>(EICDefinitionType::RecruitCombat,{Combat});F.Definitions->ConfigureCatalog(F.Catalog);
    auto* NPC=F.World->SpawnActor<AICNPCBase>();TestTrue(TEXT("Recruit restores static definition and persistent state"),NPC->InitializeNPC(Recruit.ID));auto* ASC=NPC->GetICAbilitySystem();if(!TestNotNull(TEXT("Recruit creates ASC"),ASC))return false;
    TestTrue(TEXT("Recruit creates primary attributes"),ASC->HasAttributeSetForAttribute(UICPrimaryAttributeSet::GetSTRAttribute()));TestFalse(TEXT("Recruit never creates SP attributes"),ASC->HasAttributeSetForAttribute(UICSurvivalAttributeSet::GetSPAttribute()));
    TestTrue(TEXT("AI starts only after restored stats exist"),Cast<AICAIController>(NPC->GetController())!=nullptr);
    auto* Town=F.World->SpawnActor<AICNPCBase>();TestTrue(TEXT("Resident restores definition without combat"),Town->InitializeNPC(Resident.ID));TestNull(TEXT("Resident has no ASC"),Town->GetICAbilitySystem());
    auto Down=ASC->Capture();Down.Mode=EICCharacterMode::Companion;Down.PartySlot=0;Down.Affinity=100;Down.LifeState=EICCharacterLifeState::Downed;Down.HP=0;Down.MP=37;TestTrue(TEXT("Downed companion is persistent"),F.State->SetCharacterState(Down));
    NPC->FlushToWorldState_Implementation(F.State);NPC->ReleaseForLoad();NPC->Destroy();auto* Spawn=F.World->GetSubsystem<UICSpawnSubsystem>();FString Reason;const auto Before=F.ASC->Capture();
    TestNull(TEXT("No player/floor prevents unsafe revive placement"),Spawn->ReserveReviveTarget(Recruit.ID,F.ASC,Reason));TestTrue(TEXT("Safe placement failure has a reason"),!Reason.IsEmpty());TestEqual(TEXT("Failed placement costs no MP"),F.ASC->Capture().MP,Before.MP);TestTrue(TEXT("Failed placement keeps persistent Downed"),F.State->GetSnapshot(Recruit.ID).IsDowned());
    Town->ReleaseForLoad();Town->Destroy();
    return !HasAnyErrors();
}
namespace
{
void ConfigureInputWeapons(FGASFixture& F)
{
    UDataTable* Classes=nullptr;
    for(const auto& Binding:F.Catalog->Tables)if(Binding.RowStruct==FICClassRow::StaticStruct())Classes=Binding.Table.LoadSynchronous();
    FICClassRow Sword;
    Sword.ID=TEXT("CLS_GAS_998");Sword.CharacterClass=EICCharacterClass::Warrior;Sword.WeaponFamily=EICWeaponFamily::Sword;Sword.NormalAttackStages.SetNum(3);
    FICClassRow Bow=Sword;Bow.ID=TEXT("CLS_INPUT_998");Bow.CharacterClass=EICCharacterClass::Archer;Bow.WeaponFamily=EICWeaponFamily::Bow;
    Classes->AddRow(Sword.ID,Sword);Classes->AddRow(Bow.ID,Bow);
    FICItemRow SwordItem;SwordItem.ID=TEXT("ITM_INPUT_998");SwordItem.ItemID=SwordItem.ID;SwordItem.Kind=EPlayerItemKind::Equipment;SwordItem.EquipSlot=EPlayerEquipSlot::Weapon;SwordItem.StackLimit=1;SwordItem.EquipmentID=TEXT("EQP_INPUT_998");
    FICItemRow BowItem=SwordItem;BowItem.ID=TEXT("ITM_INPUT_997");BowItem.ItemID=BowItem.ID;BowItem.EquipmentID=TEXT("EQP_INPUT_997");
    F.Table<FICItemRow>(EICDefinitionType::Item,{SwordItem,BowItem});
    FICEnhancementRow Enhancement;Enhancement.ID=TEXT("ENH_INPUT_998");Enhancement.MaximumLevel=0;
    F.Table<FICEnhancementRow>(EICDefinitionType::Enhancement,{Enhancement});
    FICEquipmentRow SwordGear;SwordGear.ID=SwordItem.EquipmentID;SwordGear.ItemID=SwordItem.ID;SwordGear.Slot=EPlayerEquipSlot::Weapon;SwordGear.WeaponFamily=EICWeaponFamily::Sword;SwordGear.RequiredClass=EICCharacterClass::Warrior;SwordGear.EnhancementID=Enhancement.ID;
    FICEquipmentRow BowGear=SwordGear;BowGear.ID=BowItem.EquipmentID;BowGear.ItemID=BowItem.ID;BowGear.WeaponFamily=EICWeaponFamily::Bow;BowGear.RequiredClass=EICCharacterClass::Archer;
    F.Table<FICEquipmentRow>(EICDefinitionType::Equipment,{SwordGear,BowGear});
    auto SwordSkill=*F.Skills->FindRow<FICSkillRow>(F.SkillID,TEXT("Input"));SwordSkill.Purpose=EICSkillPurpose::Heal;SwordSkill.RequiredWeaponFamily=EICWeaponFamily::Sword;SwordSkill.bRequiresEquippedWeapon=true;SwordSkill.TargetRules.Target=EICCombatTarget::PartyMember;SwordSkill.TargetRules.bAllowCaster=true;
    SwordSkill.CooldownTag=FGameplayTag::RequestGameplayTag(TEXT("IC.Cooldown.SKL_NPC_R01_002"));
    F.Skills->AddRow(SwordSkill.ID,SwordSkill);
    auto BowSkill=SwordSkill;BowSkill.ID=TEXT("SKL_INPUT_997");BowSkill.ClassID=Bow.ID;BowSkill.RequiredWeaponFamily=EICWeaponFamily::Bow;BowSkill.CooldownPlaySeconds=7;
    BowSkill.CooldownTag=FGameplayTag::RequestGameplayTag(TEXT("IC.Cooldown.SKL_NPC_R01_004"));
    F.Skills->AddRow(BowSkill.ID,BowSkill);
    F.Definitions->ConfigureCatalog(F.Catalog);
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(F.Definitions,0);
    check(Staging->AddItem(SwordItem.ID,1,false));check(Staging->Equip(0));check(Staging->AddItem(BowItem.ID,1,false));check(Staging->Equip(0));
    check(F.Player->Inventory->ApplySnapshot(Staging->GetSnapshot()));
    auto Player=F.ASC->Capture();Player.UnlockedSkillIDs.Add(BowSkill.ID);check(F.ASC->Restore(Player));
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICInputWeaponCheck,"IC.Input.WeaponSwitchAndIndependentCooldowns",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICInputWeaponCheck::RunTest(const FString& Parameters)
{
    FGASFixture F;ConfigureInputWeapons(F);
    auto* Inventory=F.Player->Inventory.Get();
    TestEqual(TEXT("Starts with the equipped sword"),F.ASC->GetEquippedWeaponFamily(),EICWeaponFamily::Sword);
    TestEqual(TEXT("Q resolves the sword skill"),F.ASC->GetCurrentWeaponSkill(),F.SkillID);
    const auto Sword=F.ASC->RequestAction(TEXT("Skill"),F.SkillID,F.Player);
    TestTrue(TEXT("Sword skill activates"),Sword.bSuccess);
    TestTrue(TEXT("Sword effect commits its own cooldown"),F.ASC->NotifyCombatEvent(Sword.ActionID,TEXT("AN_HitStart"),0));
    TestTrue(TEXT("Sword cooldown GE owns sword tag"),F.ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("IC.Cooldown.SKL_NPC_R01_002"))));
    TestFalse(TEXT("Sword cooldown GE does not own bow tag"),F.ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("IC.Cooldown.SKL_NPC_R01_004"))));
    F.ASC->CancelAction();
    const double SwordCooldown=F.ASC->GetSkillCooldownRemaining(F.SkillID);
    TestTrue(TEXT("Changing weapon ignores the original class restriction"),Inventory->CycleWeapon());
    TestEqual(TEXT("Weapon family changes to bow"),F.ASC->GetEquippedWeaponFamily(),EICWeaponFamily::Bow);
    const FName BowID=TEXT("SKL_INPUT_997");
    TestEqual(TEXT("Q changes with the weapon"),F.ASC->GetCurrentWeaponSkill(),BowID);
    TestEqual(TEXT("Sword cooldown survives switching"),F.ASC->GetSkillCooldownRemaining(F.SkillID),SwordCooldown);
    const auto Bow=F.ASC->RequestAction(TEXT("Skill"),BowID,F.Player);
    TestTrue(TEXT("Sword cooldown does not block bow skill"),Bow.bSuccess);
    TestTrue(TEXT("Bow starts an independent cooldown"),F.ASC->NotifyCombatEvent(Bow.ActionID,TEXT("AN_HitStart"),0));
    TestTrue(TEXT("Bow cooldown GE owns bow tag"),F.ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("IC.Cooldown.SKL_NPC_R01_004"))));
    TestTrue(TEXT("Bow does not remove sword GE"),F.ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("IC.Cooldown.SKL_NPC_R01_002"))));
    F.ASC->CancelAction();
    TestTrue(TEXT("Skill can be unequipped during its cooldown"),F.ASC->EquipWeaponSkill(EICWeaponFamily::Bow,NAME_None));
    TestTrue(TEXT("Empty skill slot stays empty"),F.ASC->GetCurrentWeaponSkill().IsNone());
    TestTrue(TEXT("The same skill can be re-equipped"),F.ASC->EquipWeaponSkill(EICWeaponFamily::Bow,BowID));
    TestTrue(TEXT("Re-equipping never resets cooldown"),F.ASC->GetSkillCooldownRemaining(BowID)>0);
    const auto Saved=F.ASC->Capture();
    TestTrue(TEXT("Load restores skill loadout and cooldowns"),F.ASC->Restore(Saved));
    TestEqual(TEXT("Saved weapon skill remains equipped"),F.ASC->GetCurrentWeaponSkill(),BowID);
    TestEqual(TEXT("Saved bow cooldown is unchanged"),F.ASC->GetSkillCooldownRemaining(BowID),7.);
    TestEqual(TEXT("Both weapons remain in their equipment slots"),Inventory->GetWeaponLoadout()[0].Count+Inventory->GetWeaponLoadout()[1].Count,2);
    TestTrue(TEXT("Switching does not put either weapon in the bag"),Inventory->GetSnapshot().Bag.Slots[0].IsEmpty());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICEmptyHandCycleCheck,"IC.Input.WeaponCycleEmptyHandsAndFullBag",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICEmptyHandCycleCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureInputWeapons(F);
    auto* Inventory=F.Player->Inventory.Get();
    auto OnlySword=Inventory->GetSnapshot();
    OnlySword.WeaponSlots[1]=FPlayerItemInstance();
    OnlySword.bWeaponSheathed=true;
    const FGuid SwordID=OnlySword.Equipment[0].InstanceID;
    TestTrue(TEXT("Single owned weapon can start put away"),Inventory->ApplySnapshot(OnlySword));
    TestEqual(TEXT("Put-away weapon is not an active family"),F.ASC->GetEquippedWeaponFamily(),EICWeaponFamily::None);
    TestTrue(TEXT("Empty hands have no Q skill"),F.ASC->GetCurrentWeaponSkill().IsNone());
    const auto BlockedAttack = F.ASC->RequestAction(TEXT("Attack"), NAME_None, F.Player);
    TestFalse(TEXT("An owned but put-away weapon cannot attack"), BlockedAttack.bSuccess);
    TestFalse(TEXT("A missing required weapon does not show a HUD notice"), BlockedAttack.ShouldShowFailureNotice());
    TestFalse(TEXT("The rejection reason remains available to combat callers"), BlockedAttack.Reason.IsEmpty());
    TestFalse(TEXT("An owned but put-away weapon cannot cast its weapon skill"),F.ASC->RequestAction(TEXT("Skill"),F.SkillID,F.Player).bSuccess);
    TestTrue(TEXT("Own an unequipped bow in the bag"),Inventory->AddItem(TEXT("ITM_INPUT_997"),1,false));
    for(int32 Index=1;Index<OnlySword.Bag.Slots.Num();++Index)
        TestTrue(TEXT("Fill every bag slot with a separate same-family weapon"),Inventory->AddItem(OnlySword.Equipment[0].ItemID,1,false));
    for(int32 Repeat=0;Repeat<3;++Repeat)
    {
        TestTrue(TEXT("Single-weapon cycle draws even when the bag is full"),Inventory->CycleWeapon());
        TestEqual(TEXT("Draw selects the owned sword"),F.ASC->GetEquippedWeaponFamily(),EICWeaponFamily::Sword);
        TestTrue(TEXT("Single-weapon cycle returns to empty hands"),Inventory->CycleWeapon());
        TestTrue(TEXT("Weapon is put away"),Inventory->IsWeaponSheathed());
        TestEqual(TEXT("Repeated cycles preserve the selected instance"),Inventory->GetSnapshot().Equipment[0].InstanceID,SwordID);
        TestTrue(TEXT("Bow in the bag never enters the equipment cycle"),Inventory->GetWeaponLoadout()[1].IsEmpty());
    }
    TestTrue(TEXT("Full bag remains valid"),Inventory->ValidateState());
    auto Empty=FICInventoryState();
    TestTrue(TEXT("No-weapon state is valid"),Inventory->ApplySnapshot(Empty));
    TestFalse(TEXT("Right click without any weapon does nothing"),F.Player->RequestCycleWeapon());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICWeaponCycleSaveCheck,"IC.Input.WeaponCycleOrderAndSave",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICWeaponCycleSaveCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureInputWeapons(F);
    auto* Inventory=F.Player->Inventory.Get();
    const FGuid SwordID=Inventory->GetSnapshot().Equipment[0].InstanceID;
    for(const auto Family:{EICWeaponFamily::Bow,EICWeaponFamily::None,EICWeaponFamily::Sword,EICWeaponFamily::Bow,EICWeaponFamily::None})
    {
        TestTrue(TEXT("Cycle advances through owned families and empty hands"),Inventory->CycleWeapon());
        TestEqual(TEXT("Missing families are skipped and empty hands follow the last family"),Inventory->GetEquippedWeaponFamily(),Family);
        auto* Save=NewObject<UICSaveGame>();Save->WorldState=F.State->ExportState();Save->Clock=F.Time->GetClock();
        TArray<uint8> Bytes;
        TestTrue(TEXT("Weapon state encodes in the real save envelope"),UICSaveGame::EncodeForFile(Save,Bytes));
        auto* Loaded=UICSaveGame::DecodeFile(Bytes);
        if(!TestNotNull(TEXT("Weapon state decodes from the real save envelope"),Loaded))return false;
        TestEqual(TEXT("Drawn/put-away flag survives serialization"),Loaded->WorldState.Inventory.bWeaponSheathed,Inventory->IsWeaponSheathed());
        TestEqual(TEXT("Selected weapon instance survives serialization"),Loaded->WorldState.Inventory.Equipment[0].InstanceID,Inventory->GetSnapshot().Equipment[0].InstanceID);
        TestTrue(TEXT("Loaded inventory restores"),Inventory->ApplySnapshot(Loaded->WorldState.Inventory));
    }
    TestTrue(TEXT("Removing the sword from its equipment slot puts it in the bag"),Inventory->UnequipWeapon(EICWeaponFamily::Sword));
    TestTrue(TEXT("Empty hands can still draw the selected bow"),Inventory->CycleWeapon());
    TestEqual(TEXT("An unequipped sword in the bag is skipped"),Inventory->GetEquippedWeaponFamily(),EICWeaponFamily::Bow);
    TestEqual(TEXT("The unequipped sword instance remains owned"),Inventory->GetSnapshot().Bag.Slots[0].InstanceID,SwordID);
    TestTrue(TEXT("Sword equipment slot is now empty"),Inventory->GetWeaponLoadout()[0].IsEmpty());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICWeaponMovingLegsCheck,"IC.Input.WeaponSwitchKeepsLocomotion",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICWeaponMovingLegsCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureInputWeapons(F);
    auto* Player=F.Player;auto* Body=Player->GetMesh();auto* Inventory=Player->Inventory.Get();
    for(const FString Gender:{FString(TEXT("Male")),FString(TEXT("Female"))})
    {
        const FString Suffix=Gender==TEXT("Male")?TEXT("M"):TEXT("F");
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Player/SamplePlayer/%s/SK_Player_%s"),*Gender,*Suffix));
        auto* Profile=LoadObject<UICCharacterAnimationProfile>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Animation/Player/Main%s/DA_ANIM_PLAYER_%s"),*Gender,*Suffix));
        if(!TestNotNull(TEXT("Moving weapon mesh"),Mesh)||!TestNotNull(TEXT("Moving weapon profile"),Profile))return false;
        Player->AnimationProfile=Profile;
        for(const float Speed:{250.f,675.f})for(const bool Drawing:{true,false})
        {
            Player->CancelWeaponTransition();F.ASC->ResetExecutionForLoad();
            if(Drawing)Inventory->SetWeaponSheathed(true);
            else for(int32 Attempt=0;Attempt<6&&Inventory->GetEquippedWeaponFamily()!=EICWeaponFamily::Bow;++Attempt)Inventory->CycleWeapon();
            Body->SetSkeletalMesh(Mesh);Body->SetAnimInstanceClass(nullptr);Body->SetAnimInstanceClass(UICCharacterAnimInstance::StaticClass());
            auto* Reference=NewObject<USkeletalMeshComponent>(Player);Reference->RegisterComponent();
            Reference->SetSkeletalMesh(Mesh);Reference->SetAnimInstanceClass(UICCharacterAnimInstance::StaticClass());
            Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);Player->GetCharacterMovement()->Velocity=FVector(Speed,0,0);
            Player->bSprintHeld=Speed>450.f;
            const auto TickBoth=[&]()
            {
                Body->TickAnimation(.025f,false);Reference->TickAnimation(.025f,false);
                Body->RefreshBoneTransforms();Reference->RefreshBoneTransforms();
            };
            for(int32 Frame=0;Frame<20;++Frame)TickBoth();
            if(!TestTrue(TEXT("Moving draw/sheathe starts"),Player->RequestCycleWeapon())){Reference->DestroyComponent();return false;}
            if(Player->bSprintHeld)TestTrue(TEXT("Weapon switching keeps held sprint active"),Player->IsSprinting());
            bool LegsMoved=false,UpperBodyChanged=false;double LargestLegError=0;FQuat PreviousLeg=FQuat::Identity;
            const auto& Ref=Mesh->GetRefSkeleton();const int32 Leg=Ref.FindBoneIndex(TEXT("J_Bip_L_UpperLeg"));
            for(int32 Frame=0;Frame<8;++Frame)
            {
                TickBoth();const auto& Pose=Body->GetBoneSpaceTransforms();const auto& Base=Reference->GetBoneSpaceTransforms();
                for(const FName Name:{FName(TEXT("J_Bip_C_Hips")),FName(TEXT("J_Bip_L_UpperLeg")),FName(TEXT("J_Bip_R_UpperLeg")),FName(TEXT("J_Bip_L_LowerLeg")),FName(TEXT("J_Bip_R_LowerLeg")),FName(TEXT("J_Bip_L_Foot")),FName(TEXT("J_Bip_R_Foot"))})
                {const int32 Bone=Ref.FindBoneIndex(Name);if(Pose.IsValidIndex(Bone)&&Base.IsValidIndex(Bone))LargestLegError=FMath::Max(LargestLegError,double(Pose[Bone].GetRotation().AngularDistance(Base[Bone].GetRotation())));}
                if(Pose.IsValidIndex(Leg)){if(Frame>0)LegsMoved|=Pose[Leg].GetRotation().AngularDistance(PreviousLeg)>.005;PreviousLeg=Pose[Leg].GetRotation();}
                for(const FName Name:{FName(TEXT("J_Bip_L_UpperArm")),FName(TEXT("J_Bip_R_UpperArm"))})
                {const int32 Bone=Ref.FindBoneIndex(Name);if(Pose.IsValidIndex(Bone)&&Base.IsValidIndex(Bone))UpperBodyChanged|=Pose[Bone].GetRotation().AngularDistance(Base[Bone].GetRotation())>.01;}
            }
            TestTrue(TEXT("Legs match the uninterrupted locomotion pose"),LargestLegError<.002);
            TestTrue(TEXT("Legs keep taking steps during weapon switching"),LegsMoved);
            TestTrue(TEXT("Upper body still performs the weapon transition"),UpperBodyChanged);
            Player->CancelWeaponTransition();Reference->DestroyComponent();
        }
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICWeaponMontageCycleCheck,"IC.Input.WeaponCycleMontageAndInterruption",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICWeaponMontageCycleCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureInputWeapons(F);
    auto* Player=F.Player;auto* Inventory=Player->Inventory.Get();
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/IsekaiClass/Player/SamplePlayer/Male/SK_Player_M.SK_Player_M"));
    auto* Profile=LoadObject<UICCharacterAnimationProfile>(nullptr,TEXT("/Game/IsekaiClass/Animation/Player/MainMale/DA_ANIM_PLAYER_M.DA_ANIM_PLAYER_M"));
    if(!TestNotNull(TEXT("Player mesh"),Mesh)||!TestNotNull(TEXT("Authored player animation profile"),Profile))return false;
    TestNotNull(TEXT("Dedicated empty-hand locomotion"),Profile->Unarmed.Locomotion.Get());
    for(const auto& Entry:Profile->WeaponSets)
    { TestNotNull(TEXT("Every weapon family has a draw montage"),Entry.Value.Draw.Get());TestNotNull(TEXT("Every weapon family has a put-away montage"),Entry.Value.Sheathe.Get()); }
    Player->AnimationProfile=Profile;Player->GetMesh()->SetSkeletalMesh(Mesh);Player->GetMesh()->SetAnimInstanceClass(UICCharacterAnimInstance::StaticClass());
    bool SawEmptyHands=false;
    auto Step=[&](float Seconds)
    {
        for(float Elapsed=0;Elapsed<Seconds;Elapsed+=.025f)
        {
            Player->GetMesh()->TickAnimation(.025f,false);Player->GetMesh()->RefreshBoneTransforms();Player->GetMesh()->ConditionallyDispatchQueuedAnimEvents();
            SawEmptyHands|=Inventory->IsWeaponSheathed();
        }
    };
    Inventory->SetWeaponSheathed(true);Step(.05f);
    auto* Anim=Cast<UICCharacterAnimInstance>(Player->GetMesh()->GetAnimInstance());
    if(!TestNotNull(TEXT("Player native animation instance"),Anim))return false;
    TestEqual(TEXT("Empty hands select the neutral locomotion"),Anim->Locomotion.Get(),Profile->Unarmed.Locomotion.Get());
    TestTrue(TEXT("Right click begins drawing"),Player->RequestCycleWeapon());
    TestTrue(TEXT("Drawing is an active transition"),Player->IsSwitchingWeapon());
    TestTrue(TEXT("Weapon remains put away before the draw notify"),Inventory->IsWeaponSheathed());
    TestFalse(TEXT("Repeated right click cannot skip the current transition"),Player->RequestCycleWeapon());
    TestFalse(TEXT("Attack is blocked during the transition"),F.ASC->RequestAction(TEXT("Attack"),NAME_None,Player).bSuccess);
    TestFalse(TEXT("Weapon skill is blocked during the transition"),F.ASC->RequestAction(TEXT("Skill"),F.SkillID,Player).bSuccess);
    const auto* Sword=Profile->WeaponSets.Find(EICWeaponFamily::Sword);
    Step(Sword->Draw->GetPlayLength()*.7f);
    TestFalse(TEXT("Draw notify reveals the weapon before the montage ends"),Inventory->IsWeaponSheathed());
    TestTrue(TEXT("Recovery remains locked after reveal"),Player->IsSwitchingWeapon());
    Step(Sword->Draw->GetPlayLength());
    TestFalse(TEXT("Draw completion unlocks input"),Player->IsSwitchingWeapon());
    TestEqual(TEXT("Sword is active after drawing"),Inventory->GetEquippedWeaponFamily(),EICWeaponFamily::Sword);
    TestTrue(TEXT("Right click begins sword-to-bow transition"),Player->RequestCycleWeapon());
    TestTrue(TEXT("Switching plays the incoming bow draw directly"),Anim->Montage_IsPlaying(Profile->WeaponSets[EICWeaponFamily::Bow].Draw));
    TestEqual(TEXT("Previous sword stays drawn until the bow notify"),Inventory->GetEquippedWeaponFamily(),EICWeaponFamily::Sword);
    SawEmptyHands=false;
    Step(Profile->WeaponSets[EICWeaponFamily::Bow].Draw->GetPlayLength()+.5f);
    TestFalse(TEXT("Occupied slots never pass through empty hands"),SawEmptyHands);
    TestFalse(TEXT("One draw montage completes from one click"),Player->IsSwitchingWeapon());
    TestEqual(TEXT("Bow is now active"),Inventory->GetEquippedWeaponFamily(),EICWeaponFamily::Bow);
    TestTrue(TEXT("Last weapon begins putting away"),Player->RequestCycleWeapon());
    Step(Profile->WeaponSets[EICWeaponFamily::Bow].Sheathe->GetPlayLength()+.5f);
    TestEqual(TEXT("Last weapon ends at empty hands"),Inventory->GetEquippedWeaponFamily(),EICWeaponFamily::None);
    TestFalse(TEXT("Empty-hand state unlocks input"),Player->IsSwitchingWeapon());
    TestTrue(TEXT("New cycle begins drawing the first weapon"),Player->RequestCycleWeapon());
    Anim->Montage_Stop(0);
    Step(.1f);
    TestFalse(TEXT("Interrupted montage cannot leave switching stuck"),Player->IsSwitchingWeapon());
    TestTrue(TEXT("Interrupted early draw keeps the weapon put away"),Inventory->IsWeaponSheathed());
    TestFalse(TEXT("Stale or invalid montage notifications are rejected"),Player->NotifyWeaponVisibility(INDEX_NONE,true));
    TestTrue(TEXT("Draw can restart after interruption"),Player->RequestCycleWeapon());
    Step(Sword->Draw->GetPlayLength()+.5f);
    TestTrue(TEXT("Switch to bow can start"),Player->RequestCycleWeapon());
    Anim->Montage_Stop(0);Step(.1f);
    TestFalse(TEXT("Interrupted replacement unlocks input"),Player->IsSwitchingWeapon());
    TestEqual(TEXT("Interrupted before the replacement notify keeps the sword"),Inventory->GetEquippedWeaponFamily(),EICWeaponFamily::Sword);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFourWeaponCycleCheck,"IC.Input.WeaponCycleFourFamilies",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICFourWeaponCycleCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureInputWeapons(F);
    UDataTable* Items=nullptr;UDataTable* Equipment=nullptr;
    for(const auto& Binding:F.Catalog->Tables)
    {
        if(Binding.RowStruct==FICItemRow::StaticStruct())Items=Binding.Table.LoadSynchronous();
        if(Binding.RowStruct==FICEquipmentRow::StaticStruct())Equipment=Binding.Table.LoadSynchronous();
    }
    for(const auto& Pair:TArray<TPair<EICWeaponFamily,FString>>{{EICWeaponFamily::Staff,TEXT("996")},{EICWeaponFamily::Wand,TEXT("995")}})
    {
        auto Item=*Items->FindRow<FICItemRow>(TEXT("ITM_INPUT_998"),TEXT("Four weapons"));
        auto Gear=*Equipment->FindRow<FICEquipmentRow>(TEXT("EQP_INPUT_998"),TEXT("Four weapons"));
        Item.ID=FName(*(TEXT("ITM_INPUT_")+Pair.Value));Item.ItemID=Item.ID;Item.EquipmentID=FName(*(TEXT("EQP_INPUT_")+Pair.Value));
        Gear.ID=Item.EquipmentID;Gear.ItemID=Item.ID;Gear.WeaponFamily=Pair.Key;
        Items->AddRow(Item.ID,Item);Equipment->AddRow(Gear.ID,Gear);
    }
    F.Definitions->ConfigureCatalog(F.Catalog);
    auto* Inventory=F.Player->Inventory.Get();
    TestTrue(TEXT("Own staff"),Inventory->AddItem(TEXT("ITM_INPUT_996"),1,false));
    TestTrue(TEXT("Staff has its own equipment slot"),Inventory->Equip(0));
    for(const auto Expected:{EICWeaponFamily::Bow,EICWeaponFamily::Staff,EICWeaponFamily::None,EICWeaponFamily::Sword})
    {
        TestTrue(TEXT("Three equipped weapons cycle"),Inventory->CycleWeapon());
        TestEqual(TEXT("Three weapons return to empty hands after the third"),Inventory->GetEquippedWeaponFamily(),Expected);
    }
    TestTrue(TEXT("Own wand"),Inventory->AddItem(TEXT("ITM_INPUT_995"),1,false));
    TestTrue(TEXT("Healing wand has its own equipment slot"),Inventory->Equip(0));
    const auto Slots=Inventory->GetWeaponLoadout();
    for(const auto Expected:{EICWeaponFamily::Bow,EICWeaponFamily::Staff,EICWeaponFamily::Wand,EICWeaponFamily::None,EICWeaponFamily::Sword})
    {
        TestTrue(TEXT("Four-weapon cycle advances"),Inventory->CycleWeapon());
        TestEqual(TEXT("Sword, bow, staff, wand, empty hands repeat in order"),Inventory->GetEquippedWeaponFamily(),Expected);
        const auto CurrentSlots=Inventory->GetWeaponLoadout();
        for(int32 Index=0;Index<4;++Index)
            TestEqual(TEXT("Every weapon stays in the same family equipment slot"),CurrentSlots[Index].InstanceID,Slots[Index].InstanceID);
        for(const auto& Item:Inventory->GetSnapshot().Bag.Slots)
            TestTrue(TEXT("Cycling all four weapons leaves the bag empty"),Item.IsEmpty());
    }

    // Exercise the same live delegate and controller path as right-click input,
    // rather than only checking the inventory's immediate state calculation.
    F.Player->DispatchBeginPlay();
    auto* PC=F.World->SpawnActor<AICPlayerController>();PC->Possess(F.Player);PC->SetAsLocalPlayerController();PC->bCreated=true;PC->Menu.Empty();
    for(const FString Gender:{TEXT("M"),TEXT("F")})
    {
        const FString Folder=Gender==TEXT("M")?TEXT("Male"):TEXT("Female");
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Player/SamplePlayer/%s/SK_Player_%s.SK_Player_%s"),*Folder,*Gender,*Gender));
        auto* Profile=LoadObject<UICCharacterAnimationProfile>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Animation/Player/Main%s/DA_ANIM_PLAYER_%s.DA_ANIM_PLAYER_%s"),*Folder,*Gender,*Gender));
        if(!TestNotNull(TEXT("Authored player mesh"),Mesh)||!TestNotNull(TEXT("Authored weapon animations"),Profile))return false;
        F.Player->AnimationProfile=Profile;F.Player->GetMesh()->SetSkeletalMesh(Mesh);F.Player->GetMesh()->SetAnimInstanceClass(UICCharacterAnimInstance::StaticClass());
        Inventory->SetWeaponSheathed(true);
        auto* Anim=F.Player->GetMesh()->GetAnimInstance();
        for(int32 Cycle=0;Cycle<2;++Cycle)
        for(const auto Expected:{EICWeaponFamily::Sword,EICWeaponFamily::Bow,EICWeaponFamily::Staff,EICWeaponFamily::Wand,EICWeaponFamily::None})
        {
            const auto Previous=Inventory->GetEquippedWeaponFamily();
            PC->HandleInputCommand(EICInputCommand::SwitchWeapon);
            if(!TestTrue(TEXT("Each right click starts one transition"),F.Player->IsSwitchingWeapon()))return false;
            auto* Montage=Expected==EICWeaponFamily::None?Profile->WeaponSets[Previous].Sheathe.Get():Profile->WeaponSets[Expected].Draw.Get();
            TestTrue(TEXT("Incoming draw or final put-away montage plays"),Anim->Montage_IsPlaying(Montage));
            bool SawEmptyHands=false;
            for(float Elapsed=0;Elapsed<Montage->GetPlayLength()+.5f;Elapsed+=.025f)
            {
                F.Player->GetMesh()->TickAnimation(.025f,false);F.Player->GetMesh()->RefreshBoneTransforms();F.Player->GetMesh()->ConditionallyDispatchQueuedAnimEvents();
                SawEmptyHands|=Inventory->IsWeaponSheathed();
            }
            if(Previous!=EICWeaponFamily::None&&Expected!=EICWeaponFamily::None)
                TestFalse(TEXT("No empty-hand frame between occupied slots"),SawEmptyHands);
            TestFalse(TEXT("One right click completes the transition"),F.Player->IsSwitchingWeapon());
            TestEqual(TEXT("Right click repeats sword, bow, staff, wand, empty hands"),Inventory->GetEquippedWeaponFamily(),Expected);
            const auto CurrentSlots=Inventory->GetWeaponLoadout();
            for(int32 Index=0;Index<4;++Index)
                TestEqual(TEXT("Animated switching preserves each equipped instance"),CurrentSlots[Index].InstanceID,Slots[Index].InstanceID);
        }
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICInputTargetCheck,"IC.Input.SupportTargetSelection",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICInputTargetCheck::RunTest(const FString& Parameters)
{
    FGASFixture F;ConfigureInputWeapons(F);
    auto* PC=F.World->SpawnActor<AICPlayerController>();PC->Possess(F.Player);PC->SetAsLocalPlayerController();PC->bCreated=true;PC->Menu.Empty();
    FICCharacterState Companion;Companion.CharacterId=TEXT("NPC_R08_001");Companion.Mode=EICCharacterMode::Companion;Companion.PartySlot=0;Companion.Affinity=100;Companion.MaxSP=1;Companion.SP=0;
    TestTrue(TEXT("Companion target exists in persistent state"),F.State->SetCharacterState(Companion));
    PC->HandleInputCommand(EICInputCommand::Skill);
    TestEqual(TEXT("Q opens support targeting"),PC->PendingSkill,F.SkillID);
    const float MP=F.ASC->Capture().MP;
    PC->HandleInputCommand(EICInputCommand::CompanionSkill,0);
    TestEqual(TEXT("E selects the first companion"),PC->PendingTargetID,Companion.CharacterId);
    TestEqual(TEXT("Selection does not spend MP"),F.ASC->Capture().MP,MP);
    PC->HandleInputCommand(EICInputCommand::CompanionSkill,0);
    TestEqual(TEXT("Repeated E selects the player"),PC->PendingTargetID,UICWorldStateSubsystem::PlayerId());
    PC->HandleInputCommand(EICInputCommand::CompanionSkill,3);
    TestEqual(TEXT("There is no fourth companion input"),PC->PendingTargetID,UICWorldStateSubsystem::PlayerId());
    PC->HandleInputCommand(EICInputCommand::Menu);
    TestFalse(TEXT("Escape cancels without casting"),PC->HasTargetSelection());
    TestEqual(TEXT("Cancel preserves MP"),F.ASC->Capture().MP,MP);
    PC->HandleInputCommand(EICInputCommand::Skill);
    PC->HandleInputCommand(EICInputCommand::Confirm);
    TestFalse(TEXT("Confirm leaves target selection"),PC->HasTargetSelection());
    TestTrue(TEXT("Confirmed support skill starts a real GAS action"),F.ASC->GetActionID().IsValid());
    F.ASC->CancelAction();PC->Destroy();
    return !HasAnyErrors();
}

namespace
{
void ConfigureNormalAttackWeapons(FGASFixture& F)
{
    ConfigureInputWeapons(F);
    UDataTable* Classes=nullptr;UDataTable* Items=nullptr;UDataTable* Equipment=nullptr;
    for(const auto& Binding:F.Catalog->Tables)
    {
        if(Binding.RowStruct==FICClassRow::StaticStruct())Classes=Binding.Table.LoadSynchronous();
        if(Binding.RowStruct==FICItemRow::StaticStruct())Items=Binding.Table.LoadSynchronous();
        if(Binding.RowStruct==FICEquipmentRow::StaticStruct())Equipment=Binding.Table.LoadSynchronous();
    }
    auto* Authored=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Character/DT_IC_Class.DT_IC_Class"));
    check(Authored);Classes->EmptyTable();TArray<FICClassRow*> Rows;Authored->GetAllRows(TEXT("Combo test"),Rows);
    for(const auto* Row:Rows)Classes->AddRow(Row->ID,*Row);
    for(int32 I=0;I<2;++I)
    {
        auto Item=*Items->FindRow<FICItemRow>(TEXT("ITM_INPUT_998"),TEXT("Combo"));
        Item.ID=I==0?TEXT("ITM_INPUT_996"):TEXT("ITM_INPUT_995");Item.ItemID=Item.ID;Item.EquipmentID=I==0?TEXT("EQP_INPUT_996"):TEXT("EQP_INPUT_995");
        auto Gear=*Equipment->FindRow<FICEquipmentRow>(TEXT("EQP_INPUT_998"),TEXT("Combo"));
        Gear.ID=Item.EquipmentID;Gear.ItemID=Item.ID;Gear.RequiredClass=EICCharacterClass::None;Gear.WeaponFamily=I==0?EICWeaponFamily::Staff:EICWeaponFamily::Wand;
        Items->AddRow(Item.ID,Item);Equipment->AddRow(Gear.ID,Gear);
    }
    F.Definitions->ConfigureCatalog(F.Catalog);
    for(const FName ID:{FName(TEXT("ITM_INPUT_996")),FName(TEXT("ITM_INPUT_995"))})
    {check(F.Player->Inventory->AddItem(ID,1,false));check(F.Player->Inventory->Equip(0));}
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNormalComboCheck,"IC.Combat.NormalAttack.ComboAnimations",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICNormalComboCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureNormalAttackWeapons(F);
    for(const FString Suffix:{FString(TEXT("M")),FString(TEXT("F"))})
    {
        const FString Gender=Suffix==TEXT("M")?TEXT("Male"):TEXT("Female");
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Player/SamplePlayer/%s/SK_Player_%s"),*Gender,*Suffix));
        auto* Profile=LoadObject<UICCharacterAnimationProfile>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Animation/Player/Main%s/DA_ANIM_PLAYER_%s"),*Gender,*Suffix));
        if(!TestNotNull(TEXT("Player combo profile"),Profile)||!TestNotNull(TEXT("Player mesh"),Mesh))return false;
        F.Player->AnimationProfile=Profile;F.Player->GetMesh()->SetSkeletalMesh(Mesh);F.Player->GetMesh()->SetAnimInstanceClass(UICCharacterAnimInstance::StaticClass());
        for(const auto Family:{EICWeaponFamily::Sword,EICWeaponFamily::Bow,EICWeaponFamily::Staff,EICWeaponFamily::Wand})
        {
            F.ASC->CancelAction();F.Step(1.);
            for(int32 I=0;I<6&&F.ASC->GetEquippedWeaponFamily()!=Family;++I)F.Player->Inventory->CycleWeapon();
            const auto* Set=Profile->FindSet(Family);
            if(!TestEqual(TEXT("Each family has exactly three attacks"),Set->AttackCombo.Num(),3))return false;
            if(Family==EICWeaponFamily::Staff)
            {
                const auto* Healer=Profile->FindSet(EICWeaponFamily::Wand);
                if(!Healer||Healer->AttackCombo.Num()!=3)return false;
                for(int32 I=0;I<3;++I)
                    TestEqual(TEXT("Mage uses the healer's matching combo action"),
                        Set->AttackCombo[I]->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference().Get(),
                        Healer->AttackCombo[I]->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference().Get());
            }
            auto* Anim=F.Player->GetMesh()->GetAnimInstance();
            auto Advance=[&](double Seconds)
            {
                for(double Elapsed=0;Elapsed<Seconds;Elapsed+=.01)
                {F.Step(.01);F.Player->GetMesh()->TickAnimation(.01,false);F.Player->GetMesh()->RefreshBoneTransforms();F.Player->GetMesh()->ConditionallyDispatchQueuedAnimEvents();}
            };
            TestTrue(TEXT("First normal attack starts without a target"),F.ASC->RequestAction(TEXT("Attack"),NAME_None,nullptr).bSuccess);
            for(int32 Stage=0;Stage<3;++Stage)
            {
                TestTrue(*FString::Printf(TEXT("%s %d uses its own montage"),*Gender,Stage+1),Anim->Montage_IsPlaying(Set->AttackCombo[Stage]));
                if(Stage<2)TestTrue(TEXT("Early extra click queues the next combo stage"),F.ASC->RequestAction(TEXT("Attack"),NAME_None,nullptr).bSuccess);
                const FGuid Current=F.ASC->GetActionID();
                for(int32 Frame=0;Frame<600&&F.ASC->GetActionID()==Current;++Frame)Advance(.01);
                if(Stage<2){Advance(.02);TestTrue(TEXT("Queued attack advances after recovery"),F.ASC->GetActionID().IsValid());}
            }
            Advance(1.);
            TestTrue(TEXT("Combo restarts after the connection timeout"),F.ASC->RequestAction(TEXT("Attack"),NAME_None,nullptr).bSuccess);
            TestTrue(TEXT("Timeout returns to stage one"),Anim->Montage_IsPlaying(Set->AttackCombo[0]));
            F.ASC->CancelAction();
        }
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICSwordComboDamageCheck,"IC.Combat.NormalAttack.SwordComboDamage",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICSwordComboDamageCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureNormalAttackWeapons(F);
    for(int32 I=0;I<6&&F.ASC->GetEquippedWeaponFamily()!=EICWeaponFamily::Sword;++I)F.Player->Inventory->CycleWeapon();
    auto* GearTable=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Equipment/DT_IC_Equipment.DT_IC_Equipment"));
    const auto* Gear=GearTable?GearTable->FindRow<FICEquipmentRow>(TEXT("EQU_WPN_SWORD_001"),TEXT("sword damage")):nullptr;
    if(!TestNotNull(TEXT("Actual equipped sword definition"),Gear))return false;
    for(const FString Suffix:{FString(TEXT("M")),FString(TEXT("F"))})
    {
        const FString Gender=Suffix==TEXT("M")?TEXT("Male"):TEXT("Female");
        F.Player->AnimationProfile=LoadObject<UICCharacterAnimationProfile>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Animation/Player/Main%s/DA_ANIM_PLAYER_%s"),*Gender,*Suffix));
        F.Player->GetMesh()->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Player/SamplePlayer/%s/SK_Player_%s"),*Gender,*Suffix)));
        F.Player->GetMesh()->SetAnimInstanceClass(UICCharacterAnimInstance::StaticClass());
        auto* Weapon=F.World->SpawnActor<AICWeaponActor>(Gear->WeaponActorClass.LoadSynchronous());
        F.Player->EquippedWeaponActor=Weapon;Weapon->AttachToComponent(F.Player->GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,Gear->AttachSocket);Weapon->SetActorRelativeTransform(Gear->AttachmentTransform);Weapon->Configure(*Gear);
        auto* Enemy=F.World->SpawnActor<AICEnemyBase>();Enemy->Tags.Add(TEXT("IC.Enemy"));Enemy->EnableCombat(false,false);
        auto* Target=Enemy->GetICAbilitySystem();Target->SetCombatBase(10000,0,1,1,0,0,1,0,1);
        FICCharacterState S;S.CharacterId=TEXT("SWORD_TARGET");S.Kind=EICCharacterKind::Background;S.MaxHP=S.HP=10000;Target->Restore(S);
        const double Reach=Weapon->GetMeleeReachCm();Enemy->SetActorLocation(F.Player->GetActorLocation()+FVector(FMath::Min(100.,Reach*.65),0,0));
        auto* Anim=F.Player->GetMesh()->GetAnimInstance();
        F.ASC->SetNumericAttributeBase(UICCombatAttributeSet::GetCriticalChanceAttribute(),0);
        Target->SetNumericAttributeBase(UICCombatAttributeSet::GetAutoDodgeChanceAttribute(),0);
        auto Step=[&](){F.Step(.01);F.Player->GetMesh()->TickAnimation(.01f,false);F.Player->GetMesh()->RefreshBoneTransforms();F.Player->GetMesh()->ConditionallyDispatchQueuedAnimEvents();};
        TestTrue(TEXT("Sword combo starts"),F.ASC->RequestAction(TEXT("Attack"),NAME_None,Enemy).bSuccess);
        const TArray<TArray<double>> ContactTimes = {{.15}, {.15, .45}, {11./60., 44./60.}};
        for(int32 Stage=0;Stage<3;++Stage)
        {
            const float Before=Target->Capture().HP;const auto ID=F.ASC->GetActionID();
            F.ASC->RequestAction(TEXT("Attack"),NAME_None,Enemy);
            const double Began=F.Time->GetClock().PlaySecond;
            int32 Contacts = 0;
            float PreviousHP = Before;
            for(int32 Frame=0;Frame<600&&F.ASC->GetActionID()==ID;++Frame)
            {
                Step();
                const float HP = Target->Capture().HP;
                if (HP < PreviousHP)
                {
                    const double Elapsed = F.Time->GetClock().PlaySecond - Began;
                    if (ContactTimes[Stage].IsValidIndex(Contacts))
                        TestTrue(TEXT("Damage follows the swing frame"), FMath::Abs(Elapsed - ContactTimes[Stage][Contacts]) < .055);
                    ++Contacts;
                }
                PreviousHP = HP;
            }
            TestEqual(TEXT("Exactly one damage event per sword swing"), Contacts, ContactTimes[Stage].Num());
            const float Damage=Before-Target->Capture().HP;
            AddInfo(FString::Printf(TEXT("%s stage %d damage %.0f reach %.1f distance %.1f"),*Gender,Stage+1,Damage,Weapon->GetMeleeReachCm(),FVector::Distance(F.Player->GetActorLocation(),Enemy->GetActorLocation())));
            TestTrue(FString::Printf(TEXT("%s sword stage %d reduces actual enemy HP"),*Gender,Stage+1),Damage>0);
            const double Coefficients[]={1.,1.1,1.4};
            TestEqual(TEXT("Repeated sampling cannot duplicate a swing"), Damage,
                ContactTimes[Stage].Num() * float(FMath::RoundToDouble(F.ASC->Stat(EICStat::PhysicalAttack)*Coefficients[Stage])));
        }
        F.ASC->CancelAction();F.Player->EquippedWeaponActor=nullptr;Weapon->Destroy();Enemy->Destroy();F.Step(1.);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICSwordSlashCheck,"IC.Combat.NormalAttack.SwordSlashFollowsBlade",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICSwordSlashCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureNormalAttackWeapons(F);
    for(int32 I=0;I<6&&F.ASC->GetEquippedWeaponFamily()!=EICWeaponFamily::Sword;++I)F.Player->Inventory->CycleWeapon();
    auto* GearTable=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Equipment/DT_IC_Equipment.DT_IC_Equipment"));
    const auto* Gear=GearTable?GearTable->FindRow<FICEquipmentRow>(TEXT("EQU_WPN_SWORD_001"),TEXT("sword slash")):nullptr;
    if(!TestNotNull(TEXT("Equipped sword definition"),Gear))return false;
    auto* Weapon=F.World->SpawnActor<AICWeaponActor>(Gear->WeaponActorClass.LoadSynchronous());Weapon->Configure(*Gear);F.Player->EquippedWeaponActor=Weapon;
    for(const float Speed:{1.f,2.f})
    {
        F.ASC->SetNumericAttributeBase(UICCombatAttributeSet::GetAttackSpeedAttribute(),Speed);
        const auto Action=F.ASC->RequestAction(TEXT("Attack"),NAME_None,nullptr);
        if(!TestTrue(TEXT("Attack starts"),Action.bSuccess))return false;
        // EmitHit returns damage success; a swing into empty space still needs its slash.
        F.ASC->NotifyCombatEvent(Action.ActionID,TEXT("AN_HitStart"),0);
        AICAttackEffect* Slash=nullptr;
        for(TActorIterator<AICAttackEffect> It(F.World);It;++It)if(It->IsFollowingSword()&&!It->IsActorBeingDestroyed())Slash=*It;
        if(!TestNotNull(TEXT("Contact creates the weapon-following slash"),Slash))return false;
        auto* Niagara=Slash->FindComponentByClass<UNiagaraComponent>();
        if(TestNotNull(TEXT("Slash uses Niagara"),Niagara))
        {
            bool Valid=false;const float Duration=Niagara->GetVariableFloat(TEXT("User.IC_Duration"),Valid);
            TestTrue(TEXT("Slash lifetime follows attack speed"),Valid&&FMath::IsNearlyEqual(Duration,.14f/Speed));
        }
        Weapon->SetActorLocationAndRotation(FVector(50,80,120),FRotator(35,60,20));Slash->Tick(.016f);
        FVector Base,Tip;Weapon->GetBladeTrace(Base,Tip);
        TestTrue(TEXT("Slash origin follows the blade base"),Slash->GetActorLocation().Equals(Base,.01));
        TestTrue(TEXT("Slash leading edge follows the blade tip"),Slash->GetActorTransform().TransformPosition(FVector(100,0,0)).Equals(Tip,.01));
        F.ASC->CancelAction();Slash->Tick(.016f);
        TestTrue(TEXT("Interrupted attacks remove the remaining slash"),Slash->IsActorBeingDestroyed());
        F.Step(1.);
    }
    F.Player->EquippedWeaponActor=nullptr;Weapon->Destroy();return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICSwordWindowCheck,"IC.Combat.NormalAttack.SwordHitWindow",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICSwordWindowCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureNormalAttackWeapons(F);
    for(int32 I=0;I<6&&F.ASC->GetEquippedWeaponFamily()!=EICWeaponFamily::Sword;++I)F.Player->Inventory->CycleWeapon();
    auto* Enemy=F.World->SpawnActor<AICEnemyBase>();Enemy->Tags.Add(TEXT("IC.Enemy"));Enemy->EnableCombat(false,false);
    auto* Target=Enemy->GetICAbilitySystem();Target->SetCombatBase(10000,0,1,1,0,0,1,0,1);
    FICCharacterState S;S.CharacterId=TEXT("SWORD_WINDOW_TARGET");S.Kind=EICCharacterKind::Background;S.MaxHP=S.HP=10000;Target->Restore(S);
    auto Place=[&](float X){Enemy->SetActorLocation(F.Player->GetActorLocation()+FVector(X,0,0));};
    Place(-100);const auto First=F.ASC->RequestAction(TEXT("Attack"),NAME_None,Enemy);
    F.ASC->NotifyCombatEvent(First.ActionID,TEXT("AN_HitStart"),0);const float Before=Target->Capture().HP;
    F.Step(.04);Place(100);F.Step(.04);const float HitHP=Target->Capture().HP;
    TestTrue(TEXT("Moving into the live sword cone receives damage"),HitHP<Before);
    F.Step(.04);F.ASC->NotifyCombatEvent(First.ActionID,TEXT("AN_HitStart"),0);F.Step(.04);
    TestEqual(TEXT("Continuous checks and duplicate notify never double damage"),Target->Capture().HP,HitHP);
    F.ASC->CancelAction();F.Step(1.);Place(-100);
    const auto Second=F.ASC->RequestAction(TEXT("Attack"),NAME_None,Enemy);F.ASC->NotifyCombatEvent(Second.ActionID,TEXT("AN_HitStart"),0);
    F.Step(.16);Place(100);F.Step(.01);
    TestEqual(TEXT("Entering after the DT hit window does not receive damage"),Target->Capture().HP,HitHP);
    F.ASC->CancelAction();Enemy->Destroy();return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNormalRangedCheck,"IC.Combat.NormalAttack.RangedTravelAndDamage",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICNormalRangedCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureNormalAttackWeapons(F);
    for(const auto Family:{EICWeaponFamily::Bow,EICWeaponFamily::Staff,EICWeaponFamily::Wand})
    {
        for(int32 I=0;I<6&&F.ASC->GetEquippedWeaponFamily()!=Family;++I)F.Player->Inventory->CycleWeapon();
        TestEqual(TEXT("Job-specific attack range"),F.ASC->GetNormalAttackRangeCm(),Family==EICWeaponFamily::Bow?3000.:1800.);
        auto* Enemy=F.World->SpawnActor<AICEnemyBase>(FVector(1000,0,0),FRotator::ZeroRotator);
        if(!TestNotNull(TEXT("Ranged target"),Enemy))return false;
        Enemy->Tags.Add(TEXT("IC.Enemy"));Enemy->EnableCombat(false,false);
        auto* Target=Enemy->GetICAbilitySystem();Target->SetCombatBase(1000,0,1,1,0,0,1,0,1);
        FICCharacterState EnemyState;EnemyState.CharacterId=TEXT("RANGED_TARGET");EnemyState.Kind=EICCharacterKind::Background;
        EnemyState.MaxHP=EnemyState.HP=1000;EnemyState.MaxMP=EnemyState.MP=0;EnemyState.Position=Enemy->GetActorLocation();
        TestTrue(TEXT("Ranged target has a live combat state"),Target->Restore(EnemyState));
        const float Before=Target->Capture().HP;
        const auto Action=F.ASC->RequestAction(TEXT("Attack"),NAME_None,Enemy);
        TestTrue(TEXT("Ranged attack starts at ten metres"),Action.bSuccess);
        TestTrue(TEXT("Release event spawns projectile"),F.ASC->NotifyCombatEvent(Action.ActionID,TEXT("AN_ProjectileFire"),0));
        TestFalse(TEXT("Timer/notify cannot double fire"),F.ASC->NotifyCombatEvent(Action.ActionID,TEXT("AN_ProjectileFire"),0));
        AICProjectile* Shot=nullptr;for(TActorIterator<AICProjectile> It(F.World);It;++It)if(!It->IsActorBeingDestroyed())Shot=*It;
        if(!TestNotNull(TEXT("Visible normal attack projectile"),Shot))return false;
        auto* Movement=Shot->FindComponentByClass<UProjectileMovementComponent>();
        for(int32 I=0;I<100&&!Shot->IsActorBeingDestroyed();++I)
        {F.Time->AdvanceClock(.01,false);Shot->Tick(.01);if(!Shot->IsActorBeingDestroyed())Movement->TickComponent(.01,LEVELTICK_All,nullptr);}
        TestTrue(TEXT("Projectile damages a distant enemy"),Target->Capture().HP<Before);
        TestTrue(TEXT("Single-target projectile stops on impact"),Shot->IsActorBeingDestroyed());
        F.ASC->CancelAction();Enemy->Destroy();F.Step(1.);
        const auto Free=F.ASC->RequestAction(TEXT("Attack"),NAME_None,nullptr);
        F.ASC->NotifyCombatEvent(Free.ActionID,TEXT("AN_ProjectileFire"),0);
        Shot=nullptr;for(TActorIterator<AICProjectile> It(F.World);It;++It)if(!It->IsActorBeingDestroyed())Shot=*It;
        if(!TestNotNull(TEXT("Free aiming also fires"),Shot))return false;
        Movement=Shot->FindComponentByClass<UProjectileMovementComponent>();const FVector Origin=Shot->GetActorLocation();
        // A deliberately slow frame must never allow a hit beyond authored range.
        Shot->Tick(3.f);Movement->TickComponent(3.f,LEVELTICK_All,nullptr);
        TestTrue(TEXT("Slow frame respects projectile distance"),FVector::Distance(Origin,Shot->GetActorLocation())<=F.ASC->GetNormalAttackRangeCm()+.1);
        Shot->Destroy();F.ASC->CancelAction();F.Step(1.);
        auto* Obstacle=F.World->SpawnActor<AActor>(FVector(500,0,0),FRotator::ZeroRotator);
        auto* Box=NewObject<UBoxComponent>(Obstacle);Obstacle->SetRootComponent(Box);Obstacle->AddInstanceComponent(Box);
        Box->SetBoxExtent(FVector(20,200,200));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Obstacle->SetActorLocation(FVector(500,0,0));
        const auto Blocked=F.ASC->RequestAction(TEXT("Attack"),NAME_None,nullptr);
        F.ASC->NotifyCombatEvent(Blocked.ActionID,TEXT("AN_ProjectileFire"),0);
        Shot=nullptr;for(TActorIterator<AICProjectile> It(F.World);It;++It)if(!It->IsActorBeingDestroyed())Shot=*It;
        if(!TestNotNull(TEXT("Shot toward obstacle"),Shot))return false;
        Movement=Shot->FindComponentByClass<UProjectileMovementComponent>();
        for(int32 I=0;I<90&&!Shot->IsActorBeingDestroyed();++I)
        {Shot->Tick(.01);if(!Shot->IsActorBeingDestroyed())Movement->TickComponent(.01,LEVELTICK_All,nullptr);}
        TestTrue(TEXT("World collision stops the projectile"),Shot->IsActorBeingDestroyed());
        TestTrue(TEXT("Projectile never passes through obstacle"),Shot->GetActorLocation().X<500);
        Shot->Destroy();Obstacle->Destroy();F.ASC->CancelAction();F.Step(1.);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNormalCameraAimCheck,"IC.Combat.NormalAttack.ScreenCentreAndHands",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICNormalCameraAimCheck::RunTest(const FString&)
{
    FGASFixture F;ConfigureNormalAttackWeapons(F);
    TGuardValue<bool> AimCorrection(UICGameUserSettings::Get()->bProjectileAimAssist,true);
    F.Player->Camera->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    const FVector ViewLocation(-350,100,150),AimCentre(1000,-250,400);
    auto* Target=F.World->SpawnActor<AICEnemyBase>(AimCentre,FRotator::ZeroRotator);
    auto* Selected=F.World->SpawnActor<AICEnemyBase>(FVector(500,600,0),FRotator::ZeroRotator);
    for(auto* Enemy:{Target,Selected})
    {
        Enemy->Tags.Add(TEXT("IC.Enemy"));Enemy->EnableCombat(false,false);
        Enemy->GetICAbilitySystem()->SetCombatBase(10000,0,1,1,0,0,1,0,1);
        FICCharacterState EnemyState;EnemyState.CharacterId=Enemy->GetFName();EnemyState.Kind=EICCharacterKind::Background;
        EnemyState.MaxHP=EnemyState.HP=10000;EnemyState.MaxMP=EnemyState.MP=0;EnemyState.Position=Enemy->GetActorLocation();
        TestTrue(TEXT("Aim target has a live combat state"),Enemy->GetICAbilitySystem()->Restore(EnemyState));
    }
    const float SelectedBefore=Selected->GetICAbilitySystem()->Capture().HP;
    for(const FString Suffix:{FString(TEXT("M")),FString(TEXT("F"))})
    {
        const FString Gender=Suffix==TEXT("M")?TEXT("Male"):TEXT("Female");
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Player/SamplePlayer/%s/SK_Player_%s"),*Gender,*Suffix));
        auto* Profile=LoadObject<UICCharacterAnimationProfile>(nullptr,*FString::Printf(TEXT("/Game/IsekaiClass/Animation/Player/Main%s/DA_ANIM_PLAYER_%s"),*Gender,*Suffix));
        if(!TestNotNull(TEXT("Player hand skeleton"),Mesh)||!TestNotNull(TEXT("Player combo profile"),Profile))return false;
        F.Player->AnimationProfile=Profile;F.Player->GetMesh()->SetSkeletalMesh(Mesh);
        F.Player->GetMesh()->SetAnimInstanceClass(UICCharacterAnimInstance::StaticClass());
        F.Player->GetMesh()->RefreshBoneTransforms();
        TestTrue(TEXT("Player mesh has an actual left-palm socket"),F.Player->GetMesh()->DoesSocketExist(TEXT("weapon_l")));
        for(const auto Family:{EICWeaponFamily::Bow,EICWeaponFamily::Staff,EICWeaponFamily::Wand})
        {
            for(int32 I=0;I<6&&F.ASC->GetEquippedWeaponFamily()!=Family;++I)F.Player->Inventory->CycleWeapon();
            // A distant weapon tip must not become the source of spell or arrow.
            auto* Weapon=F.World->SpawnActor<AICWeaponActor>();Weapon->SetActorLocation(FVector(0,0,800));
            F.Player->EquippedWeaponActor=Weapon;
            F.Player->Camera->SetWorldLocationAndRotation(ViewLocation,Family == EICWeaponFamily::Bow ? FRotator(-45,90,0) : FRotator::ZeroRotator);
            const float Before=Target->GetICAbilitySystem()->Capture().HP;
            const auto Action=F.ASC->RequestAction(TEXT("Attack"),NAME_None,Selected);
            TestTrue(TEXT("Normal attack accepts an off-centre selected target"),Action.bSuccess);
            TestTrue(TEXT("Body faces the camera instead of the off-centre enemy"),FMath::Abs(F.Player->GetActorRotation().Yaw)<.1);
            F.Player->Camera->SetWorldRotation((AimCentre-ViewLocation).Rotation());
            TestTrue(TEXT("Release after moving the camera"),F.ASC->NotifyCombatEvent(Action.ActionID,TEXT("AN_ProjectileFire"),0));
            AICProjectile* Shot=nullptr;for(TActorIterator<AICProjectile> It(F.World);It;++It)if(!It->IsActorBeingDestroyed())Shot=*It;
            if(!TestNotNull(TEXT("The normal attack produces a shot"),Shot))return false;
            auto* Movement=Shot->FindComponentByClass<UProjectileMovementComponent>();
            const FVector Palm=F.Player->GetMesh()->GetSocketLocation(TEXT("weapon_l"));
            AddInfo(FString::Printf(TEXT("Aim %s/%d: Camera=%s Forward=%s Source=%s Velocity=%s Target=%s Controller=%s"),*Gender,int32(Family),
                *F.Player->Camera->GetComponentLocation().ToString(),*F.Player->Camera->GetForwardVector().ToString(),
                *Shot->GetActorLocation().ToString(),*Movement->Velocity.ToString(),*Target->GetActorLocation().ToString(),*GetNameSafe(F.Player->GetController())));
            TestTrue(TEXT("Projectile starts within 9cm of the animated hand"),FVector::Distance(Shot->GetActorLocation(),Palm)<9);
            TestTrue(TEXT("Projectile does not start at the weapon tip"),FVector::Distance(Shot->GetActorLocation(),Weapon->GetMuzzleLocation())>300);
            if (Family == EICWeaponFamily::Bow) TestTrue(TEXT("Arrow flies horizontally despite camera motion"),Movement->Velocity.GetSafeNormal().Equals(F.Player->GetActorForwardVector().GetSafeNormal2D(), .001));
            else TestTrue(TEXT("Shot converges on the elevated screen-centre target"),FVector::DotProduct(Movement->Velocity.GetSafeNormal(),(AimCentre-Shot->GetActorLocation()).GetSafeNormal())>.999);
            for(int32 I=0;I<120&&!Shot->IsActorBeingDestroyed();++I)
            {Shot->Tick(.01f);if(!Shot->IsActorBeingDestroyed())Movement->TickComponent(.01f,LEVELTICK_All,nullptr);}
            if (Family == EICWeaponFamily::Bow) TestEqual(TEXT("Horizontal arrow misses elevated target"),Target->GetICAbilitySystem()->Capture().HP,Before);
            else TestTrue(TEXT("The enemy under the crosshair takes damage"),Target->GetICAbilitySystem()->Capture().HP<Before);
            TestEqual(TEXT("Off-centre selected enemy is not auto-hit"),Selected->GetICAbilitySystem()->Capture().HP,SelectedBefore);
            Shot->Destroy();F.ASC->CancelAction();F.Step(1.);
            F.Player->EquippedWeaponActor=nullptr;Weapon->Destroy();
        }
    }
    Target->Destroy();Selected->Destroy();
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICAtlasStarterSkillCheck,"IC.GAS.AtlasStarterSkills",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICAtlasStarterSkillCheck::RunTest(const FString&)
{
    auto* SkillTable=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_Skill.DT_IC_Skill"));
    auto* EffectTable=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_SkillEffect.DT_IC_SkillEffect"));
    auto* StatusTable=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_StatusEffect.DT_IC_StatusEffect"));
    if(!TestNotNull(TEXT("Gameplay skill table"),SkillTable)||!TestNotNull(TEXT("Effect table"),EffectTable)||!TestNotNull(TEXT("Status table"),StatusTable))return false;
    for(const TCHAR* Code:{TEXT("09"),TEXT("11"),TEXT("12"),TEXT("13"),TEXT("10"),TEXT("24"),TEXT("22"),TEXT("25"),TEXT("26"),TEXT("27"),TEXT("29"),TEXT("30"),TEXT("31"),TEXT("34"),TEXT("35"),TEXT("36")})
    {
        const FName ID(*FString::Printf(TEXT("SKL_ATLAS_%s"),Code));
        const auto* Skill=SkillTable->FindRow<FICSkillRow>(ID,TEXT("Atlas skill test"));
        if(!TestNotNull(*FString::Printf(TEXT("%s definition"),*ID.ToString()),Skill))continue;
        if(Skill->ClassSlotIndex==1)TestTrue(TEXT("Initial skill unlock"),Skill->bInitiallyUnlocked);
        else {TestFalse(TEXT("Advanced skill starts locked"),Skill->bInitiallyUnlocked);TestFalse(TEXT("Advanced skill has predecessor"),Skill->PreviousSkillID.IsNone());TestFalse(TEXT("Advanced skill has stat requirement"),Skill->UnlockConditions.Conditions.IsEmpty());}
        TestTrue(TEXT("Skill montage exists"),Skill->Montage.LoadSynchronous()!=nullptr);
        TestTrue(TEXT("Skill icon exists"),Skill->Presentation.Icon.LoadSynchronous()!=nullptr);
        for(const auto& Hit:Skill->Hits)TestNotNull(TEXT("Hit effect exists"),EffectTable->FindRow<FICSkillEffectRow>(Hit.EffectID,TEXT("Atlas skill test")));
    }
    const auto* Slow=StatusTable->FindRow<FICStatusEffectRow>(TEXT("STE_ATLAS_SLOW_11"),TEXT("Atlas skill test"));
    if(TestNotNull(TEXT("Slow status exists"),Slow))
    {TestTrue(TEXT("Slow is harmful"),Slow->bHarmful);TestTrue(TEXT("Slow icon exists"),Slow->Presentation.Icon.LoadSynchronous()!=nullptr);}
    for(const TCHAR* Code:{TEXT("10"),TEXT("22"),TEXT("26"),TEXT("29"),TEXT("30"),TEXT("35"),TEXT("36")})
    {
        const auto* Status=StatusTable->FindRow<FICStatusEffectRow>(*FString::Printf(TEXT("STE_ATLAS_%s"),Code),TEXT("Atlas status test"));
        if(TestNotNull(TEXT("Advanced status exists"),Status))
        {TestTrue(TEXT("Advanced status icon exists"),Status->Presentation.Icon.LoadSynchronous()!=nullptr);if(Status->bHarmful)TestTrue(TEXT("Harmful status is removed by sleep"),Status->bRemovedByLivingTargetSleep);}
    }
    const auto* Heal=SkillTable->FindRow<FICSkillRow>(TEXT("SKL_ATLAS_13"),TEXT("Atlas skill test"));
    const auto* HealEffect=EffectTable->FindRow<FICSkillEffectRow>(TEXT("SFE_ATLAS_13"),TEXT("Atlas skill test"));
    if(!Heal||!HealEffect)return false;
    FGASFixture F;FICSkillRow RuntimeSkill=*Heal;RuntimeSkill.bRequiresEquippedWeapon=false;
    F.Skills->AddRow(RuntimeSkill.ID,RuntimeSkill);F.Table<FICSkillEffectRow>(EICDefinitionType::SkillEffect,{*HealEffect});
    const auto* SwordBase=SkillTable->FindRow<FICSkillRow>(TEXT("SKL_ATLAS_09"),TEXT("Atlas unlock test"));
    const auto* SwordAdvanced=SkillTable->FindRow<FICSkillRow>(TEXT("SKL_ATLAS_10"),TEXT("Atlas unlock test"));
    if(!TestNotNull(TEXT("Base sword skill"),SwordBase)||!TestNotNull(TEXT("Advanced sword skill"),SwordAdvanced))return false;
    F.Skills->AddRow(SwordBase->ID,*SwordBase);F.Skills->AddRow(SwordAdvanced->ID,*SwordAdvanced);
    auto* Near=F.World->SpawnActor<AICNPCBase>(F.Player->GetActorLocation()+FVector(100,0,0),FRotator::ZeroRotator);
    auto* Far=F.World->SpawnActor<AICNPCBase>(F.Player->GetActorLocation()+FVector(1000,0,0),FRotator::ZeroRotator);
    if(!TestNotNull(TEXT("Nearby companion"),Near)||!TestNotNull(TEXT("Distant companion"),Far))return false;
    for(auto* Member:{Near,Far})
    {
        Member->EnableCombat(true,false);FICCharacterState Companion;Companion.CharacterId=Member->GetFName();
        Companion.Kind=EICCharacterKind::Recruitable;Companion.Mode=EICCharacterMode::Companion;Companion.PartySlot=Member==Near?0:1;Companion.HP=25;Companion.MaxHP=100;
        TestTrue(TEXT("Companion state restored"),Member->GetICAbilitySystem()->Restore(Companion));
    }
    auto Vitals=F.ASC->Capture();Vitals.HP=25;Vitals.MP=100;F.ASC->Restore(Vitals);
    TestTrue(TEXT("Atlas starter skill unlocks automatically"),F.ASC->Capture().UnlockedSkillIDs.Contains(RuntimeSkill.ID));
    TestFalse(TEXT("Advanced skill remains locked below requirement"),F.ASC->Capture().UnlockedSkillIDs.Contains(SwordAdvanced->ID));
    auto AdvancedStats=F.ASC->Capture().MainStats;AdvancedStats.STR=5;F.ASC->SetBaseStats(AdvancedStats);
    TestTrue(TEXT("Advanced skill unlocks at the specified base stat"),F.ASC->Capture().UnlockedSkillIDs.Contains(SwordAdvanced->ID));
    const auto Action=F.ASC->RequestAction(TEXT("Skill"),RuntimeSkill.ID,F.Player);
    if(TestTrue(TEXT("Atlas heal starts through GAS"),Action.bSuccess))
    {
        F.Step(.7);
        TestTrue(TEXT("Atlas heal restores HP"),F.ASC->Capture().HP>25);
        TestTrue(TEXT("Atlas heal reaches nearby party member"),Near->GetICAbilitySystem()->Capture().HP>25);
        TestEqual(TEXT("Atlas heal does not reach distant party member"),Far->GetICAbilitySystem()->Capture().HP,25.f);
        TestEqual(TEXT("Atlas heal pays MP at commit"),F.ASC->Capture().MP,80.f);
        TestTrue(TEXT("Atlas heal starts cooldown"),F.ASC->GetSkillCooldownRemaining(RuntimeSkill.ID)>0);
    }
    Near->Destroy();Far->Destroy();
    const auto* ArrowEffect=EffectTable->FindRow<FICSkillEffectRow>(TEXT("SFE_ATLAS_11"),TEXT("Atlas skill test"));
    if(Slow&&ArrowEffect)
    {
        F.Status->AddRow(Slow->ID,*Slow);
        auto* Enemy=F.World->SpawnActor<AICEnemyBase>(F.Player->GetActorLocation()+FVector(95,0,0),FRotator::ZeroRotator);
        if(TestNotNull(TEXT("Enemy target"),Enemy))
        {
            Enemy->Tags.Add(TEXT("IC.Enemy"));Enemy->EnableCombat(false,false);
            auto* Target=Enemy->GetICAbilitySystem();Target->SetCombatBase(1000,0,1,1,0,260,1,0,1);
            FICCharacterState EnemyState;EnemyState.CharacterId=TEXT("ATLAS_TARGET");EnemyState.Kind=EICCharacterKind::Background;EnemyState.MaxHP=EnemyState.HP=1000;
            Target->Restore(EnemyState);FICAttackCapture Attack;Attack.Magnitude=50;
            const float SpeedBefore=Target->GetNumericAttribute(UICCombatAttributeSet::GetMoveSpeedAttribute());
            TestTrue(TEXT("Arrow effect applies"),F.ASC->ExecuteEffect(*ArrowEffect,Target,&Attack));
            TestTrue(TEXT("Arrow effect damages enemy"),Target->Capture().HP<1000);
            TestTrue(TEXT("Arrow applies the authored slow"),Target->Capture().Combat.Effects.ContainsByPredicate([&](const auto& Active){return Active.EffectID==Slow->ID;}));
            TestTrue(TEXT("Slow reduces actual movement speed by 15 percent"),FMath::IsNearlyEqual(Target->GetNumericAttribute(UICCombatAttributeSet::GetMoveSpeedAttribute()),SpeedBefore*.85f,.01f));
            const auto* Burn=StatusTable->FindRow<FICStatusEffectRow>(TEXT("STE_ATLAS_29"),TEXT("Atlas burn test"));
            const auto* Fire=EffectTable->FindRow<FICSkillEffectRow>(TEXT("SFE_ATLAS_29_1"),TEXT("Atlas burn test"));
            if(TestNotNull(TEXT("Burn status"),Burn)&&TestNotNull(TEXT("Fire effect"),Fire))
            {
                F.Status->AddRow(Burn->ID,*Burn);const float BeforeFire=Target->Capture().HP;
                TestTrue(TEXT("Fire applies to an enemy"),F.ASC->ExecuteEffect(*Fire,Target,&Attack));
                TestTrue(TEXT("Fire deals damage"),Target->Capture().HP<BeforeFire);
                TestTrue(TEXT("Fire attaches the burn"),Target->Capture().Combat.Effects.ContainsByPredicate([&](const auto& Active){return Active.EffectID==Burn->ID;}));
            }
            Enemy->Destroy();
        }
    }
    const auto* Shield=StatusTable->FindRow<FICStatusEffectRow>(TEXT("STE_ATLAS_36"),TEXT("Atlas shield test"));
    const auto* Ward=EffectTable->FindRow<FICSkillEffectRow>(TEXT("SFE_ATLAS_36_1"),TEXT("Atlas shield test"));
    if(TestNotNull(TEXT("Shield status"),Shield)&&TestNotNull(TEXT("Ward effect"),Ward))
    {
        F.Status->AddRow(Shield->ID,*Shield);
        TestTrue(TEXT("Ward applies"),F.ASC->ExecuteEffect(*Ward,F.ASC));
        TestTrue(TEXT("Ward produces a nonzero shield"),F.ASC->Capture().Combat.Effects.ContainsByPredicate([&](const auto& Active){return Active.EffectID==Shield->ID&&Active.RemainingShield>0;}));
    }
    return !HasAnyErrors();
}
#endif
