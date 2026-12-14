// 캠페인에서 사용하는 스킬 정의와 실제 에셋의 연결을 검증합니다.
// 테스트가 기술 데이터와 적용 대상을 확인해 잘못된 ID나 누락된 연출 연결을 찾습니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/Cues/ICCombatCueNotify.h"
#include "Combat/Actors/ICProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Life/Production/ICLifeSkillBonuses.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCampaignSkillCheck,"IC.Campaign.Skill85RealAbilities",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCampaignSkillCheck::RunTest(const FString&)
{
    // Preload cue classes before the synchronous test steps, so visual callbacks
    // cannot outlive this temporary world while waiting for async asset loading.
    for(const TCHAR* Path:{TEXT("/Game/IsekaiClass/Combat/GAS/Cues/GC_IC_Combat_Cast.GC_IC_Combat_Cast_C"),
                           TEXT("/Game/IsekaiClass/Combat/GAS/Cues/GC_IC_Combat_Impact.GC_IC_Combat_Impact_C")})
        if(!TestNotNull(TEXT("Gameplay cue class"),LoadClass<UICCombatCueNotify>(nullptr,Path)))return false;
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto* Source=LoadObject<UICDefinitionCatalog>(nullptr,TEXT("/Game/IsekaiClass/Data/DataAsset/DA_IC_DefinitionCatalog"));
    if(!TestNotNull(TEXT("Catalog"),Source))return false;
    auto* Catalog=NewObject<UICDefinitionCatalog>(GI);Catalog->Tables=Source->Tables;
    const FString Root=TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/CampaignTables");
    TArray<FString> Files;IFileManager::Get().FindFilesRecursive(Files,*Root,TEXT("*.csv"),true,false);
    TMap<FString,FString> Staged;for(const auto& File:Files)Staged.Add(FPaths::GetBaseFilename(File),File);
    for(auto& B:Catalog->Tables)
    {
        auto* Original=B.Table.LoadSynchronous();if(!Original)continue;
        if(const FString* File=Staged.Find(Original->GetName()))
        {
            FString CSV;FFileHelper::LoadFileToString(CSV,**File);auto* T=NewObject<UDataTable>(GI);T->RowStruct=B.RowStruct;
            for(const auto& Error:T->CreateTableFromCSVString(CSV))AddError(Original->GetName()+TEXT(": ")+Error);
            B.Table=T;
        }
    }
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();D->ConfigureCatalog(Catalog);
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
    World->InitializeActorsForPlay(FURL(),false);
    auto* Player=World->SpawnActor<AICPlayerCharacter>();Player->EnableCombat(true,true);auto* ASC=Player->GetICAbilitySystem();
    auto* Enemy=World->SpawnActor<AICEnemyBase>();Enemy->Tags.Add(TEXT("IC.Enemy"));Enemy->EnableCombat(false,false);
    auto* Target=Enemy->GetICAbilitySystem();Target->SetCombatBase(10000000,0,1,1,0,260,1,0,1);
    Time->SetRunning(true);Time->SetMenuPaused(false);
    auto Step=[&](double Seconds)
    {
        const int32 Frames=FMath::CeilToInt(Seconds/.01);const double Dt=Seconds/Frames;
        for(int32 I=0;I<Frames;++I)
        {
            Time->AdvanceClock(Dt,false);ASC->TickComponent(Dt,LEVELTICK_All,nullptr);Target->TickComponent(Dt,LEVELTICK_All,nullptr);
            for(TActorIterator<AICProjectile> It(World);It;++It)if(!It->IsActorBeingDestroyed())
            {It->Tick(Dt);if(!It->IsActorBeingDestroyed())if(auto* Move=It->FindComponentByClass<UProjectileMovementComponent>())Move->TickComponent(Dt,LEVELTICK_All,nullptr);}
        }
    };
    TArray<FName> IDs;D->GetDefinitionIDs(EICDefinitionType::Skill,IDs);IDs.Sort(FNameLexicalLess());
    int32 Count=0;TArray<FString> Audit;
    for(FName ID:IDs)
    {
        FICDefinitionResult Lookup;const auto* Skill=D->Find<FICSkillRow>(ID,Lookup);
        if(!Skill||Skill->OwnerType!=EICSkillOwner::RecruitUnique)continue;
        ++Count;const FString Label=ID.ToString();
        const auto* First=Skill->Hits.IsEmpty()?nullptr:D->Find<FICSkillEffectRow>(Skill->Hits[0].EffectID,Lookup);
        if(!TestNotNull(Label+TEXT(" effect"),First))continue;
        ASC->CancelAction();ASC->ResetExecutionForLoad();
        for(TActorIterator<AICProjectile> It(World);It;++It)It->Destroy();
        auto* Bag=NewObject<UICInventoryComponent>(GI);Bag->BeginStaging(D,0);
        const TCHAR* Family=Skill->RequiredWeaponFamily==EICWeaponFamily::Sword?TEXT("SWORD"):Skill->RequiredWeaponFamily==EICWeaponFamily::Bow?TEXT("BOW"):Skill->RequiredWeaponFamily==EICWeaponFamily::Staff?TEXT("STAFF"):TEXT("WAND");
        const auto* Gear=D->Find<FICEquipmentRow>(FName(*FString::Printf(TEXT("EQU_WPN_%s_001"),Family)),Lookup);
        if(!TestNotNull(Label+TEXT(" weapon"),Gear))continue;
        if(!TestTrue(Label+TEXT(" equip actual weapon"),Bag->AddItem(Gear->ItemID,1,false)&&Bag->Equip(0)))continue;
        FICWorldState W;W.bPlayerCreated=true;W.PlayerName=TEXT("스킬 실행 검증");W.FirstSkill=ID;W.Inventory=Bag->GetSnapshot();
        FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;
        P.MainStats.STR=100;P.MainStats.DEX=100;P.MainStats.INT=500;P.MainStats.CON=500;P.UnlockedSkillIDs.Add(ID);
        W.Characters.Add(P.CharacterId,P);
        if(!TestTrue(Label+TEXT(" state accepted"),State->RestoreState(W)))continue;
        Player->InitializeState(P.CharacterId);Player->Inventory->BindWorldState(State);Player->Inventory->ApplySnapshot(W.Inventory);
        Player->SetActorLocation(FVector(0,0,100));Player->SetActorRotation(FRotator::ZeroRotator);
        ASC->ChangeResource(TEXT("HP"),1000000);ASC->ChangeResource(TEXT("MP"),1000000);
        FICCharacterState E;E.CharacterId=TEXT("CAMPAIGN_TARGET");E.Kind=EICCharacterKind::Background;E.HP=E.MaxHP=10000000;E.MP=E.MaxMP=0;
        Target->Restore(E);Enemy->SetActorLocation(First->Kind==EICSkillEffectKind::Movement?FVector(5000,5000,100):FVector(170,0,100));
        if(First->Kind==EICSkillEffectKind::Heal)ASC->ChangeResource(TEXT("HP"),-ASC->Capture().MaxHP*.6f);
        FName Poison;
        if(First->Kind==EICSkillEffectKind::Dispel)
        {
            for(FName StatusID:First->DispellableStatusEffectIDs)
                if(const auto* S=D->Find<FICStatusEffectRow>(StatusID,Lookup);S&&S->Kind==EICStatusKind::DamageOverTime)
                    {Poison=StatusID;break;}
            if(!TestTrue(Label+TEXT(" receives dispellable poison"),!Poison.IsNone()&&ASC->ApplyStatus(Poison,Target)))continue;
        }
        const auto Before=ASC->Capture();const float BeforeEnemy=Target->Capture().HP;const FVector BeforePosition=Player->GetActorLocation();
        AICCharacterBase* Aim=Skill->Purpose==EICSkillPurpose::Attack?static_cast<AICCharacterBase*>(Enemy):Player;
        const auto Action=ASC->RequestAction(TEXT("Skill"),ID,Aim);
        if(!TestTrue(Label+TEXT(" real GAS ability starts: ")+Action.Reason,Action.bSuccess))continue;
        TestEqual(Label+TEXT(" no early MP charge"),ASC->Capture().MP,Before.MP);
        double LastContact=Skill->CastPlaySeconds;
        for(const auto& Hit:Skill->Hits)LastContact=FMath::Max(LastContact,Hit.StartOffsetPlaySeconds+(Hit.RepeatCount-1)*Hit.RepeatIntervalPlaySeconds);
        const double AuthoredDuration=LastContact+Skill->RecoveryPlaySeconds;
        TestTrue(Label+TEXT(" fast authored duration"),AuthoredDuration<=2.05);
        Step(AuthoredDuration+.06);
        TestFalse(Label+TEXT(" finishes at the authored animation duration"),ASC->GetActionID().IsValid());
        Step(.6); // Let an already released projectile reach its target.
        const auto After=ASC->Capture();
        TestTrue(Label+TEXT(" MP charged once"),FMath::IsNearlyEqual(double(After.MP),double(Before.MP-Skill->MPCost),.02));
        TestTrue(Label+TEXT(" independent cooldown committed"),ASC->GetSkillCooldownRemaining(ID)>0);
        TestFalse(Label+TEXT(" action finishes"),ASC->GetActionID().IsValid());
        if(First->Kind==EICSkillEffectKind::Damage)TestTrue(Label+TEXT(" contact or projectile damages enemy"),Target->Capture().HP<BeforeEnemy);
        if(First->Kind==EICSkillEffectKind::Heal)TestTrue(Label+TEXT(" actual HP recovered"),After.HP>Before.HP);
        if(First->Kind==EICSkillEffectKind::Dispel)TestFalse(Label+TEXT(" poison removed"),After.Combat.Effects.ContainsByPredicate([&](const auto& V){return V.EffectID==Poison;}));
        if(First->Kind==EICSkillEffectKind::Movement)TestTrue(Label+TEXT(" displacement occurs"),FVector::Dist2D(BeforePosition,Player->GetActorLocation())>First->MovementDistanceCm*.9);
        for(const auto& Hit:Skill->Hits)if(const auto* Effect=D->Find<FICSkillEffectRow>(Hit.EffectID,Lookup))for(FName StatusID:Effect->AppliedStatusEffectIDs)
        {
            const auto* Rule=D->Find<FICStatusEffectRow>(StatusID,Lookup);if(!Rule)continue;
            const auto Recipient=Rule->bHarmful?Target->Capture():ASC->Capture();
            TestTrue(Label+TEXT(" status attached: ")+StatusID.ToString(),Recipient.Combat.Effects.ContainsByPredicate([&](const auto& V){return V.EffectID==StatusID;}));
            if(Rule->Kind==EICStatusKind::DamageOverTime)
            {const float HP=Target->Capture().HP;Step(Rule->TickIntervalPlaySeconds+.02);TestTrue(Label+TEXT(" periodic tick damages"),Target->Capture().HP<HP);}
        }
        Audit.Add(FString::Printf(TEXT("%s MP %.1f->%.1f enemy %.1f->%.1f cooldown %.2f"),*Label,Before.MP,After.MP,BeforeEnemy,Target->Capture().HP,ASC->GetSkillCooldownRemaining(ID)));
    }
    TestEqual(TEXT("All 85 authored skills exercised"),Count,85);
    FFileHelper::SaveStringArrayToFile(Audit,TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/SkillExecutionAudit.txt"));
    Player->ReleaseForLoad();Enemy->Destroy();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
