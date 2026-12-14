// 저장할 게임 상태의 기준이 되는 곳입니다.
// 가방이나 캐릭터 정보가 바뀌면 후보 상태를 검사해 확정하고 필요한 시스템에 변경을 알립니다.

#include "World/State/ICWorldStateSubsystem.h"
#include "World/ICAtlasCatalog.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Data/Rows/Rewards/ICRewardRows.h"
#include "Save/Compatibility/ICPetRosterMigration.h"
#include "Life/Production/ICAtlasAchievementLibrary.h"
#include "Audio/ICBGMSubsystem.h"
#include "Engine/World.h"
#include "Combat/GAS/Simulation/ICCombatSimulation.h"
#include "Time/ICTimeSubsystem.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "Engine/World.h"
#include "Debug/ICLog.h"
#include "World/State/ICStateParticipant.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Character/ICCharacterRows.h"
#include "Data/Rows/World/ICAnchorRow.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Engine/GameInstance.h"
#include "Save/Compatibility/ICSaveDataMigration.h"
#include "NPC/World/ICNPCSkillLearning.h"

namespace
{
bool ValidItems(const TArray<FPlayerItemInstance>& Items, TSet<FGuid>& IDs)
{
    IC_TRACE_FUNCTION();
    for (const auto& Item : Items)
    {
        if (Item.IsEmpty())
        {
            if (!Item.ItemID.IsNone() || Item.Count != 0) return false;
            continue;
        }
        if (!Item.InstanceID.IsValid() || IDs.Contains(Item.InstanceID) || Item.Count > 99 || Item.Grade < 0 || Item.Upgrade < 0) return false;
        for (const auto& Option : Item.Options) if (Option.Key.IsNone() || !FMath::IsFinite(Option.Value)) return false;
        IDs.Add(Item.InstanceID);
    }
    return true;
}

bool ValidCharacter(const FICCharacterState& C)
{
    IC_TRACE_FUNCTION();
    if (!UICWorldStateSubsystem::IsCharacterIdValid(C.CharacterId) || C.Affinity < 0 || C.Affinity > 500
        || static_cast<uint8>(C.Kind) > static_cast<uint8>(EICCharacterKind::Background)
        || static_cast<uint8>(C.Mode) > static_cast<uint8>(EICCharacterMode::Companion)
        || C.PartySlot < INDEX_NONE || C.PartySlot > 3 || !C.MainStats.IsValid()
        || !FMath::IsFinite(C.LastSimGameMinute) || C.LastSimGameMinute < 0) return false;
    if ((C.CharacterId == UICWorldStateSubsystem::PlayerId()) != (C.Kind == EICCharacterKind::Player)) return false;
    // Role comes from the NPC definition (checked by EnsureCharacter), never
    // from an ID suffix. Fresh IDs must not inherit a retired resident's save.
    if (C.Kind != EICCharacterKind::Recruitable && (C.PartySlot != INDEX_NONE || C.Mode != EICCharacterMode::Scheduled)) return false;
    if (C.Kind == EICCharacterKind::Recruitable)
    {
        if ((C.PartySlot >= 0) != (C.Mode != EICCharacterMode::Scheduled)) return false;
    }
    if (C.Kind == EICCharacterKind::Background && C.Affinity != 0) return false;
    if (!FMath::IsFinite(C.HP) || !FMath::IsFinite(C.MP) || !FMath::IsFinite(C.SP)
        || !FMath::IsFinite(C.MaxHP) || !FMath::IsFinite(C.MaxMP) || !FMath::IsFinite(C.MaxSP)
        || C.MaxHP <= 0 || C.MaxMP < 0 || C.MaxSP <= 0
        || C.HP < 0 || C.HP > C.MaxHP || C.MP < 0 || C.MP > C.MaxMP || C.SP < 0 || C.SP > C.MaxSP) return false;
    for (const auto& D : C.Debuffs) if (D.ID.IsNone() || !FMath::IsFinite(D.RemainingSeconds) || D.RemainingSeconds < 0) return false;
    return true;
}
}

bool FICMainStats::IsValid() const
{
    IC_TRACE_FUNCTION();
    return STR >= 1 && STR <= 10000 && DEX >= 1 && DEX <= 10000 && INT >= 1 && INT <= 10000
        && CON >= 1 && CON <= 10000 && CHA >= 1 && CHA <= 10000 && LUK >= 1 && LUK <= 10000;
}

bool FICMainStats::Set(EICMainStat Stat, int32 Value)
{
    IC_TRACE_FUNCTION();
    if (Value < 1 || Value > 10000) return false;
    switch (Stat)
    {
        case EICMainStat::STR: STR = Value; break;
        case EICMainStat::DEX: DEX = Value; break;
        case EICMainStat::INT: INT = Value; break;
        case EICMainStat::CON: CON = Value; break;
        case EICMainStat::CHA: return false; // Keep the saved field, disallow new growth.
        case EICMainStat::LUK: LUK = Value; break;
        default: return false;
    }
    return true;
}

bool UICWorldStateSubsystem::IsCharacterIdValid(FName ID)
{
    IC_TRACE_FUNCTION();
    if (ID == PlayerId()) return true;
    const FString Text = ID.ToString();
    // 저장과 거래 때 모든 캐릭터를 검사합니다. NPC_R01_001 형식은 길이가 고정되어
    // 매번 정규식을 컴파일하지 않고 지역 01~17과 일련번호 001~999를 직접 확인합니다.
    if (Text.Len() != 11 || !Text.StartsWith(TEXT("NPC_R"), ESearchCase::CaseSensitive) || Text[7] != TEXT('_'))
        return false;
    for (int32 Index : {5, 6, 8, 9, 10})
        if (Text[Index] < TEXT('0') || Text[Index] > TEXT('9')) return false;
    const int32 Region = (Text[5] - TEXT('0')) * 10 + (Text[6] - TEXT('0'));
    return Region >= 1 && Region <= 17 && !Text.EndsWith(TEXT("_000"));
}

FICCharacterState UICWorldStateSubsystem::GetSnapshot(FName ID) const
{
    IC_TRACE_FUNCTION();
    const_cast<UICWorldStateSubsystem*>(this)->AdvanceOfflineCharacter(ID);
    const auto* Stored = State.Characters.Find(ID);
    if (!Stored) return FICCharacterState();
    FICCharacterState Result = *Stored;
    if (const auto* Entry = Participants.Find(ID); Entry && Entry->IsValid())
    {
        FICCharacterState Live = Result;
        if (IICStateParticipant::Execute_ReadLiveState(Entry->Get(), ID, Live) && ValidCharacter(Live) && Live.CharacterId == ID)
        {
            Result.Position=Live.Position;Result.Rotation=Live.Rotation;Result.LastSimGameMinute=Live.LastSimGameMinute;
            Result.HP = Live.HP; Result.MP = Live.MP; Result.SP = Live.SP;
            Result.MaxHP = Live.MaxHP; Result.MaxMP = Live.MaxMP; Result.MaxSP = Live.MaxSP;
            Result.Debuffs = Live.Debuffs; Result.MainStats=Live.MainStats;
            Result.Combat = Live.Combat; Result.LifeState = Live.LifeState;
            Result.SPDrainElapsedPlaySeconds = Live.SPDrainElapsedPlaySeconds;
            Result.LastSimPlaySecond = Live.LastSimPlaySecond;
        }
    }
    if (ID == PlayerId()) Result.Equipment = State.Inventory.Equipment;
    return Result;
}

bool UICWorldStateSubsystem::EnsureCharacter(FName ID, EICCharacterKind Kind)
{
    IC_TRACE_FUNCTION();
    UE_LOG(LogICWorldState, Verbose, TEXT("[State.Character.Ensure.Request] ID=%s Kind=%d"),*ID.ToString(),static_cast<int32>(Kind));
    if (const auto* Existing = State.Characters.Find(ID)) return Existing->Kind == Kind;
    if(ID==PlayerId()||!IsCharacterIdValid(ID))return false;
    auto* Definitions=GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    FICCharacterState C;
    return BuildInitialNPCState(ID,Definitions,C)&&C.Kind==Kind&&SetCharacterState(C);
}

bool UICWorldStateSubsystem::BuildInitialNPCState(FName ID,UICDefinitionSubsystem* Definitions,FICCharacterState& Out)
{
    if(ID==PlayerId()||!IsCharacterIdValid(ID))return false;
    FICDefinitionResult R;
    const auto* NPC=Definitions?Definitions->Find<FICNPCRow>(ID,R):nullptr;
    if(!NPC)return false;
    const auto Kind=static_cast<EICCharacterKind>(static_cast<int32>(NPC->Type)+1);
    const auto* Anchor=Definitions->Find<FICAnchorRow>(NPC->InitialAnchorID,R);if(!Anchor)return false;
    FICCharacterState C;C.CharacterId=ID;C.Kind=Kind;C.Affinity=NPC->InitialAffinity;C.CurrentAnchorID=NPC->InitialAnchorID;
    C.Position=Anchor->WorldTransform.GetLocation();C.Rotation=Anchor->WorldTransform.Rotator();
    if(Kind==EICCharacterKind::Recruitable)
    {
        const auto* Base=Definitions->Find<FICRecruitCombatRow>(NPC->RecruitCombatID,R);
        const auto* Class=Base?Definitions->Find<FICClassRow>(Base->ClassID,R):nullptr;
        const auto* Rules=Definitions->Find<FICStatSettingsRow>(TEXT("CFG_STAT_001"),R);
        if(!Base||!Class||!Rules||Base->NPCID!=ID||NPC->ClassID!=Base->ClassID||!Definitions->Find<FICSkillRow>(Base->UniqueSkillID,R))return false;
        C.MainStats.STR=Base->InitialBaseStats.STR;C.MainStats.DEX=Base->InitialBaseStats.DEX;C.MainStats.INT=Base->InitialBaseStats.INT;
        C.MainStats.CON=Base->InitialBaseStats.CON;C.MainStats.CHA=Base->InitialBaseStats.CHA;C.MainStats.LUK=Base->InitialBaseStats.LUK;
        C.HP=C.MaxHP=Rules->BaseMaxHP+Rules->HPPerCON*(C.MainStats.CON-1);
        C.MP=C.MaxMP=Rules->BaseMaxMP+Rules->MPPerINT*(C.MainStats.INT-1);C.SP=0;C.MaxSP=1;
        C.UnlockedSkillIDs.Add(Base->UniqueSkillID);C.AttackDisposition=Base->InitialAttackDisposition;
        C.LowHPDisposition=Base->InitialLowHPDisposition;C.TargetPriority=Base->InitialTargetPriority;C.bAutoSkillsEnabled=Base->bInitiallyAutoSkillEnabled;
        const FName GearIDs[]={Base->InitialEquipment.WeaponID};
        UICInventoryComponent* Staging=NewObject<UICInventoryComponent>(GetTransientPackage());
        Staging->BeginStaging(Definitions,static_cast<int32>(Class->CharacterClass)-1);
        for(FName GearID:GearIDs)if(!GearID.IsNone())
        {
            const auto* Gear=Definitions->Find<FICEquipmentRow>(GearID,R);
            if(!Gear||Gear->Slot!=EPlayerEquipSlot::Weapon||Gear->WeaponFamily!=Base->WeaponFamily
                ||(Gear->RequiredClass!=EICCharacterClass::None&&Gear->RequiredClass!=Class->CharacterClass)
                ||!Staging->AddItem(Gear->ItemID,1,false))return false;
            // An authored resident loadout is not a player inventory action.
            // Equip() checks the player's main stats, which do not exist in this
            // staging inventory and prevented regional NPCs from spawning.
            // Preserve the resident's authored stats and validate the full item
            // snapshot; ordinary player/companion equipment changes still use
            // MeetsEquipmentRequirements.
            auto Loadout=Staging->GetSnapshot();
            Loadout.Equipment[static_cast<int32>(EPlayerEquipSlot::Weapon)]=Loadout.Bag.Slots[0];
            Loadout.Bag.Slots[0]=FPlayerItemInstance();
            if(!Staging->ApplySnapshot(Loadout))return false;
        }
        C.Equipment=Staging->GetSnapshot().Equipment;
    }
    else {C.HP=0;C.MP=0;C.SP=0;C.MaxHP=1;C.MaxMP=0;C.MaxSP=1;}
    Out=MoveTemp(C);return true;
}

bool UICWorldStateSubsystem::SetCharacterState(const FICCharacterState& Character)
{
    IC_TRACE_FUNCTION();
    if (!ValidCharacter(Character)){UE_LOG(LogICWorldState, Verbose, TEXT("[State.Character.Rejected] ID=%s Kind=%d Mode=%d Slot=%d HP=%.2f MP=%.2f SP=%.2f: 캐릭터 규격 위반"),*Character.CharacterId.ToString(),static_cast<int32>(Character.Kind),static_cast<int32>(Character.Mode),Character.PartySlot,Character.HP,Character.MP,Character.SP);return false;}
    if (bCollectingSnapshots)
    {
        FICCharacterState Snapshot = Character;
        if (Character.CharacterId == PlayerId())
            if (const auto* Previous = State.Characters.Find(PlayerId()))
                Snapshot.UnlockedSkillIDs.Append(Previous->UnlockedSkillIDs);
        State.Characters.Add(Character.CharacterId, MoveTemp(Snapshot));
        return true;
    }
    FICWorldState Next = State;
    Next.Characters.Add(Character.CharacterId, Character);
    // Runtime actor snapshots may predate a gift/quest unlock. Learning is permanent.
    if(Character.CharacterId==PlayerId())
        if(const auto* Previous=State.Characters.Find(PlayerId()))
            Next.Characters.FindChecked(PlayerId()).UnlockedSkillIDs.Append(Previous->UnlockedSkillIDs);
    const bool bLearned=ICNPCSkillLearning::Apply(Next,GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr);
    if (!ValidateState(Next)) return false;
    State = MoveTemp(Next);
    UE_LOG(LogICWorldState, VeryVerbose, TEXT("[State.Character.Committed] ID=%s HP=%.2f MP=%.2f SP=%.2f Affinity=%d"),*Character.CharacterId.ToString(),Character.HP,Character.MP,Character.SP,Character.Affinity);
    OnCharacterChanged.Broadcast(Character.CharacterId);
    if(bLearned && Character.CharacterId!=PlayerId())OnCharacterChanged.Broadcast(PlayerId());
    return true;
}

void UICWorldStateSubsystem::RecordNPCConversation(FName ID)
{
    if (!ID.IsNone() && ID != PlayerId()) State.Codex.TalkedNPCs.Add(ID);
}

bool UICWorldStateSubsystem::SetAffinity(FName ID, int32 Value)
{
    IC_TRACE_FUNCTION();
    UE_LOG(LogICWorldState, Verbose, TEXT("[State.Affinity.Request] ID=%s Value=%d"),*ID.ToString(),Value);
    const auto* C = State.Characters.Find(ID);
    if (!C || C->Kind == EICCharacterKind::Player || C->Kind == EICCharacterKind::Background) return false;
    FICCharacterState Next = GetSnapshot(ID); Next.Affinity = Value;
    return SetCharacterState(Next);
}

bool UICWorldStateSubsystem::SetMainStat(FName ID, EICMainStat Stat, int32 Value)
{
    IC_TRACE_FUNCTION();
    UE_LOG(LogICWorldState, Verbose, TEXT("[State.MainStat.Request] ID=%s Stat=%d Value=%d"),*ID.ToString(),static_cast<int32>(Stat),Value);
    const auto* C = State.Characters.Find(ID);
    if (!C || !C->HasStats()) return false;
    FICCharacterState Next = GetSnapshot(ID);
    if (ID == PlayerId()) Next.Equipment.Reset();
    return Next.MainStats.Set(Stat, Value) && SetCharacterState(Next);
}

bool UICWorldStateSubsystem::SetVitals(FName ID, float HP, float MP, float SP)
{
    IC_TRACE_FUNCTION();
    UE_LOG(LogICWorldState, Verbose, TEXT("[State.Vitals.Request] ID=%s HP=%.2f MP=%.2f SP=%.2f"),*ID.ToString(),HP,MP,SP);
    const auto* C = State.Characters.Find(ID);
    if (!C || !C->HasStats()) return false;
    FICCharacterState Next = *C; Next.HP = HP; Next.MP = MP; Next.SP = SP;
    return SetCharacterState(Next);
}

bool UICWorldStateSubsystem::SetCharacterMode(FName ID, EICCharacterMode Mode)
{
    IC_TRACE_FUNCTION();
    UE_LOG(LogICWorldState, Verbose, TEXT("[State.Mode.Request] ID=%s Mode=%d"),*ID.ToString(),static_cast<int32>(Mode));
    const auto* C = State.Characters.Find(ID);
    if (!C || C->Kind != EICCharacterKind::Recruitable || (C->IsDowned() && Mode == EICCharacterMode::Scheduled)) return false;
    FICCharacterState Next = *C; Next.Mode = Mode;
    if (Mode == EICCharacterMode::Scheduled) Next.PartySlot = INDEX_NONE;
    return SetCharacterState(Next);
}

bool UICWorldStateSubsystem::SetPartySlot(FName ID, int32 Slot)
{
    IC_TRACE_FUNCTION();
    UE_LOG(LogICWorldState, Verbose, TEXT("[State.PartySlot.Request] ID=%s Slot=%d"),*ID.ToString(),Slot);
    const auto* C = State.Characters.Find(ID);
    if (!C || C->Kind != EICCharacterKind::Recruitable || (C->IsDowned() && Slot == INDEX_NONE)
        || (Slot >= 0 && C->PartySlot == INDEX_NONE && C->Affinity < 300)) return false;
    FICCharacterState Next = *C; Next.PartySlot = Slot;
    Next.Mode = Slot == INDEX_NONE ? EICCharacterMode::Scheduled : EICCharacterMode::Companion;
    return SetCharacterState(Next);
}

bool UICWorldStateSubsystem::ValidateInventoryShape(const FICInventoryState& I, TSet<FGuid>* ExistingIDs)
{
    IC_TRACE_FUNCTION();
    if (I.Bag.Slots.Num() < 20 || I.Bag.Slots.Num() > 100 || (I.Bag.Slots.Num() - 20) % 10 != 0
        || I.Equipment.Num() != 1 || I.WeaponSlots.Num() != 4 || I.QuickSlots.Num() != 4) return false;
    TSet<FGuid> Local;
    TSet<FGuid>& IDs = ExistingIDs ? *ExistingIDs : Local;
    if (!ValidItems(I.Bag.Slots, IDs) || !ValidItems(I.QuestItems, IDs) || !ValidItems(I.Equipment, IDs) || !ValidItems(I.WeaponSlots, IDs)) return false;
    for (const auto& Container : I.Storage)
    {
        const int32 Slots=Container.Value.Slots.Num();
        const bool Shape=Container.Key==TEXT("PlayerHome")?(Slots>=40&&Slots<=160&&Slots%40==0):Slots==40;
        if (Container.Key.IsNone() || !Shape || !ValidItems(Container.Value.Slots, IDs)) return false;
    }
    return true;
}

// 저장하거나 적용할 게임 상태가 내부 규칙을 지키는지 확인합니다.
// 예를 들어 같은 개별 아이템 ID가 두 곳에 있거나 장비 칸이 잘못된 상태를 거릅니다.
bool UICWorldStateSubsystem::ValidateState(const FICWorldState& Candidate)
{
    IC_TRACE_FUNCTION();
    if(Candidate.Gold<0)return false;
    if (Candidate.Preset < 0 || Candidate.Preset > 1 || Candidate.Job < 0 || Candidate.Job > 3
        || Candidate.PlayerPosition.ContainsNaN() || Candidate.PlayerRotation.ContainsNaN()) return false;
    if (Candidate.bPlayerCreated)
    {
        if (Candidate.PlayerName.TrimStartAndEnd().IsEmpty() || Candidate.PlayerName.Len() > 12 || !Candidate.Characters.Contains(PlayerId()) || Candidate.FirstSkill.IsNone()) return false;
        for (TCHAR Ch : Candidate.PlayerName) if (Ch < TEXT(' ') || Ch == 0x2028 || Ch == 0x2029) return false;
        if(!Candidate.CreationAnswers.Name.IsEmpty()&&(!Candidate.CreationAnswers.IsComplete()
            ||Candidate.CreationAnswers.Name.TrimStartAndEnd()!=Candidate.PlayerName||Candidate.CreationAnswers.Gender!=Candidate.Preset))return false;
    }
    TSet<int32> Party;
    TSet<FGuid> IDs;
    if (!ValidateInventoryShape(Candidate.Inventory, &IDs)) return false;
    for (const auto& Entry : Candidate.Characters)
    {
        const auto& C = Entry.Value;
        if (Entry.Key != C.CharacterId || !ValidCharacter(C) || C.Equipment.Num()>1) return false;
        if (C.CharacterId == PlayerId() && !C.Equipment.IsEmpty()) return false;
        if (!C.HasStats() && (!C.Equipment.IsEmpty() || !C.Debuffs.IsEmpty())) return false;
        if (!ValidItems(C.Equipment, IDs)) return false;
        if (C.PartySlot >= 0)
        {
            if (Party.Contains(C.PartySlot)) return false;
            Party.Add(C.PartySlot);
        }
    }
    for (const auto& Q : Candidate.Quests)
    {
        if (Q.Key.IsNone() || (Q.Value.bCompleted && !Q.Value.bAccepted)) return false;
        if ((Q.Value.bStarted && (!Q.Value.bAccepted || Q.Value.bCompleted || Q.Value.bAbandoned))
            || (Q.Value.bAbandoned && Q.Value.bAccepted)) return false;
        for (const auto& O : Q.Value.Objectives) if (O.Key.IsNone() || O.Value < 0) return false;
    }
    for (const auto& Entry : Candidate.MonsterKilledAt) if (Entry.Key.IsNone() || !FMath::IsFinite(Entry.Value) || Entry.Value < 0) return false;
    for (const auto& Entry : Candidate.ResourceReadyAt) if (Entry.Key.IsNone() || !FMath::IsFinite(Entry.Value) || Entry.Value < 0) return false;
    for (const auto& Entry : Candidate.ResourceReadyAtGameMinute) if (Entry.Key.IsNone() || !FMath::IsFinite(Entry.Value) || Entry.Value < 0) return false;
    for(const auto& Entry:Candidate.RanchAnimals)
        if(Entry.Key.IsNone()||Entry.Value.DefinitionID.IsNone()||!Entry.Value.IncarnationID.IsValid()||!FMath::IsFinite(Entry.Value.HP)||Entry.Value.HP<0||!FMath::IsFinite(Entry.Value.RespawnAtGameMinute)||Entry.Value.RespawnAtGameMinute<0)return false;
    for (FName ID : Candidate.UnlockedWarps) if (ID.IsNone()) return false;
    for (FName ID : Candidate.DefeatedBosses) if (ID.IsNone()) return false;
    TSet<FGuid> Drops;
    for (const auto& Drop : Candidate.Drops)
    {
        if (!Drop.ID.IsValid() || Drops.Contains(Drop.ID) || Drop.Position.ContainsNaN() || !FMath::IsFinite(Drop.CreatedPlaySecond)
            || Drop.CreatedPlaySecond < 0 || Drop.Contents.IsEmpty() || !ValidItems(Drop.Contents, IDs)) return false;
        Drops.Add(Drop.ID);
    }
    if (Candidate.bEndingCleared && Candidate.EndingKind != TEXT("Ending.Normal") && Candidate.EndingKind != TEXT("Ending.Hidden")) return false;
    FString Reason;
    return ValidateAdditionalState(Candidate, Reason);
}

// 현재 상태를 먼저 바꾸지 않고, 가방이 변경된 후보를 복사본으로 만듭니다.
// 후보가 유효할 때만 게임 상태로 확정하고 가방 화면에 변경 알림을 보냅니다.
bool UICWorldStateSubsystem::CommitInventoryState(const FICInventoryState& Inventory)
{
    IC_TRACE_FUNCTION();
    UE_LOG(LogICWorldState, Verbose, TEXT("[State.Inventory.Request] BagSlots=%d Containers=%d"),Inventory.Bag.Slots.Num(),Inventory.Storage.Num());
    FICWorldState Next = State; Next.Inventory = Inventory;
    RecordAcquiredItems(Next);
    if (!ValidateState(Next)) return false;
    State = MoveTemp(Next);
    OnInventoryChanged.Broadcast();
    return true;
}

bool UICWorldStateSubsystem::SetPlayerTransform(FVector Position, FRotator Rotation)
{
    IC_TRACE_FUNCTION();
    if (Position.ContainsNaN() || Rotation.ContainsNaN()) return false;
    State.PlayerPosition = Position; State.PlayerRotation = Rotation;
    return true;
}

bool UICWorldStateSubsystem::CommitCharacterAndInventory(const FICCharacterState& Character, const FICInventoryState& Inventory)
{
    IC_TRACE_FUNCTION();
    UE_LOG(LogICWorldState, Verbose, TEXT("[State.CharacterInventory.Request] ID=%s"),*Character.CharacterId.ToString());
    FICWorldState Next = State; Next.Characters.Add(Character.CharacterId, Character); Next.Inventory = Inventory;
    RecordAcquiredItems(Next);
    if (!ValidateState(Next)) return false;
    State = MoveTemp(Next);
    OnCharacterChanged.Broadcast(Character.CharacterId); OnInventoryChanged.Broadcast();
    return true;
}

// 보상과 비용 등이 한 작업으로 함께 처리되도록 변경 전체를 검증합니다.
// 같은 작업 ID가 이미 기록되어 있으면 다시 지급하지 않고, 유효한 상태에서만 적용합니다.
bool UICWorldStateSubsystem::CommitGameplayTransaction(const FICWorldState& Candidate, FGuid TransactionID)
{
    IC_TRACE_FUNCTION();
    if(!TransactionID.IsValid() || State.CompletedTransactionIDs.Contains(TransactionID)){UE_LOG(LogICWorldState, Verbose, TEXT("[State.Transaction.Rejected] Transaction=%s: 무효 또는 이미 처리된 거래"),*TransactionID.ToString());return false;}
    FICWorldState Next=Candidate;Next.CompletedTransactionIDs.Add(TransactionID);
    ICNPCSkillLearning::Apply(Next,GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr);
    Next.Codex.PreservePetUnlocks();
    RecordAcquiredItems(Next);
    UICAtlasAchievementLibrary::ObserveTransaction(Next,State,TransactionID,GetGameInstance());
    if(!ValidateState(Next)){UE_LOG(LogICWorldState, Verbose, TEXT("[State.Transaction.Rejected] Transaction=%s: 후보 상태 검증 실패, 원본 유지"),*TransactionID.ToString());return false;}
    bool MonsterReward=false;
    FName RewardMonsterID;int32 ReceivedEssence=0;
    for(const auto& Pair:Next.SpawnSlots)if(Pair.Value.IncarnationID==TransactionID&&Pair.Value.bDefeated&&!Pair.Value.bRewardPending)
    {
        MonsterReward=true;RewardMonsterID=Pair.Value.MonsterID;
        auto* Definitions=GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;FICDefinitionResult R;
        const auto* Monster=Definitions?Definitions->Find<FICMonsterRow>(RewardMonsterID,R):nullptr;
        if(Monster&&Monster->PetCodexIndex>=0)ReceivedEssence=Next.Codex.PetEssence.FindRef(Monster->PetCodexIndex)-State.Codex.PetEssence.FindRef(Monster->PetCodexIndex);
        break;
    }
    const int32 ReceivedGold=Next.Gold-State.Gold;
    TArray<FICItemAmount> ReceivedItems;
    if(MonsterReward)
    {
        TMap<FName,int32> Counts;
        for(const auto& Item:Next.Inventory.Bag.Slots)if(!Item.IsEmpty())Counts.FindOrAdd(Item.ItemID)+=Item.Count;
        for(const auto& Item:State.Inventory.Bag.Slots)if(!Item.IsEmpty())Counts.FindOrAdd(Item.ItemID)-=Item.Count;
        for(const auto& Pair:Counts)if(Pair.Value>0){auto& Item=ReceivedItems.AddDefaulted_GetRef();Item.ItemID=Pair.Key;Item.Count=Pair.Value;}
    }
    // 가방만 바뀐 거래에서 모든 NPC의 능력치와 장비를 다시 복원하지 않습니다.
    // 골드는 플레이어 컨트롤러가 캐릭터 알림에서 읽으므로 반드시 포함합니다.
    const bool bEquipmentChanged = State.Inventory.Equipment.Num() != Next.Inventory.Equipment.Num()
        || [&]()
        {
            for (int32 Index=0; Index<State.Inventory.Equipment.Num(); ++Index)
                if (!FPlayerItemInstance::StaticStruct()->CompareScriptStruct(
                    &State.Inventory.Equipment[Index], &Next.Inventory.Equipment[Index], 0)) return true;
            return false;
        }();
    TArray<FName> CharacterIDs;
    for (const auto& Pair : Next.Characters)
    {
        const auto* Old = State.Characters.Find(Pair.Key);
        if (!Old || (Pair.Key==PlayerId() && (ReceivedGold!=0 || bEquipmentChanged))
            || !FICCharacterState::StaticStruct()->CompareScriptStruct(Old, &Pair.Value, 0))
            CharacterIDs.Add(Pair.Key);
    }
    State=MoveTemp(Next);
    UE_LOG(LogICWorldState, Verbose, TEXT("[State.Transaction.Committed] Transaction=%s Gold=%d Characters=%d Jobs=%d Drops=%d"),*TransactionID.ToString(),State.Gold,State.Characters.Num(),State.ProductionJobs.Num(),State.Drops.Num());

    for(FName ID:CharacterIDs)OnCharacterChanged.Broadcast(ID);
    OnInventoryChanged.Broadcast();OnPlayerGoldChanged.Broadcast();OnDropsChanged.Broadcast();
    if(MonsterReward&&(ReceivedGold>0||!ReceivedItems.IsEmpty()||ReceivedEssence>0))OnMonsterRewardReceived.Broadcast(ReceivedGold,ReceivedItems,RewardMonsterID,ReceivedEssence);
    if(!MonsterReward && ReceivedGold>0)OnGoldReceived.Broadcast(ReceivedGold);
    return true;
}

bool UICWorldStateSubsystem::CommitNPCStorageProduction(FICInventoryState&& Inventory, int64 SettledMinute, bool bInventoryChanged)
{
    if (bRestoringState || !State.bPlayerCreated || SettledMinute <= State.NPCStorageSettledMinute) return false;
    if (bInventoryChanged && !ValidateInventoryShape(Inventory)) return false;

    State.NPCStorageSettledMinute = SettledMinute;
    if (bInventoryChanged)
    {
        State.Inventory = MoveTemp(Inventory);
        OnInventoryChanged.Broadcast();
    }
    return true;
}

bool UICWorldStateSubsystem::RegisterStateParticipant(FName ID, UObject* Participant)
{
    IC_TRACE_FUNCTION();
    if (!IsCharacterIdValid(ID) || !IsValid(Participant) || !Participant->GetClass()->ImplementsInterface(UICStateParticipant::StaticClass())){UE_LOG(LogICWorldState, Verbose, TEXT("[State.Participant.Rejected] ID=%s Object=%s: ID/객체/인터페이스 확인 필요"),*ID.ToString(),*GetNameSafe(Participant));return false;}
    if (const auto* Existing = Participants.Find(ID); Existing && Existing->IsValid() && Existing->Get() != Participant){UE_LOG(LogICWorldState, Verbose, TEXT("[State.Participant.Rejected] ID=%s Existing=%s Requested=%s: 중복 참여자"),*ID.ToString(),*GetNameSafe(Existing->Get()),*GetNameSafe(Participant));return false;}
    Participants.Add(ID, Participant);
    UE_LOG(LogICWorldState, Log, TEXT("[State.Participant.Registered] ID=%s Object=%s Count=%d"),*ID.ToString(),*GetNameSafe(Participant),Participants.Num());
    return true;
}

bool UICWorldStateSubsystem::SetPlayerHouse(const FICHouseBuildState& House)
{
    if (bRestoringState || !State.bPlayerCreated || !House.IsValid())
        return false;
    auto Next=State;Next.PlayerHouse=House;
    if(!Next.PlayerHouse.ApplyStockDelta(State.PlayerHouse))return false;
    const FGuid Receipt=FGuid::NewGuid();
    const double Minute=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    for(const auto& Piece:House.Pieces)
    {
        if(State.PlayerHouse.Find(Piece.ID)||Piece.Variant.IsNone())continue;
        const bool First=!Next.PlayerHouse.FirstPlacedVariants.Contains(Piece.Variant);
        Next.PlayerHouse.FirstPlacedVariants.Add(Piece.Variant);
        auto Event=UICAtlasAchievementLibrary::Make(Receipt,TEXT("housing_piece_placed"),Piece.Variant,NAME_None,1,0,Minute);
        Event.Values.Add(TEXT("firstPlacement"),First?TEXT("true"):TEXT("false"));Event.Values.Add(TEXT("playerHome"),TEXT("true"));
        UICAtlasAchievementLibrary::Record(Next,Event);
    }
    return CommitGameplayTransaction(Next,Receipt);
}

void UICWorldStateSubsystem::UnregisterStateParticipant(FName ID, UObject* Participant)
{
    IC_TRACE_FUNCTION();
    if (const auto* Existing = Participants.Find(ID); Existing && Existing->Get() == Participant){Participants.Remove(ID);UE_LOG(LogICWorldState, Log, TEXT("[State.Participant.Unregistered] ID=%s Object=%s Remaining=%d"),*ID.ToString(),*GetNameSafe(Participant),Participants.Num());}
}

bool UICWorldStateSubsystem::FlushParticipants()
{
    IC_TRACE_FUNCTION();
    if (bCollectingSnapshots) return false;
    FICWorldState Before = State;
    TGuardValue<bool> Gathering(bCollectingSnapshots, true);
    TArray<FName> OfflineIDs;State.Characters.GetKeys(OfflineIDs);for(FName ID:OfflineIDs)if(!AdvanceOfflineCharacter(ID)){State=Before;return false;}
    for (const auto& Entry : Participants)
    {
        if (Entry.Value.IsValid() && !IICStateParticipant::Execute_FlushToWorldState(Entry.Value.Get(), this))
        {
            UE_LOG(LogICWorldState, Warning, TEXT("[State.Flush.Rollback] ID=%s Object=%s: 활성 상태 반영 실패, 이전 원본 복원"),*Entry.Key.ToString(),*GetNameSafe(Entry.Value.Get()));
            State = Before;
            bCollectingSnapshots = false;
            OnWorldRestored.Broadcast();
            return false;
        }
    }
    if(GetWorld())if(auto* Spawn=GetWorld()->GetSubsystem<UICSpawnSubsystem>())if(!Spawn->FlushActors()){State=Before;return false;}
    // 모든 참가자와 적을 같은 시점에 검증하고, 성공한 뒤에만 변경을 알립니다.
    ICNPCSkillLearning::Apply(State, GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr);
    bCollectingSnapshots = false;
    if (ValidateState(State))
    {
        TArray<FName> Changed;
        const bool bGoldChanged = Before.Gold != State.Gold;
        for (const auto& Pair : State.Characters)
        {
            auto* Old = Before.Characters.Find(Pair.Key);
            if (!Old) { Changed.Add(Pair.Key); continue; }
            // 저장용 시각과 좌표는 기록하되 이동만으로 장비나 능력치를 복원하지 않습니다.
            // 검증을 통과해 롤백이 끝난 뒤에만 이전 사본을 비교용으로 재사용합니다.
            FICCharacterState& Prior = *Old;
            Prior.Position = Pair.Value.Position;
            Prior.Rotation = Pair.Value.Rotation;
            Prior.LastSimGameMinute = Pair.Value.LastSimGameMinute;
            Prior.LastSimPlaySecond = Pair.Value.LastSimPlaySecond;
            Prior.Combat.LastCapturedPlaySecond = Pair.Value.Combat.LastCapturedPlaySecond;
            if (!FICCharacterState::StaticStruct()->CompareScriptStruct(&Prior, &Pair.Value, 0))
                Changed.Add(Pair.Key);
        }
        for (FName ID : Changed) OnCharacterChanged.Broadcast(ID);
        if (bGoldChanged) OnPlayerGoldChanged.Broadcast();
        return true;
    }
    UE_LOG(LogICWorldState, Warning, TEXT("[State.Flush.Rollback] 반영 후 WorldState 검증 실패, 이전 원본 복원"));
    State = Before;
    OnWorldRestored.Broadcast();
    return false;
}

bool UICWorldStateSubsystem::CanRestoreState(const FICWorldState& Candidate) const
{
    IC_TRACE_FUNCTION();
    if (!ValidateState(Candidate)) return false;
    if(GetWorld())if(auto* Spawn=GetWorld()->GetSubsystem<UICSpawnSubsystem>())if(!Spawn->CanRestoreActors(Candidate))return false;
    for (const auto& Entry : Participants)
        if (Entry.Value.IsValid() && !IICStateParticipant::Execute_CanRestoreWorldState(Entry.Value.Get(), Candidate)) return false;
    return true;
}

// 저장 파일의 진행 상황을 실제로 플레이할 월드 상태에 다시 반영합니다.
// 상태와 참여 오브젝트를 확인해 가방과 캐릭터 등의 정보가 같은 저장 시점을 가리키도록 합니다.
bool UICWorldStateSubsystem::RestoreState(const FICWorldState& Candidate)
{
    IC_TRACE_FUNCTION();
    FICWorldState Normalized=Candidate;ICSaveDataMigration::NormalizeInventoryIDs(Normalized);
    // Changed chest contents must not strand a recipe behind an already-opened chest.
    // Reconcile unlocks only: never repeat item, gold or growth-book rewards.
    for(FName ChestID:Normalized.Codex.OpenedTreasureIDs)
        if(const auto* Chest=ICAtlas::Chest(ChestID))
            if(const auto* Reward=ICAtlas::ChestReward(Chest->RewardID))
                for(FName RecipeID:Reward->UnlockRecipeIDs)Normalized.UnlockedRecipeIDs.Add(RecipeID);
    auto& Inventory=Normalized.Inventory;
    if (Inventory.Bag.Slots.Num()>40)
    {
        TSet<FGuid> Reserved;
        for (const auto& Entry : Normalized.ProductionJobs)
            if (Entry.Value.Status==EICProductionJobStatus::Running || Entry.Value.Status==EICProductionJobStatus::Ready)
                for (const auto& Cost : Entry.Value.Materials) Reserved.Add(Cost.ItemInstanceID);
        auto& Slots=Inventory.Bag.Slots;
        Slots.RemoveAll([](const auto& Item){return Item.IsEmpty();});
        Slots.StableSort([&Reserved](const auto& A,const auto& B)
        { return Reserved.Contains(A.InstanceID) && !Reserved.Contains(B.InstanceID); });
        int32 Number=1;
        for (int32 Index=40; Index<Slots.Num();)
        {
            const FName Overflow(*FString::Printf(TEXT("PlayerBagOverflow_%d"),Number++));
            if (Inventory.Storage.Contains(Overflow)) continue;
            auto& Page=Inventory.Storage.Add(Overflow).Slots;
            Page.SetNum(40);
            for (int32 Slot=0; Slot<40 && Index<Slots.Num(); ++Slot,++Index) Page[Slot]=MoveTemp(Slots[Index]);
        }
        Slots.SetNum(40);
    }
    else Inventory.Bag.Slots.SetNum(40);
    // A restored state is also inspected before runtime subsystems are ready.
    // Do not dereference the clock during a standalone validation/test load.
    const auto* RestoreClock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICTimeSubsystem>() : nullptr;
    ICPetRosterMigration::Normalize(Normalized, RestoreClock ? RestoreClock->GetClock().GameMinute : 0.0);
    if(!Normalized.Flags.FindRef(TEXT("ATLAS_STATION_STARTER")))
    {
        if(Normalized.PlayerHouse.OwnedCount(TEXT("ATLAS_STATION_CRAFT_01"))==0)Normalized.PlayerHouse.ConstructionStock.Add(TEXT("ATLAS_STATION_CRAFT_01"),1);
        Normalized.Flags.Add(TEXT("ATLAS_STATION_STARTER"),true);
    }
    if (!Normalized.PlayerHouse.UpgradeLegacyCells()) return false;
    UICPetActivitySubsystem::PromoteLegacyRanchJob(Normalized);
    TArray<FName> RetiredChests;
    for (const auto& Pair : Inventory.Storage)
        if (Pair.Key.ToString().StartsWith(TEXT("HouseStorage_"))) RetiredChests.Add(Pair.Key);
    RetiredChests.Sort(FNameLexicalLess());
    for (const FName Chest : RetiredChests)
    {
        auto Contents = Inventory.Storage.FindAndRemoveChecked(Chest);
        if (Contents.Slots.ContainsByPredicate([](const auto& Item) { return !Item.IsEmpty(); }))
            Inventory.Storage.Add(FName(*(TEXT("PlayerBagOverflow_") + Chest.ToString())), MoveTemp(Contents));
    }
    ICNPCSkillLearning::Apply(Normalized,GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr);
    if (!CanRestoreState(Normalized)){UE_LOG(LogICWorldState, Verbose, TEXT("[State.Restore.Rejected] Characters=%d Jobs=%d Gold=%d: 규격/활성 참여자 검사 실패"),Candidate.Characters.Num(),Candidate.ProductionJobs.Num(),Candidate.Gold);return false;}
    TGuardValue<bool> RestoringGuard(bRestoringState,true);
    if(GetWorld())if(auto* Audio=GetWorld()->GetSubsystem<UICBGMSubsystem>())Audio->ResetForRestore();
    State = MoveTemp(Normalized);
    RecordAcquiredItems(State);
    UE_LOG(LogICWorldState, Log, TEXT("[State.Restored] PlayerCreated=%d Characters=%d Jobs=%d Quests=%d Gold=%d"),State.bPlayerCreated,State.Characters.Num(),State.ProductionJobs.Num(),State.Quests.Num(),State.Gold);
    for (const auto& Entry : Participants)
        if (Entry.Value.IsValid()) IICStateParticipant::Execute_RestoreFromWorldState(Entry.Value.Get(), State);
    OnWorldRestored.Broadcast();
    OnInventoryChanged.Broadcast();
    return true;
}

void UICWorldStateSubsystem::RecordAcquiredItems(FICWorldState& World)
{
    auto Add=[&](const TArray<FPlayerItemInstance>& Items){for(const auto& Item:Items)if(!Item.IsEmpty())World.Codex.AcquiredItemIDs.Add(Item.ItemID);};
    Add(World.Inventory.Bag.Slots);Add(World.Inventory.QuestItems);Add(World.Inventory.Equipment);Add(World.Inventory.WeaponSlots);
    if(const auto* Home=World.Inventory.Storage.Find(TEXT("PlayerHome")))Add(Home->Slots);
}

bool UICWorldStateSubsystem::StoreSpawnSnapshot(FName Key, const FICSpawnSlotState& Snapshot)
{
    if (Key.IsNone()) return false;
    if (bCollectingSnapshots)
    {
        State.SpawnSlots.Add(Key, Snapshot);
        return true;
    }
    FICWorldState Next = State;
    Next.SpawnSlots.Add(Key, Snapshot);
    if (!ValidateState(Next)) return false;
    State = MoveTemp(Next);
    return true;
}

bool UICWorldStateSubsystem::ApplyWorldProgress(const FICWorldState& Candidate)
{
    IC_TRACE_FUNCTION();
    UE_LOG(LogICWorldState, Verbose, TEXT("[State.WorldProgress.Request] Quests=%d Jobs=%d Drops=%d"),Candidate.Quests.Num(),Candidate.ProductionJobs.Num(),Candidate.Drops.Num());
    FICWorldState Next = State;
    Next.Quests = Candidate.Quests; Next.UnlockedWarps = Candidate.UnlockedWarps;
    Next.MonsterKilledAt = Candidate.MonsterKilledAt; Next.DefeatedBosses = Candidate.DefeatedBosses;
    Next.ResourceReadyAt = Candidate.ResourceReadyAt; Next.Drops = Candidate.Drops;
    Next.ResourceReadyAtGameMinute=Candidate.ResourceReadyAtGameMinute;Next.RanchAnimals=Candidate.RanchAnimals;
    Next.bEndingCleared = Candidate.bEndingCleared; Next.EndingKind = Candidate.EndingKind;
    Next.ProductionJobs = Candidate.ProductionJobs; Next.Crops = Candidate.Crops;
    Next.SpawnSlots = Candidate.SpawnSlots; Next.ResourcePoints = Candidate.ResourcePoints;
    Next.ContainerOwnership = Candidate.ContainerOwnership; Next.StorageInstallations = Candidate.StorageInstallations;
    Next.DiscoveredRegionIDs = Candidate.DiscoveredRegionIDs; Next.DiscoveredAnchorIDs = Candidate.DiscoveredAnchorIDs;
    Next.CodexEntryIDs = Candidate.CodexEntryIDs; Next.UnlockedRecipeIDs = Candidate.UnlockedRecipeIDs;
    Next.ProgressionStages = Candidate.ProgressionStages; Next.Flags = Candidate.Flags;
    Next.CompletedTransactionIDs = Candidate.CompletedTransactionIDs; Next.ProcessedEventIDs = Candidate.ProcessedEventIDs;
    if (!ValidateState(Next)) return false;
    State = MoveTemp(Next);
    return true;
}

bool UICWorldStateSubsystem::SetPlayerGold(int32 Value)
{
    IC_TRACE_FUNCTION();
    if (bCollectingSnapshots) { if (Value < 0) return false; State.Gold=Value; return true; }
    FICWorldState Next=State; Next.Gold=Value;
    if(!ValidateState(Next))return false;
    if(State.Gold!=Value){UE_LOG(LogICWorldState, Verbose, TEXT("[State.Gold] Before=%d After=%d"),State.Gold,Value);State.Gold=Value;OnPlayerGoldChanged.Broadcast();}
    return true;
}

bool UICWorldStateSubsystem::AdvanceOfflineCharacter(FName ID)
{
    IC_TRACE_FUNCTION();if(ID==PlayerId())return true;const auto* Participant=Participants.Find(ID);if(Participant&&Participant->IsValid())return true;
    const auto* Stored=State.Characters.Find(ID);if(!Stored)return true;auto* T=GetGameInstance()?GetGameInstance()->GetSubsystem<UICTimeSubsystem>():nullptr;auto* D=GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;if(!T||!D)return true;
    const auto Clock=T->GetClock();if(Clock.PlaySecond<=Stored->LastSimPlaySecond&&Clock.GameMinute<=Stored->LastSimGameMinute)return true;
    auto C=*Stored;if(!ICCombatSimulation::Advance(C,State,D,Clock.PlaySecond,Clock.GameMinute))return false;
    if (bCollectingSnapshots) { State.Characters.Add(ID, MoveTemp(C)); return true; }
    auto Next=State;Next.Characters.Add(ID,C);if(!ValidateState(Next))return false;State=MoveTemp(Next);return true;
}


