// 개발·검증용 콘솔 치트의 요청을 처리합니다.
// 돈, 이름이나 ID, 아이템 등 입력을 읽어 캐릭터와 월드 상태가 검사 가능한 형태로 바뀌게 합니다.

#include "Debug/ICDebugCheatManager.h"
#include "Debug/ICLog.h"
#include "Core/Controller/ICPlayerController.h"
#include "Character/Base/ICCharacterBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/LifeNPC/ICShopSubsystem.h"
#include "Quest/ICQuestSubsystem.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "NPC/LifeObject/ICLifeObjectSubsystem.h"
#include "HAL/IConsoleManager.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Combat/ICSkillRows.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Save/ICSaveSubsystem.h"
#include "Misc/PackageName.h"
#include "TimerManager.h"
#include "Debug/ICDebugCheatText.h"

void UICDebugCheatManager::ICCreateTestPlayer()
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    if (auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController()))
        PC->Show(PC->DebugCreatePlayer() ? TEXT("테스트 플레이어 생성 및 자동 저장을 요청했습니다.") : TEXT("테스트 플레이어 생성 요청이 거부되었습니다. Output Log의 Player.Create.Rejected를 확인하세요."));
#endif
}

void UICDebugCheatManager::ICAddGameMinutes(double Minutes)
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    UE_LOG(LogICCore, Log, TEXT("[Cheat.Time] Minutes=%.2f"),Minutes);
    if (auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController()))
        PC->Show(PC->GetTime() && PC->GetTime()->JumpGameMinutes(Minutes) ? TEXT("게임 시간 점프 완료") : TEXT("0 이상의 유효한 분을 입력하세요."));
#endif
}

void UICDebugCheatManager::ICGiveItem(FName ItemId, int32 Count)
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    UE_LOG(LogICInventory, Log, TEXT("[Cheat.GiveItem] Item=%s Count=%d"),*ItemId.ToString(),Count);
    if (auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController()))
    {
        auto* Inventory = PC->GetInventory();
        if (!Inventory || !Inventory->Find(ItemId) || Count <= 0) { PC->Show(TEXT("알려진 아이템 ID와 양의 수량을 입력하세요.")); return; }
        const int32 Left = Inventory->TryAddItem(ItemId, Count);
        PC->Show(FString::Printf(TEXT("아이템 지급: 수납 %d, 잔량 %d"), Count - Left, Left));
    }
#endif
}

void UICDebugCheatManager::ICAddGameHours(double Hours)
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    const double Minutes = Hours * 60.;
    auto* Time = PC->GetTime();
    if (!FMath::IsFinite(Hours) || Hours < 0 || !FMath::IsFinite(Minutes)
        || !Time || !Time->JumpGameMinutes(Minutes))
    {
        PC->ShowLocalized(NSLOCTEXT("ICCheat", "InvalidGameHours", "0 이상의 유효한 시간을 입력하세요. 예: ICAddGameHours 2"));
        return;
    }
    UE_LOG(LogICTime, Log, TEXT("[Cheat.TimeHours] Hours=%.2f Minutes=%.2f GameMinute=%.2f"), Hours, Minutes, Time->GetClock().GameMinute);
    PC->ShowLocalized(FText::Format(NSLOCTEXT("ICCheat", "GameHoursAdded", "게임시간 {0}시간 경과"), FText::AsNumber(Hours)));
#endif
}

void UICDebugCheatManager::ICGiveStarterWeapons()
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    auto* Inventory = PC->GetInventory();
    auto* State = PC->GetWorldState();
    if (!Inventory || !Inventory->GetDefinitions() || !State || !State->ExportState().bPlayerCreated)
    {
        PC->ShowLocalized(NSLOCTEXT("ICCheat", "PlayerNotReady", "플레이어를 생성한 뒤 사용하세요."));
        return;
    }
    auto* Staging = NewObject<UICInventoryComponent>(this);
    Staging->BeginStaging(Inventory->GetDefinitions(), Inventory->CurrentClass);
    if (!Staging->ApplySnapshot(Inventory->GetSnapshot())) return;
    TArray<FICItemAmount> Weapons;
    for (const auto* ID : {TEXT("EQP_WPN_SWORD_001"), TEXT("EQP_WPN_BOW_001"), TEXT("EQP_WPN_STAFF_001"), TEXT("EQP_NEW_WAND_01")})
    {
        if (!Staging->AddItem(ID, 1, false))
        {
            PC->ShowLocalized(NSLOCTEXT("ICCheat", "StarterWeaponsNoRoom", "초보 무기 4종을 넣을 가방 공간이 부족하거나 아이템 정의를 확인할 수 없습니다."));
            return;
        }
        auto& Weapon = Weapons.AddDefaulted_GetRef(); Weapon.ItemID = ID; Weapon.Count = 1;
    }
    if (!Inventory->ApplySnapshot(Staging->GetSnapshot())) return;
    State->OnItemsReceived.Broadcast(Weapons);
    UE_LOG(LogICInventory, Log, TEXT("[Cheat.GiveStarterWeapons] Sword=1 Bow=1 Staff=1 Wand=1"));
    PC->ShowLocalized(NSLOCTEXT("ICCheat", "StarterWeaponsGranted", "초보 무기 4종 지급 완료 · 검, 활, 마법스태프, 치유완드 각 1개"));
#endif
}

void UICDebugCheatManager::ICGiveGold()
{
    GrantGold(10000);
}

void UICDebugCheatManager::ICDepositGold()
{
    GrantGold(100000);
}

void UICDebugCheatManager::GrantGold(int32 Amount)
{
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    auto* State = PC->GetWorldState();
    const FICWorldState Snapshot = State ? State->ExportState() : FICWorldState();
    if (!Snapshot.bPlayerCreated)
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatPlayerRequired")));
        return;
    }
    const int64 Total = static_cast<int64>(Snapshot.Gold) + Amount;
    if (Total > MAX_int32 || !PC->SetGold(static_cast<int32>(Total)))
    {
        PC->ShowLocalized(ICCheatText::Get(TEXT("CheatGoldLimit")));
        return;
    }
    PC->ShowLocalized(ICCheatText::Format(TEXT("CheatGoldDeposited"), Amount, Total));
    UE_LOG(LogICInventory, Log, TEXT("[Cheat.GiveGold] Added=%d Total=%d"), Amount, PC->Gold);
#endif
}

void UICDebugCheatManager::ICEquipStarterWeapons()
{
#if !UE_BUILD_SHIPPING
    auto* PC=Cast<AICPlayerController>(GetOuterAPlayerController());auto* Inventory=PC?PC->GetInventory():nullptr;
    auto* State=PC?PC->GetWorldState():nullptr;
    if(!Inventory||!State||!State->ExportState().bPlayerCreated)return;
    auto* Staging=NewObject<UICInventoryComponent>(this);Staging->BeginStaging(Inventory->GetDefinitions(),Inventory->CurrentClass);
    if(!Staging->ApplySnapshot(Inventory->GetSnapshot()))return;TArray<FICItemAmount> Received;
    for(const TCHAR* ID:{TEXT("EQP_WPN_SWORD_001"),TEXT("EQP_WPN_BOW_001"),TEXT("EQP_WPN_STAFF_001"),TEXT("EQP_NEW_WAND_01")})
    {
        if(!Staging->AddItem(ID,1,false)){PC->Show(TEXT("초보 무기 4종을 지급할 가방 공간이 부족합니다."));return;}
        FICItemAmount Amount;Amount.ItemID=ID;Amount.Count=1;Received.Add(Amount);
    }
    for(const auto& Amount:Received)
    {
        const auto Snapshot=Staging->GetSnapshot();const int32 Slot=Snapshot.Bag.Slots.IndexOfByPredicate([&](const auto& Item){return Item.ItemID==Amount.ItemID&&!Item.bLocked;});
        if(Slot==INDEX_NONE||!Staging->Equip(Slot)){PC->Show(TEXT("초보 무기 장착에 실패했습니다. 기존 인벤토리는 유지합니다."));return;}
    }
    if(!Inventory->ApplySnapshot(Staging->GetSnapshot()))return;
    State->OnItemsReceived.Broadcast(Received);PC->Show(TEXT("초보 무기 4종 지급 및 장착 완료. 우클릭으로 꺼낼 수 있습니다."));
#endif
}

void UICDebugCheatManager::ICCombatReady(int32 MainStat)
{
#if !UE_BUILD_SHIPPING
    auto* PC=Cast<AICPlayerController>(GetOuterAPlayerController());
    if(!PC||!PC->GetWorld())return;
    const int32 Value=FMath::Clamp(MainStat>0?MainStat:120,1,10000);
    FICMainStats Stats;
    Stats.STR=Value;Stats.INT=Value;Stats.CON=Value;Stats.DEX=FMath::Max(1,Value/2);Stats.LUK=FMath::Max(1,Value/3);Stats.CHA=1;
    int32 Count=0;
    for(TActorIterator<AICCharacterBase> It(PC->GetWorld());It;++It)
    {
        auto* ASC=It->GetICAbilitySystem();
        if(!ASC)continue;
        const FICCharacterState State=ASC->Capture();
        const bool bPlayer=State.Kind==EICCharacterKind::Player;
        const bool bCompanion=State.Mode==EICCharacterMode::Companion&&State.PartySlot>=0;
        if((!bPlayer&&!bCompanion)||State.IsDowned())continue;
        // 새로 만든 캐릭터는 시작 스킬 하나뿐이라, 지급 무기 계열에 맞는 스킬이 없으면 스킬 키가 막힌다.
        // 촬영용으로 동료 고유 스킬(무기 계열별 스킬)을 전부 해금해 둔다.
        if(bPlayer&&ASC->Definitions())
        {
            TArray<FName> SkillIDs;ASC->Definitions()->GetDefinitionIDs(EICDefinitionType::Skill,SkillIDs);
            FICCharacterState Unlocked=ASC->Capture();const int32 Before=Unlocked.UnlockedSkillIDs.Num();FICDefinitionResult Lookup;
            for(FName SkillID:SkillIDs)
                if(const auto* Skill=ASC->Definitions()->Find<FICSkillRow>(SkillID,Lookup);Skill&&!Skill->bDeprecated&&Skill->OwnerType==EICSkillOwner::RecruitUnique)
                    Unlocked.UnlockedSkillIDs.Add(SkillID);
            if(Unlocked.UnlockedSkillIDs.Num()!=Before){ASC->Restore(Unlocked);UE_LOG(LogTemp,Display,TEXT("[Cheat.CombatReady] Unlocked %d skills (weapon skill now %s)"),Unlocked.UnlockedSkillIDs.Num()-Before,*ASC->GetCurrentWeaponSkill().ToString());}
        }
        ASC->SetBaseStats(Stats);
        ASC->SetVitals(ASC->Stat(EICStat::MaxHP),ASC->Stat(EICStat::MaxMP),ASC->Stat(EICStat::MaxSP));
        UE_LOG(LogTemp,Display,TEXT("[Cheat.CombatReady] %s HP %.0f ATK %.0f/%.0f DEF %.0f"),*It->GetName(),
            ASC->Stat(EICStat::MaxHP),ASC->Stat(EICStat::PhysicalAttack),ASC->Stat(EICStat::MagicAttack),ASC->Stat(EICStat::Defense));
        ++Count;
    }
    PC->Show(FString::Printf(TEXT("전투 준비: %d명 능력치 %d(민첩 %d, 행운 %d) 적용, HP·MP 회복"),Count,Value,Stats.DEX,Stats.LUK));
#endif
}

void UICDebugCheatManager::ICRecruitTestParty()
{
#if !UE_BUILD_SHIPPING
    auto* PC=Cast<AICPlayerController>(GetOuterAPlayerController());auto* State=PC?PC->GetWorldState():nullptr;
    if(!State||!State->ExportState().bPlayerCreated||!State->FlushParticipants())return;
    const TArray<FName> IDs={TEXT("NPC_R01_001"),TEXT("NPC_R01_002"),TEXT("NPC_R01_003")};
    for(FName ID:IDs)if(!State->EnsureCharacter(ID,EICCharacterKind::Recruitable)){PC->Show(TEXT("NPC 정의를 확인할 수 없습니다."));return;}
    auto Next=State->ExportState();
    for(auto& Pair:Next.Characters)if(Pair.Value.PartySlot>=0&&!IDs.Contains(Pair.Key))
    {
        if(Pair.Value.IsDowned()){PC->Show(TEXT("기존 쓰러진 동료를 먼저 소생시킨 뒤 테스트 파티를 편성하세요."));return;}
        Pair.Value.PartySlot=INDEX_NONE;Pair.Value.Mode=EICCharacterMode::Scheduled;
    }
    for(int32 Index=0;Index<IDs.Num();++Index)
    {
        auto& NPC=Next.Characters.FindChecked(IDs[Index]);NPC.Affinity=300;NPC.PartySlot=Index;NPC.Mode=EICCharacterMode::Companion;
        NPC.LifeState=EICCharacterLifeState::Alive;NPC.HP=NPC.MaxHP;NPC.MP=NPC.MaxMP;
    }
    PC->Show(State->CommitGameplayTransaction(Next,FGuid::NewGuid())?TEXT("R01_01 · 02 · 03 호감도 300, 테스트 파티 3명 편성 완료"):TEXT("테스트 파티 편성에 실패했습니다."));
#endif
}

void UICDebugCheatManager::ICSetAffinity(FName NpcId, int32 Value)
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    UE_LOG(LogICWorldState, Log, TEXT("[Cheat.Affinity] NPC=%s Value=%d"),*NpcId.ToString(),Value);
    if (auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController()))
    {
        auto* State = PC->GetWorldState();
        if (!State || !UICWorldStateSubsystem::IsCharacterIdValid(NpcId) || NpcId == UICWorldStateSubsystem::PlayerId() || Value < 0 || Value > 500)
        { PC->Show(TEXT("유효한 NPC ID와 0~500 호감도를 입력하세요.")); return; }
        const int32 Serial = FCString::Atoi(*NpcId.ToString().Right(3));
        const EICCharacterKind Kind = Serial < 100 ? EICCharacterKind::Recruitable : Serial < 200 ? EICCharacterKind::Resident : EICCharacterKind::Background;
        if (Kind == EICCharacterKind::Background || !State->EnsureCharacter(NpcId, Kind) || !State->SetAffinity(NpcId, Value))
        { PC->Show(TEXT("해당 NPC 상태를 변경할 수 없습니다.")); return; }
        PC->Show(TEXT("NPC 원본 호감도 변경 완료"));
    }
#endif
}

void UICDebugCheatManager::ICAddAffinity(FName NpcId, int32 Amount)
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    auto* State = PC->GetWorldState();
    auto* Definitions = PC->GetGameInstance()
        ? PC->GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    FICNPCRow Definition;
    if (!State || !Definitions || Amount <= 0
        || !Definitions->GetNPC(NpcId, Definition).bSuccess
        || Definition.Type == EICNPCType::Background)
    {
        PC->Show(TEXT("등록된 NPC ID와 0보다 큰 호감도 증가량을 입력하세요."));
        return;
    }
    const EICCharacterKind Kind = Definition.Type == EICNPCType::Recruitable
        ? EICCharacterKind::Recruitable : EICCharacterKind::Resident;
    if (!State->EnsureCharacter(NpcId, Kind))
    {
        PC->Show(TEXT("NPC 호감도 상태를 준비할 수 없습니다."));
        return;
    }
    const auto* Character = State->GetStoredCharacter(NpcId);
    if (!Character) return;
    const int32 Previous = Character->Affinity;
    // Widen before adding so even a large console argument cannot overflow.
    const int32 Next = static_cast<int32>(FMath::Clamp<int64>(
        static_cast<int64>(Previous) + Amount, 0, 500));
    if (!State->SetAffinity(NpcId, Next))
    {
        PC->Show(TEXT("NPC 호감도 변경에 실패했습니다."));
        return;
    }
    UE_LOG(LogICWorldState, Log, TEXT("[Cheat.AddAffinity] NPC=%s Previous=%d Current=%d"),
        *NpcId.ToString(), Previous, Next);
    PC->Show(FString::Printf(TEXT("%s 호감도: %d → %d / 500"), *NpcId.ToString(), Previous, Next));
#endif
}

void UICDebugCheatManager::ICTeleport(float X, float Y, float Z)
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    UE_LOG(LogICCore, Log, TEXT("[Cheat.Teleport] X=%.2f Y=%.2f Z=%.2f"),X,Y,Z);
    if (auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController()))
    {
        if (!PC->GetPawn() || !FMath::IsFinite(X) || !FMath::IsFinite(Y) || !FMath::IsFinite(Z)) { PC->Show(TEXT("유효한 좌표를 입력하세요.")); return; }
        PC->GetPawn()->SetActorLocation(FVector(X, Y, Z)); PC->Show(TEXT("개발자 순간이동 완료"));
    }
#endif
}

#if !UE_BUILD_SHIPPING
namespace ICBossEntranceCheat
{
    // 세바로그 보스룸이 붙어 있는 오픈월드 검증 맵. GameMode Override 없이 메인 게임모드(BP_ICGameMode)로 실행된다.
    const TCHAR* MapPath=TEXT("/Game/IsekaiClass/World/Maps/L_OpenWorld_BossValidation");

    bool IsBossMap(const UWorld* World)
    {
        if(!World) return false;
        const FString Name=World->GetMapName();
        return Name.EndsWith(TEXT("L_OpenWorld_BossValidation")) || Name.EndsWith(TEXT("L_BossArena_CombatTest"));
    }

    /** 입구 앞 PlayerStart: Team6.BossEntrance → Team6.BossValidation.Start, 단독 보스맵이면 유일한 PlayerStart. */
    APlayerStart* FindEntrance(UWorld* World)
    {
        if(!IsBossMap(World)) return nullptr;
        for(const TCHAR* Tag : {TEXT("Team6.BossEntrance"),TEXT("Team6.BossValidation.Start")})
            for(TActorIterator<APlayerStart> It(World);It;++It)
                if(It->ActorHasTag(Tag)) return *It;
        if(World->GetMapName().EndsWith(TEXT("L_BossArena_CombatTest")))
            for(TActorIterator<APlayerStart> It(World);It;++It) return *It;
        return nullptr;
    }

    bool MoveToEntrance(APlayerController* PC,APlayerStart* Entrance)
    {
        APawn* Pawn=PC?PC->GetPawn():nullptr;
        if(!Pawn || !Entrance || !Pawn->TeleportTo(Entrance->GetActorLocation(),Entrance->GetActorRotation(),false,false)) return false;
        if(auto* C=Cast<ACharacter>(Pawn)) C->GetCharacterMovement()->StopMovementImmediately();
        PC->SetControlRotation(Entrance->GetActorRotation());
        if(auto* ICPC=Cast<AICPlayerController>(PC)) ICPC->Show(TEXT("보스룸 입구로 이동"));
        UE_LOG(LogICCore,Display,TEXT("[Cheat.BossEntrance] Arrived at entrance: %s"),*Entrance->GetActorLocation().ToString());
        return true;
    }

    // ICBossEntrance로 떠나기 직전 위치. ICBossReturn이 이 맵·좌표로 되돌린다.
    const TCHAR* DefaultReturnMap=TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld_WP");
    FString ReturnMap;
    FVector ReturnLocation=FVector::ZeroVector;
    FRotator ReturnRotation=FRotator::ZeroRotator;
    bool bHasReturnPoint=false;

    void ResumePlay(APlayerController* PC,const TCHAR* Log)
    {
        // 이동 전에 멈춰 둔 게임 시간·자동 저장을 일반 플레이 상태로 되돌린다(메뉴를 닫는 경로와 같은 처리).
        if(auto* ICPC=Cast<AICPlayerController>(PC); ICPC && (ICPC->Menu.IsEmpty() || ICPC->Menu==TEXT("Loading")))
        {
            ICPC->SetMenu(FString());
            UE_LOG(LogICCore,Display,TEXT("%s"),Log);
        }
    }

    void SetHeld(APawn* Pawn,bool bHold)
    {
        auto* C=Cast<ACharacter>(Pawn);
        if(!C || !C->GetCharacterMovement()) return;
        C->GetCharacterMovement()->StopMovementImmediately();
        C->GetCharacterMovement()->SetMovementMode(bHold?MOVE_None:MOVE_Walking);
    }

    bool HasFloor(UWorld* World,const FVector& Location,const AActor* Ignore)
    {
        FHitResult Hit;FCollisionQueryParams Query(TEXT("ICBossReturnFloor"),false,Ignore);
        return World->LineTraceSingleByObjectType(Hit,Location+FVector(0,0,100),Location-FVector(0,0,1500),FCollisionObjectQueryParams(ECC_WorldStatic),Query);
    }

    /**
     * 메인 맵으로 돌아간 뒤에도 게임이 마지막 저장 좌표(보스 맵 좌표)로 플레이어를 복원하므로,
     * 복원이 끝날 때까지 지켜보다가 떠나기 전 위치로 옮긴다. 월드 파티션 셀이 올라와 바닥이 잡힐 때까지는 제자리에 붙잡아 둔다.
     */
    void ScheduleReturnArrival(UGameInstance* GI)
    {
        if(!GI) return;
        TSharedRef<FTimerHandle> Handle=MakeShared<FTimerHandle>();
        TSharedRef<int32> Checks=MakeShared<int32>(0);
        TSharedRef<int32> Stable=MakeShared<int32>(0);
        GI->GetTimerManager().SetTimer(*Handle,FTimerDelegate::CreateWeakLambda(GI,[GI,Handle,Checks,Stable]()
        {
            UWorld* World=GI->GetWorld();
            APlayerController* PC=World?GI->GetFirstLocalPlayerController(World):nullptr;
            APawn* Pawn=PC?PC->GetPawn():nullptr;
            if(++(*Checks)>80)
            {
                UE_LOG(LogICCore,Warning,TEXT("[Cheat.BossReturn] Arrival timed out; use ICTeleport if the position is wrong."));
                if(Pawn) SetHeld(Pawn,false);
                if(PC) ResumePlay(PC,TEXT("[Cheat.BossReturn] Game time and autosave resumed after timeout."));
                GI->GetTimerManager().ClearTimer(*Handle);return;
            }
            if(!World || IsBossMap(World) || !World->HasBegunPlay() || !Pawn) return;

            FVector Target=ReturnLocation;FRotator Rotation=ReturnRotation;
            if(!bHasReturnPoint)
            {
                // 떠난 위치를 모르면(보스 맵에서 바로 PIE를 시작한 경우) 메인 맵의 PlayerStart로 보낸다.
                TActorIterator<APlayerStart> Start(World);
                if(!Start){SetHeld(Pawn,false);ResumePlay(PC,TEXT("[Cheat.BossReturn] No return point; position preserved."));GI->GetTimerManager().ClearTimer(*Handle);return;}
                Target=Start->GetActorLocation();Rotation=Start->GetActorRotation();
            }
            if(FVector::Dist(Pawn->GetActorLocation(),Target)>500.)
            {
                Pawn->TeleportTo(Target,Rotation,false,true);
                PC->SetControlRotation(Rotation);
                SetHeld(Pawn,true);*Stable=0;
                UE_LOG(LogICCore,Display,TEXT("[Cheat.BossReturn] Moved to return point: %s"),*Target.ToString());
                return;
            }
            if(!HasFloor(World,Pawn->GetActorLocation(),Pawn) && *Checks<60) return;
            if(++(*Stable)<4) return;
            SetHeld(Pawn,false);
            GI->GetTimerManager().ClearTimer(*Handle);
            if(auto* ICPC=Cast<AICPlayerController>(PC)) ICPC->Show(TEXT("보스 맵에서 원래 위치로 복귀"));
            ResumePlay(PC,TEXT("[Cheat.BossReturn] Arrival settled; game time and autosave resumed."));
        }),.5f,true);
    }

    /**
     * 맵 이동 뒤 메인 게임이 저장된 오픈월드 좌표로 플레이어를 복원하므로,
     * GameInstance 타이머로 도착을 지켜보다가 복원이 끝난 뒤 입구 앞으로 옮긴다.
     */
    void ScheduleArrival(UGameInstance* GI)
    {
        if(!GI) return;
        TSharedRef<FTimerHandle> Handle=MakeShared<FTimerHandle>();
        TSharedRef<int32> Checks=MakeShared<int32>(0);
        TSharedRef<int32> Stable=MakeShared<int32>(0);
        GI->GetTimerManager().SetTimer(*Handle,FTimerDelegate::CreateWeakLambda(GI,[GI,Handle,Checks,Stable]()
        {
            if(++(*Checks)>60)
            {
                UE_LOG(LogICCore,Warning,TEXT("[Cheat.BossEntrance] Arrival timed out; use ICBossEntrance again."));
                GI->GetTimerManager().ClearTimer(*Handle);return;
            }
            UWorld* World=GI->GetWorld();
            if(!IsBossMap(World) || !World->HasBegunPlay()) return;
            APlayerController* PC=GI->GetFirstLocalPlayerController(World);
            APlayerStart* Entrance=FindEntrance(World);
            if(!PC || !PC->GetPawn()) return;
            if(!Entrance) { GI->GetTimerManager().ClearTimer(*Handle);return; }
            if(FVector::Dist(PC->GetPawn()->GetActorLocation(),Entrance->GetActorLocation())>500.)
            {
                MoveToEntrance(PC,Entrance);*Stable=0;
            }
            else if(++(*Stable)>=4)
            {
                GI->GetTimerManager().ClearTimer(*Handle);
                ResumePlay(PC,TEXT("[Cheat.BossEntrance] Arrival settled; game time and autosave resumed."));
            }
        }),.5f,true);
    }

    /**
     * 메인 맵 보스룸 입구 표식. 게임 시작 위치와 섞이지 않도록 PlayerStart가 아닌 Target Point 같은 일반 액터에 태그를 단다.
     * 멀리서도 찾을 수 있게 그 액터의 Is Spatially Loaded는 꺼 둔다.
     */
    AActor* FindWorldEntrance(UWorld* World)
    {
        if(!World) return nullptr;
        for(TActorIterator<AActor> It(World);It;++It)
            if(!It->IsA<APlayerStart>() && It->ActorHasTag(TEXT("Team6.BossEntrance"))) return *It;
        return nullptr;
    }

    void SaveReturnPoint(APlayerController* PC)
    {
        APawn* Pawn=PC?PC->GetPawn():nullptr;
        if(!Pawn) return;
        ReturnMap=UWorld::RemovePIEPrefix(PC->GetWorld()->GetOutermost()->GetName());
        ReturnLocation=Pawn->GetActorLocation();
        ReturnRotation=PC->GetControlRotation();
        bHasReturnPoint=true;
        UE_LOG(LogICCore,Display,TEXT("[Cheat.BossEntrance] Return point saved: %s %s"),*ReturnMap,*ReturnLocation.ToString());
    }

    /** 같은 맵 안 순간이동. 월드 파티션 셀이 올라와 바닥이 잡힐 때까지 제자리에 붙잡아 둔다. */
    void TeleportHeld(APlayerController* PC,const FVector& Location,const FRotator& Rotation,const FString& LogTag)
    {
        APawn* Pawn=PC?PC->GetPawn():nullptr;
        UWorld* World=PC?PC->GetWorld():nullptr;
        if(!Pawn || !World) return;
        Pawn->TeleportTo(Location,Rotation,false,true);
        PC->SetControlRotation(Rotation);
        SetHeld(Pawn,true);
        TSharedRef<FTimerHandle> Handle=MakeShared<FTimerHandle>();
        TSharedRef<int32> Checks=MakeShared<int32>(0);
        TWeakObjectPtr<APawn> WeakPawn=Pawn;
        World->GetTimerManager().SetTimer(*Handle,FTimerDelegate::CreateWeakLambda(World,[World,Handle,Checks,WeakPawn,LogTag]()
        {
            APawn* Held=WeakPawn.Get();
            if(!Held){World->GetTimerManager().ClearTimer(*Handle);return;}
            const bool bFloor=HasFloor(World,Held->GetActorLocation(),Held);
            if(!bFloor && ++(*Checks)<80) return;
            SetHeld(Held,false);
            World->GetTimerManager().ClearTimer(*Handle);
            UE_LOG(LogICCore,Display,TEXT("%s In-map arrival %s (floor=%d)"),*LogTag,*Held->GetActorLocation().ToString(),bFloor?1:0);
        }),.25f,true);
    }
}
#endif

void UICDebugCheatManager::ICBossEntrance()
{
#if !UE_BUILD_SHIPPING
    auto* PC=Cast<AICPlayerController>(GetOuterAPlayerController());
    if(!PC || !PC->GetWorld()) return;
    // 메인 맵에 보스룸 입구(Team6.BossEntrance)가 배치돼 있으면 맵 이동 없이 그 자리로 간다.
    if(!ICBossEntranceCheat::IsBossMap(PC->GetWorld()))
        if(AActor* Entrance=ICBossEntranceCheat::FindWorldEntrance(PC->GetWorld()))
        {
            ICBossEntranceCheat::SaveReturnPoint(PC);
            ICBossEntranceCheat::TeleportHeld(PC,Entrance->GetActorLocation(),Entrance->GetActorRotation(),TEXT("[Cheat.BossEntrance]"));
            PC->Show(TEXT("보스룸 입구로 이동"));
            return;
        }
    if(ICBossEntranceCheat::IsBossMap(PC->GetWorld()))
    {
        if(!ICBossEntranceCheat::MoveToEntrance(PC,ICBossEntranceCheat::FindEntrance(PC->GetWorld())))
            UE_LOG(LogICCore,Warning,TEXT("[Cheat.BossEntrance] Missing entrance PlayerStart or pawn; position preserved."));
        return;
    }
    const FString Map=ICBossEntranceCheat::MapPath;
    if(!FPackageName::DoesPackageExist(Map))
    {
        UE_LOG(LogICCore,Warning,TEXT("[Cheat.BossEntrance] Missing map %s; current world preserved."),*Map);return;
    }
    ICBossEntranceCheat::SaveReturnPoint(PC);
    if(auto* State=PC->GetWorldState()) State->FlushParticipants();
    if(auto* Saves=PC->GetSaves()) Saves->SetAutoSaveSuspended(true);
    if(auto* Time=PC->GetTime()) Time->PrepareForTravel();
    ICBossEntranceCheat::ScheduleArrival(PC->GetGameInstance());
    UGameplayStatics::OpenLevel(PC,FName(*Map),true,TEXT("game=/Game/IsekaiClass/Core/GameFramework/BP_ICGameMode.BP_ICGameMode_C"));
#endif
}

void UICDebugCheatManager::ICSemiRoom(const FString& Region)
{
#if !UE_BUILD_SHIPPING
    auto* PC=Cast<AICPlayerController>(GetOuterAPlayerController());
    if(!PC || !PC->GetWorld()) return;
    // 보스 테스트 맵의 세미보스 방 입구(Team6.SemiRoom.R01 등 태그가 달린 Target Point)로 순간이동한다.
    const FName Tag(*FString::Printf(TEXT("Team6.SemiRoom.%s"),*Region.ToUpper()));
    for(TActorIterator<AActor> It(PC->GetWorld());It;++It)
        if(It->ActorHasTag(Tag))
        {
            ICBossEntranceCheat::TeleportHeld(PC,It->GetActorLocation(),It->GetActorRotation(),TEXT("[Cheat.SemiRoom]"));
            PC->Show(FString::Printf(TEXT("%s 세미보스 방으로 이동"),*Region.ToUpper()));
            return;
        }
    // 메인 오픈월드: 배치된 세미보스 15m 앞으로 간다(보스 배회 중심 좌표 기준).
    struct FSemiSpot{const TCHAR* Id;FVector Boss;};
    static const FSemiSpot Spots[]={
        {TEXT("R01"),FVector(-70213.81,584105.10,-5696.73)},
        {TEXT("R02"),FVector(-18380.55,487869.92,-4458.14)},
        {TEXT("R03"),FVector(-38003.73,399107.20,1775.54)}};
    if(UWorld::RemovePIEPrefix(PC->GetWorld()->GetOutermost()->GetName()).EndsWith(TEXT("L_NewOpenWorld_WP")))
        for(const FSemiSpot& Spot:Spots)
            if(Region.Equals(Spot.Id,ESearchCase::IgnoreCase))
            {
                const FVector At=Spot.Boss+FVector(1500,0,700);
                ICBossEntranceCheat::TeleportHeld(PC,At,FRotator(0,180,0),TEXT("[Cheat.SemiRoom]"));
                PC->Show(FString::Printf(TEXT("%s 세미보스 앞으로 이동"),*Region.ToUpper()));
                return;
            }
    PC->Show(TEXT("ICSemiRoom R01 / R02 / R03 (메인 오픈월드 또는 보스 테스트 맵)"));
#endif
}

void UICDebugCheatManager::ICBossReturn()
{
#if !UE_BUILD_SHIPPING
    auto* PC=Cast<AICPlayerController>(GetOuterAPlayerController());
    if(!PC || !PC->GetWorld()) return;
    // 같은 맵 안에서 보스룸으로 갔던 경우: 떠나기 전 위치로 순간이동만 한다.
    const FString CurrentMap=UWorld::RemovePIEPrefix(PC->GetWorld()->GetOutermost()->GetName());
    if(ICBossEntranceCheat::bHasReturnPoint && ICBossEntranceCheat::ReturnMap==CurrentMap && !ICBossEntranceCheat::IsBossMap(PC->GetWorld()))
    {
        ICBossEntranceCheat::TeleportHeld(PC,ICBossEntranceCheat::ReturnLocation,ICBossEntranceCheat::ReturnRotation,TEXT("[Cheat.BossReturn]"));
        ICBossEntranceCheat::bHasReturnPoint=false;
        PC->Show(TEXT("원래 위치로 복귀"));
        return;
    }
    if(!ICBossEntranceCheat::IsBossMap(PC->GetWorld()))
    {
        PC->Show(TEXT("돌아갈 위치가 없습니다. 먼저 ICBossEntrance로 보스룸에 가세요"));return;
    }
    const FString Map=ICBossEntranceCheat::bHasReturnPoint&&!ICBossEntranceCheat::ReturnMap.IsEmpty()
        ? ICBossEntranceCheat::ReturnMap : FString(ICBossEntranceCheat::DefaultReturnMap);
    if(!FPackageName::DoesPackageExist(Map))
    {
        UE_LOG(LogICCore,Warning,TEXT("[Cheat.BossReturn] Missing map %s; current world preserved."),*Map);return;
    }
    UE_LOG(LogICCore,Display,TEXT("[Cheat.BossReturn] Returning to %s (saved point: %d)"),*Map,ICBossEntranceCheat::bHasReturnPoint?1:0);
    if(auto* State=PC->GetWorldState()) State->FlushParticipants();
    if(auto* Saves=PC->GetSaves()) Saves->SetAutoSaveSuspended(true);
    if(auto* Time=PC->GetTime()) Time->PrepareForTravel();
    ICBossEntranceCheat::ScheduleReturnArrival(PC->GetGameInstance());
    UGameplayStatics::OpenLevel(PC,FName(*Map),true);
#endif
}

void UICDebugCheatManager::ICCompleteActiveQuests()
{
#if !UE_BUILD_SHIPPING
    if (auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController()))
    {
        UGameInstance* GameInstance = PC->GetGameInstance();
        UICQuestSubsystem* Quests = GameInstance ? GameInstance->GetSubsystem<UICQuestSubsystem>() : nullptr;
        const int32 CompletedCount = Quests ? Quests->ForceCompleteActiveQuests() : 0;
        UE_LOG(LogICWorldState, Log, TEXT("[Cheat.CompleteActiveQuests] Completed=%d"), CompletedCount);
        PC->Show(FString::Printf(TEXT("진행 중인 퀘스트 %d개 완료"), CompletedCount));
    }
#endif
}

void UICDebugCheatManager::ICInteractNearestNPC()
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC || !PC->GetPawn() || !PC->GetWorld()) return;
    AICNPCBase* Nearest = nullptr; double Best = FMath::Square(500.);
    for (TActorIterator<AICNPCBase> It(PC->GetWorld()); It; ++It)
    { const double Distance = FVector::DistSquared(It->GetActorLocation(), PC->GetPawn()->GetActorLocation()); if (Distance < Best) { Best = Distance; Nearest = *It; } }
    if (!Nearest) { PC->Show(TEXT("500cm 이내에 NPC가 없습니다.")); return; }
    const TArray<FName> Services = Nearest->GetAvailableServices();
    if (!Nearest->TryInteract(PC)) { PC->Show(TEXT("NPC가 상호작용을 거절했습니다. (쓰러짐 / 동료 모드 / 이미 상호작용 중)")); return; }
    DebugInteractingNPC = Nearest;
    const FString ServiceText = Services.Num() > 0 ? Services[0].ToString() : FString(TEXT("(없음)"));
    FString OptionText;
    for (const auto& Option : Nearest->GetInteractionOptions()) OptionText += FString::Printf(TEXT("[%s%s] "), *Option.Label.ToString(), Option.bEnabled ? TEXT("") : TEXT(" 비활성"));
    PC->Show(FString::Printf(TEXT("상호작용 시작: NPC=%s 서비스=%s\n선택지: %s"), *Nearest->GetCharacterID().ToString(), *ServiceText, *OptionText));
#endif
}

void UICDebugCheatManager::ICEndNPCInteraction()
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    if (!DebugInteractingNPC.IsValid()) { PC->Show(TEXT("진행 중인 개발용 NPC 상호작용이 없습니다.")); return; }
    DebugInteractingNPC->EndInteraction(); DebugInteractingNPC.Reset();
    PC->Show(TEXT("NPC 상호작용 종료"));
#endif
}

void UICDebugCheatManager::ICShopOffers(FName ServiceID)
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    auto* Shop = PC && PC->GetGameInstance() ? PC->GetGameInstance()->GetSubsystem<UICShopSubsystem>() : nullptr;
    if (!Shop) return;
    TArray<FICShopOffer> Offers; FString Reason;
    if (!Shop->GetOffers(ServiceID, Offers, Reason)) { PC->Show(FString::Printf(TEXT("상점 조회 실패: %s"), *Reason)); return; }
    FString Text = FString::Printf(TEXT("[%s] 판매 %d종 / 할인 %.0f%%"), *ServiceID.ToString(), Offers.Num(), Offers.Num() > 0 ? Offers[0].DiscountRatio * 100.f : 0.f);
    for (const auto& Offer : Offers) Text += FString::Printf(TEXT("\n%s 정가 %d -> %d (매입 %d)"), *Offer.ItemID.ToString(), Offer.BasePrice, Offer.FinalPrice, Offer.SellPrice);
    UE_LOG(LogICInventory, Log, TEXT("[Cheat.ShopOffers] %s"), *Text);
    PC->Show(Text);
#endif
}

void UICDebugCheatManager::ICShopBuy(FName ServiceID, FName ItemID, int32 Count)
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    auto* Shop = PC && PC->GetGameInstance() ? PC->GetGameInstance()->GetSubsystem<UICShopSubsystem>() : nullptr;
    if (!Shop) return;
    FString Reason;
    const bool bOk = Shop->Buy(PC, ServiceID, ItemID, Count, Reason);
    PC->Show(bOk ? FString::Printf(TEXT("구매 완료. 보유 골드 %d"), PC->Gold) : FString::Printf(TEXT("구매 실패: %s"), *Reason));
#endif
}

void UICDebugCheatManager::ICShopSell(FName ServiceID, FName ItemID, int32 Count)
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    auto* Shop = PC && PC->GetGameInstance() ? PC->GetGameInstance()->GetSubsystem<UICShopSubsystem>() : nullptr;
    if (!Shop) return;
    FString Reason;
    const bool bOk = Shop->Sell(PC, ServiceID, ItemID, Count, Reason);
    PC->Show(bOk ? FString::Printf(TEXT("판매 완료. 보유 골드 %d"), PC->Gold) : FString::Printf(TEXT("판매 실패: %s"), *Reason));
#endif
}

void UICDebugCheatManager::ICLifeObjectDump()
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (UICLifeObjectSubsystem* Life = UICLifeObjectSubsystem::Get(GetOuterAPlayerController()))
    {
        Life->DumpToLog();
        if (PC) PC->Show(FString::Printf(TEXT("생활 오브젝트 %d개 상태를 Output Log(LogICLifeObject)에 출력했습니다."), Life->GetObjectCount()));
    }
    else if (PC) PC->Show(TEXT("생활 오브젝트 서브시스템이 없습니다."));
#endif
}

void UICDebugCheatManager::ICLifeObjectDebug(int32 bEnabled)
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("ic.LifeObject.Debug")))
        Variable->Set(bEnabled != 0 ? 1 : 0, ECVF_SetByConsole);
#endif
}

void UICDebugCheatManager::ICDestroyNearestNPC()
{
    IC_TRACE_FUNCTION();
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
    if (!Pawn) return;
    AICNPCBase* Nearest = nullptr;
    double Best = TNumericLimits<double>::Max();
    for (TActorIterator<AICNPCBase> It(Pawn->GetWorld()); It; ++It)
    {
        if (It->IsActorBeingDestroyed()) continue;
        const double Distance = FVector::DistSquared(It->GetActorLocation(), Pawn->GetActorLocation());
        if (Distance < Best) { Best = Distance; Nearest = *It; }
    }
    if (!Nearest) { PC->Show(TEXT("주변에 NPC가 없습니다.")); return; }
    UE_LOG(LogICLifeObject, Log, TEXT("[Cheat.DestroyNPC] NPC=%s"), *Nearest->GetCharacterID().ToString());
    PC->Show(FString::Printf(TEXT("%s 제거. ICLifeObjectDump로 점유가 남지 않았는지 확인하세요."), *Nearest->GetCharacterID().ToString()));
    Nearest->Destroy();
#endif
}
