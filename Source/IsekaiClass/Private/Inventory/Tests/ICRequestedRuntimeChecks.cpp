// 사용자가 요청한 가방·장비 관련 플레이 동작을 실제 코드로 검증합니다.
// 데이터 등록 여부뿐 아니라 플레이에서 기능이 이어지는지 확인하는 자동 테스트입니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "NPC/Character/ICNPCBase.h"
#include "Inventory/Actors/ICDroppedItem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Time/ICTimeSubsystem.h"
#include "Save/ICSaveSubsystem.h"
namespace
{
struct FRequestedSession
{
    UGameInstance* GI=NewObject<UGameInstance>(GEngine);UWorld* World;
    UICDefinitionSubsystem* D;UICWorldStateSubsystem* State;UICTimeSubsystem* Time;
    AICPlayerController* PC;AICPlayerCharacter* Pawn;bool Ready=false;
    FRequestedSession()
    {
        GI->InitializeStandalone();World=GI->GetWorld();World->InitializeActorsForPlay(FURL(),false);
        D=GI->GetSubsystem<UICDefinitionSubsystem>();State=GI->GetSubsystem<UICWorldStateSubsystem>();Time=GI->GetSubsystem<UICTimeSubsystem>();
        auto* Saves=GI->GetSubsystem<UICSaveSubsystem>();Saves->ConfigureServices(State,Time,TEXT("IC_Test_Requested_")+FGuid::NewGuid().ToString(EGuidFormats::Digits));Saves->AutoSaveHealthThreshold=1.f;Saves->SetAutoSaveSuspended(true);
        auto* Bag=NewObject<UICInventoryComponent>(GI);Bag->BeginStaging(D,0);
        FICWorldState W;W.bPlayerCreated=true;W.PlayerName=TEXT("검증");W.FirstSkill=TEXT("SKL_NPC_R01_002");W.Inventory=Bag->GetSnapshot();
        FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;P.MainStats.STR=P.MainStats.DEX=P.MainStats.INT=P.MainStats.CON=P.MainStats.LUK=10;W.Characters.Add(P.CharacterId,P);
        Ready=State->RestoreState(W);PC=World->SpawnActor<AICPlayerController>();Pawn=World->SpawnActor<AICPlayerCharacter>();Pawn->EnableCombat(true,true);PC->Possess(Pawn);PC->bCreated=true;PC->Menu.Empty();Ready&=Pawn->InitializeState(P.CharacterId);Pawn->Inventory->BindWorldState(State);
        Time->SetRunning(true);Time->SetMenuPaused(false);
    }
    ~FRequestedSession(){Pawn->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);}
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICRequestedDropCheck,"IC.Requested.MonsterOverflowPickupExpiry",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICRequestedDropCheck::RunTest(const FString&)
{
    FRequestedSession F;FICDefinitionResult R;
    if(!TestTrue(TEXT("Valid isolated player session"),F.Ready))return false;
    const auto* Rules=F.D->Find<FICInventorySettingsRow>(TEXT("CFG_INVENTORY_001"),R);
    const auto* Monster=F.D->Find<FICMonsterRow>(TEXT("MON_R01_001"),R);
    if(!TestTrue(TEXT("Published inventory and monster DT resolve"),Rules&&Monster))return false;
    TestEqual(TEXT("Published lifetime is 600 active play seconds"),Rules->DropLifetimePlaySeconds,600.);
    auto* Full=NewObject<UICInventoryComponent>(F.GI);Full->BeginStaging(F.D,0);
    const auto* Filler=F.D->Find<FICItemRow>(TEXT("ITM_R01_PLANT_01"),R);
    if(!TestNotNull(TEXT("Real filler item"),Filler))return false;
    TestTrue(TEXT("Fill the actual 40-slot bag"),Full->AddItem(Filler->ID,Full->GetSnapshot().Bag.Slots.Num()*Filler->StackLimit,false));
    TestTrue(TEXT("Apply full player bag"),F.Pawn->Inventory->ApplySnapshot(Full->GetSnapshot()));F.State->FlushParticipants();
    auto Candidate=F.State->ExportState();const FName Key(TEXT("CHECK_MONSTER_OVERFLOW"));auto& Slot=Candidate.SpawnSlots.Add(Key);
    Slot.SpawnerID=TEXT("SPN_FIELD_R01_001");Slot.SlotIndex=0;Slot.MonsterID=Monster->ID;Slot.IncarnationID=FGuid::NewGuid();Slot.Position=FVector(10,20,0);Slot.bDefeated=true;Slot.HP=0;Slot.MaxHP=Monster->CombatStats.MaxHP;Slot.bRewardPending=true;
    FString Why;const auto FullState=Candidate;bool Prepared=false;
    // This monster's material drop is probabilistic; find a successful real roll without altering its DT.
    for(int32 Attempt=0;Attempt<100&&Candidate.Drops.IsEmpty();++Attempt)
    {Candidate=FullState;Candidate.SpawnSlots.FindChecked(Key).IncarnationID=FGuid::NewGuid();Prepared=FICRewardService::PrepareMonsterDefeat(Candidate,Key,*Monster,F.D,0,Why);if(!Prepared)break;}
    TestTrue(TEXT("Actual monster reward accepts a full bag"),Prepared);
    if(!TestTrue(TEXT("Overflow is retained on the ground"),!Candidate.Drops.IsEmpty()))return false;
    // The isolated world bypasses the title screen. Bind the production controller's
    // normal drop notification, exactly as TryInitializeGameplay does in a real session.
    F.State->OnDropsChanged.AddUniqueDynamic(F.PC,&AICPlayerController::SynchronizeDrops);
    TestTrue(TEXT("Actual reward commit"),F.State->CommitGameplayTransaction(Candidate,FGuid::NewGuid()));
    AICDroppedItem* Drop=nullptr;for(TActorIterator<AICDroppedItem> It(F.World);It;++It){Drop=*It;break;}
    if(!TestNotNull(TEXT("Controller spawns a real drop actor from the saved record"),Drop))return false;
    AddInfo(FString::Printf(TEXT("Actual drop mesh: %s; contents: %d stacks"),*GetPathNameSafe(Drop->Mesh->GetStaticMesh()),Candidate.Drops[0].Contents.Num()));
    TestTrue(TEXT("Overflow uses the wooden chest, never item cubes"),Drop->Mesh->GetStaticMesh()&&Drop->Mesh->GetStaticMesh()->GetName()==TEXT("SM_Farm_Chest_01"));
    if(UStaticMesh* Mesh=Drop->Mesh->GetStaticMesh())
    {
        const FVector Size=Mesh->GetBoundingBox().GetSize()*Drop->Mesh->GetComponentScale();
        TestTrue(TEXT("Overflow chest is 45 cm wide"),FMath::IsNearlyEqual(FMath::Max(Size.X,Size.Y),45.,.1));
    }
    F.Pawn->SetActorLocation(Drop->GetActorLocation());Drop->TryPickup(F.PC);TestFalse(TEXT("Full bag pickup keeps the drop"),F.State->ExportState().Drops.IsEmpty());
    F.Time->SetMenuPaused(true);F.Time->AdvanceClock(800,false);TestEqual(TEXT("Menu pause does not age the drop"),F.Time->GetClock().PlaySecond,0.);
    F.Time->SetMenuPaused(false);F.Time->JumpGameMinutes(1440);Drop->Tick(.25);TestFalse(TEXT("Sleeping a game day does not expire it"),F.State->ExportState().Drops.IsEmpty());
    F.Time->AdvanceClock(599,false);Drop->Tick(.25);TestFalse(TEXT("Still present at 599 active seconds"),F.State->ExportState().Drops.IsEmpty());
    F.Time->AdvanceClock(1,false);Drop->Tick(.25);TestTrue(TEXT("Expires at 600 active seconds"),F.State->ExportState().Drops.IsEmpty());TestTrue(TEXT("Expired actor removed"),Drop->IsActorBeingDestroyed());
    Candidate.Drops[0].CreatedPlaySecond=F.Time->GetClock().PlaySecond;
    TestTrue(TEXT("Restore an unexpired pickup record"),F.State->RestoreState(Candidate));
    F.PC->SynchronizeDrops();
    Drop=nullptr;for(TActorIterator<AICDroppedItem> It(F.World);It;++It)if(!It->IsActorBeingDestroyed()){Drop=*It;break;}
    if(TestNotNull(TEXT("Restored drop actor"),Drop))
    {
        auto Room=Full->GetSnapshot();for(auto& Item:Room.Bag.Slots)Item={};F.Pawn->Inventory->ApplySnapshot(Room);
        F.Pawn->SetActorLocation(Drop->GetActorLocation());Drop->TryPickup(F.PC);TestTrue(TEXT("Freed bag space recovers the whole drop"),F.State->ExportState().Drops.IsEmpty());
    }
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICRequestedPetIdentityCheck,"IC.Requested.PetSpeciesIdentity",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICRequestedPetIdentityCheck::RunTest(const FString&)
{
    FRequestedSession F;auto* C=F.GI->GetSubsystem<UICCodexSubsystem>();TMap<int32,FName> Seen;
    if(!TestTrue(TEXT("Valid isolated player session"),F.Ready))return false;
    for(const auto* Row:C->PetSpecies())
    {
        if(const auto* Prior=Seen.Find(Row->PetCodexIndex))AddError(FString::Printf(TEXT("Pet species index %d is shared by %s and %s"),Row->PetCodexIndex,*Prior->ToString(),*Row->ID.ToString()));
        else Seen.Add(Row->PetCodexIndex,Row->ID);
    }
    const auto* First=C->FindPet(0);TestTrue(TEXT("R01 seed dragon essence resolves to the R01 seed dragon"),First&&First->ID==TEXT("MON_R01_001"));
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICRequestedPetCombatCheck,"IC.Requested.PetPlayerAndCompanionCombat",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICRequestedPetCombatCheck::RunTest(const FString&)
{
    FRequestedSession F;auto* C=F.GI->GetSubsystem<UICCodexSubsystem>();auto* P=F.GI->GetSubsystem<UICPetActivitySubsystem>();
    if(!TestTrue(TEXT("Valid isolated player session"),F.Ready))return false;
    F.State->EnsureCharacter(TEXT("NPC_R01_002"),EICCharacterKind::Recruitable);F.State->SetAffinity(TEXT("NPC_R01_002"),300);F.State->SetPartySlot(TEXT("NPC_R01_002"),0);
    auto* NPC=F.World->SpawnActor<AICNPCBase>();NPC->EnableCombat(true,false);TestTrue(TEXT("Live companion initializes from current state"),NPC->InitializeState(TEXT("NPC_R01_002")));
    auto W=F.State->ExportState();int32 PetID=1000;
    for(FName Monster:{FName(TEXT("MON_R01_001")),FName(TEXT("MON_R01_002")),FName(TEXT("MON_R01_003"))})
    {FICPetIndividual I;I.Monster=I.ColorSource=I.FaceSource=Monster;I.Name=Monster.ToString();I.bAtlasPermanent=true;W.Codex.Individuals.Add(PetID++,I);}
    W.Codex.NextIndividualID=1003;TestTrue(TEXT("Restore three owned pets from real templates"),F.State->RestoreState(W));
    const TArray<EICStat> Stats={EICStat::STR,EICStat::DEX,EICStat::INT,EICStat::CON,EICStat::LUK,EICStat::PhysicalAttack,EICStat::MagicAttack,EICStat::MaxHP,EICStat::Defense,EICStat::CriticalChance};
    auto* Target=F.World->SpawnActor<AICPlayerCharacter>();Target->EnableCombat(true,true);auto TargetState=F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId());TargetState.CharacterId=TEXT("CHECK_TARGET");TargetState.MainStats.CON=100;TargetState.HP=100;Target->GetICAbilitySystem()->Restore(TargetState);
    for(AICCharacterBase* Character:{static_cast<AICCharacterBase*>(F.Pawn),static_cast<AICCharacterBase*>(NPC)})
    {
        auto* ASC=Character->GetICAbilitySystem();const FName ID=ASC->Capture().CharacterId;TMap<EICStat,double> Before;for(auto Stat:Stats)Before.Add(Stat,ASC->Stat(Stat));
        auto Hit=[&](bool Heal){auto* T=Target->GetICAbilitySystem();T->SetVitals(Heal?10:T->Stat(EICStat::MaxHP),100,100);const double HP=T->Capture().HP;FICSkillEffectRow E;E.Kind=Heal?EICSkillEffectKind::Heal:EICSkillEffectKind::Damage;E.Magnitude.SourceStat=Heal?EICStat::MagicAttack:EICStat::PhysicalAttack;E.Magnitude.Coefficient=1;E.bCanCritical=E.bCanBeGuarded=E.bCanBeAutoDodged=false;ASC->ExecuteEffect(E,T);return FMath::Abs(T->Capture().HP-HP);};
        const double BaseDamage=Hit(false),BaseHeal=Hit(true);
        for(int32 Index=1000;Index<1003;++Index)
        {
            TestTrue(TEXT("Equip owned pet through the actual menu service"),C->EquipPet(Index,ID));
            const auto* Row=C->FindPet(Index);if(!TestNotNull(TEXT("Individual has resolved pet stats"),Row))continue;
            bool Strength=false,Intelligence=false;
            for(const auto& Buff:Row->PetBuffs)
            {TestEqual(TEXT("Pet main stat is reflected immediately, once"),ASC->Stat(Buff.Stat),FMath::RoundToDouble((Before.FindRef(Buff.Stat)+Buff.Flat)*(1+Buff.Percent)));Strength|=Buff.Stat==EICStat::STR;Intelligence|=Buff.Stat==EICStat::INT;}
            const double Damage=Hit(false),Heal=Hit(true);
            if(Strength)TestTrue(TEXT("Pet STR raises actual applied attack damage"),Damage>BaseDamage);
            if(Intelligence)TestTrue(TEXT("Pet INT raises actual applied healing"),Heal>BaseHeal);
            AddInfo(FString::Printf(TEXT("%s + %s: STR %.0f->%.0f INT %.0f->%.0f HPmax %.0f->%.0f damage %.0f->%.0f heal %.0f->%.0f"),*ID.ToString(),*Row->ID.ToString(),Before[EICStat::STR],ASC->Stat(EICStat::STR),Before[EICStat::INT],ASC->Stat(EICStat::INT),Before[EICStat::MaxHP],ASC->Stat(EICStat::MaxHP),BaseDamage,Damage,BaseHeal,Heal));
            TestTrue(TEXT("Unequip through actual menu service"),C->UnequipPet(ID));for(auto Stat:Stats)TestEqual(TEXT("Unequip restores original stats"),ASC->Stat(Stat),Before[Stat]);
        }
        C->EquipPet(1000,ID);C->EquipPet(1001,ID);C->UnequipPet(ID);for(auto Stat:Stats)TestEqual(TEXT("Swapping pets leaves no stacked bonus"),ASC->Stat(Stat),Before[Stat]);
    }
    Target->ReleaseForLoad();NPC->ReleaseForLoad();return !HasAnyErrors();
}
#endif
