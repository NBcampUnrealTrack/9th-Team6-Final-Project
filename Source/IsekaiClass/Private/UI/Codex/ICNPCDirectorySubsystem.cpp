// NPC 목록과 세부 정보를 화면에서 조회할 수 있게 정리합니다.
// 등록된 주민 정의와 플레이 중 알게 된 정보를 함께 제공하는 경로입니다.

#include "UI/Codex/ICNPCDirectorySubsystem.h"

#include "Codex/ICCodexSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Character/ICCharacterRows.h"
#include "Data/Rows/Combat/ICSkillRows.h"
#include "Data/Rows/Items/ICItemRows.h"
#include "Data/Rows/NPC/ICGiftPreferenceRow.h"
#include "Data/Rows/NPC/ICNPCRow.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "UI/Framework/ICText.h"
#include "UI/Gameplay/ICQuickSlotsWidget.h"
#include "World/ICAtlasCatalog.h"
#include "World/State/ICWorldStateSubsystem.h"

void UICNPCDirectorySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (auto* State = Collection.InitializeDependency<UICWorldStateSubsystem>())
    {
        State->OnCharacterChanged.AddUniqueDynamic(this, &ThisClass::HandleCharacterChanged);
        State->OnInventoryChanged.AddUniqueDynamic(this, &ThisClass::HandleStateChanged);
        State->OnWorldRestored.AddUniqueDynamic(this, &ThisClass::Activate);
    }
}

void UICNPCDirectorySubsystem::Deinitialize()
{
    if (auto* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr)
    {
        State->OnCharacterChanged.RemoveDynamic(this, &ThisClass::HandleCharacterChanged);
        State->OnInventoryChanged.RemoveDynamic(this, &ThisClass::HandleStateChanged);
        State->OnWorldRestored.RemoveDynamic(this, &ThisClass::Activate);
    }
    Super::Deinitialize();
}

void UICNPCDirectorySubsystem::HandleStateChanged()
{
    OnChanged.Broadcast();
}

void UICNPCDirectorySubsystem::HandleCharacterChanged(FName)
{
    OnChanged.Broadcast();
}

UICCodexSubsystem* UICNPCDirectorySubsystem::Codex() const
{
    return GetGameInstance() ? GetGameInstance()->GetSubsystem<UICCodexSubsystem>() : nullptr;
}

UICDefinitionSubsystem* UICNPCDirectorySubsystem::Definitions() const
{
    return GetGameInstance() ? GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
}

TArray<FName> UICNPCDirectorySubsystem::NPCsInRegion(FName RegionID) const
{
    TArray<FName> Result;
    auto* C = Codex();
    auto* D = Definitions();
    if (!C || !D) return Result;
    FICDefinitionResult Lookup;
    for (const FName ID : C->GetNPCIDs())
        if (const auto* NPC = D->Find<FICNPCRow>(ID, Lookup); NPC && NPC->RegionID == RegionID)
            Result.Add(ID);
    return Result;
}

TArray<FICNPCDirectoryRegion> UICNPCDirectorySubsystem::GetRegions() const
{
    TArray<FICNPCDirectoryRegion> Result;
    TMap<FName, int32> Counts;
    if (auto* C = Codex()) if (auto* D = Definitions())
    {
        FICDefinitionResult Lookup;
        for (const FName ID : C->GetNPCIDs())
            if (const auto* NPC = D->Find<FICNPCRow>(ID, Lookup)) ++Counts.FindOrAdd(NPC->RegionID);
    }
    for (const FName ID : ICAtlas::RegionIDs())
        if (const auto* Row = ICAtlas::Region(ID))
        {
            FICNPCDirectoryRegion Value;
            Value.ID = ID;
            Value.Name = Row->GetDisplayName();
            Value.NPCCount = Counts.FindRef(ID);
            Result.Add(MoveTemp(Value));
        }
    return Result;
}

void UICNPCDirectorySubsystem::Activate()
{
    bTransferOpen = false;
    PendingNPC = PendingSkill = NAME_None;
    const auto Regions = ICAtlas::RegionIDs();
    if (!Regions.Contains(Region)) Region = Regions.IsEmpty() ? NAME_None : Regions[0];
    const int32 Count = NPCsInRegion(Region).Num();
    SelectedIndex = Count ? FMath::Clamp(SelectedIndex, 0, Count - 1) : 0;
    OnChanged.Broadcast();
}

int32 UICNPCDirectorySubsystem::GetNPCCount() const
{
    return NPCsInRegion(Region).Num();
}

bool UICNPCDirectorySubsystem::SelectRegion(FName RegionID)
{
    if (bTransferOpen || !ICAtlas::RegionIDs().Contains(RegionID)) return false;
    Region = RegionID;
    SelectedIndex = 0;
    OnChanged.Broadcast();
    return true;
}

bool UICNPCDirectorySubsystem::MoveRegion(int32 Direction)
{
    const auto Regions = ICAtlas::RegionIDs();
    if (bTransferOpen || Direction == 0 || Regions.IsEmpty()) return false;
    const int32 Current = FMath::Max(0, Regions.IndexOfByKey(Region));
    return SelectRegion(Regions[(Current + (Direction > 0 ? 1 : Regions.Num() - 1)) % Regions.Num()]);
}

bool UICNPCDirectorySubsystem::SelectNPC(int32 Index)
{
    if (bTransferOpen || !NPCsInRegion(Region).IsValidIndex(Index)) return false;
    SelectedIndex = Index;
    OnChanged.Broadcast();
    return true;
}

bool UICNPCDirectorySubsystem::MoveNPC(int32 Direction)
{
    const int32 Count = GetNPCCount();
    if (bTransferOpen || Direction == 0 || Count == 0) return false;
    return SelectNPC((FMath::Clamp(SelectedIndex, 0, Count - 1) + (Direction > 0 ? 1 : Count - 1)) % Count);
}

FName UICNPCDirectorySubsystem::SelectedNPC() const
{
    const auto IDs = NPCsInRegion(Region);
    return IDs.IsValidIndex(SelectedIndex) ? IDs[SelectedIndex] : NAME_None;
}

FICNPCDirectoryEntry UICNPCDirectorySubsystem::GetEntry(int32 Index) const
{
    FICNPCDirectoryEntry Value;
    const auto IDs = NPCsInRegion(Region);
    auto* C = Codex();
    auto* D = Definitions();
    auto* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    if (!IDs.IsValidIndex(Index) || !C || !D || !State) return Value;

    const FName ID = IDs[Index];
    Value.bExists = true;
    Value.bDiscovered = State->GetCodexState().TalkedNPCs.Contains(ID);
    if (!Value.bDiscovered)
    {
        Value.Name = FText::AsCultureInvariant(TEXT("???"));
        return Value;
    }

    FICDefinitionResult Lookup;
    const auto* NPC = D->Find<FICNPCRow>(ID, Lookup);
    if (!NPC) return Value;
    Value.Name = C->CharacterName(ID);
    Value.Portrait = C->CharacterPortrait(ID);
    Value.Affinity = C->NPCAffinity(ID);
    if (const auto* Job = D->Find<FICClassRow>(NPC->ClassID, Lookup))
    {
        switch(Job->CharacterClass)
        {
        case EICCharacterClass::Warrior:Value.Job=ICText::Get(TEXT("JournalJobWarrior"));break;
        case EICCharacterClass::Archer:Value.Job=ICText::Get(TEXT("JournalJobArcher"));break;
        case EICCharacterClass::Mage:Value.Job=ICText::Get(TEXT("JournalJobMage"));break;
        case EICCharacterClass::Healer:Value.Job=ICText::Get(TEXT("JournalJobHealer"));break;
        default:Value.Job=C->DefinitionText(Job->NameKey, Job->ID);break;
        }
    }
    else
        Value.Job = ICText::Get(ID == TEXT("NPC_R01_004") ? TEXT("SystemNPCMayor") : TEXT("SystemNPCResident"));

    const auto* Combat = D->Find<FICRecruitCombatRow>(NPC->RecruitCombatID, Lookup);
    const auto* Skill = Combat ? D->Find<FICSkillRow>(Combat->UniqueSkillID, Lookup) : nullptr;
    if (Skill && !Skill->bDeprecated && Skill->OwnerType == EICSkillOwner::RecruitUnique && Skill->NPCID == ID)
    {
        Value.SkillName = C->DefinitionText(Skill->NameKey, Skill->ID);
        Value.SkillIcon = Skill->Presentation.Icon.LoadSynchronous();
        Value.SkillFamily = C->SkillFamily(*Skill);
        Value.bSkillLearned = C->IsSkillUnlocked(Skill->ID);
        Value.bSkillEquipped = C->IsPlayerSkillEquipped(Skill->ID);
        Value.bCanTransfer = Value.bSkillLearned && !Value.bSkillEquipped && Value.SkillFamily != EICWeaponFamily::None;
    }
    else Value.SkillName = ICText::Get(TEXT("SystemNPCNoSkill"));

    const auto* Preferences = D->Find<FICGiftPreferenceRow>(NPC->GiftPreferenceID, Lookup);
    const auto* Known = State->GetCodexState().PreferredGifts.Find(ID);
    TSet<FName> Seen;
    if (Preferences)
        for (const auto& Gift : Preferences->Items)
        {
            if (Gift.Preference != EICGiftPreference::Preferred || Gift.ItemID.IsNone() || Seen.Contains(Gift.ItemID)) continue;
            Seen.Add(Gift.ItemID);
            FICNPCDirectoryGift Display;
            Display.bDiscovered = Known && Known->Items.Contains(Gift.ItemID);
            Display.Name = Display.bDiscovered ? C->ItemName(Gift.ItemID) : FText::AsCultureInvariant(TEXT("??"));
            if (Display.bDiscovered)
                if (const auto* Item = D->Find<FICItemRow>(Gift.ItemID, Lookup)) Display.Icon=UICQuickSlotsWidget::ResolveHUDIcon(Item);
            Value.Gifts.Add(MoveTemp(Display));
        }
    return Value;
}

FICNPCDirectoryEntry UICNPCDirectorySubsystem::GetSelectedEntry() const
{
    return GetEntry(SelectedIndex);
}

TArray<FICNPCDirectorySkillSlot> UICNPCDirectorySubsystem::GetSkillSlots() const
{
    TArray<FICNPCDirectorySkillSlot> Slots;
    auto* C = Codex();
    auto* D = Definitions();
    if (!C || !D) return Slots;
    const auto Equipped = C->EquippedSkills();
    FICDefinitionResult Lookup;
    const auto* Pending = bTransferOpen ? D->Find<FICSkillRow>(PendingSkill, Lookup) : nullptr;
    const auto Target = Pending ? C->SkillFamily(*Pending) : EICWeaponFamily::None;
    for (int32 Index = 0; Index < 4; ++Index)
    {
        FICNPCDirectorySkillSlot Slot;
        Slot.Family = EICWeaponFamily(Index + 1);
        Slot.bMatchesTransfer = Target != EICWeaponFamily::None && Slot.Family == Target;
        const auto* Skill = Equipped.IsValidIndex(Index) && !Equipped[Index].IsNone()
            ? D->Find<FICSkillRow>(Equipped[Index], Lookup) : nullptr;
        Slot.CurrentSkill = Skill ? C->DefinitionText(Skill->NameKey, Skill->ID) : ICText::Get(TEXT("SystemNone"));
        if (Skill) Slot.CurrentIcon = Skill->Presentation.Icon.LoadSynchronous();
        Slots.Add(MoveTemp(Slot));
    }
    return Slots;
}

bool UICNPCDirectorySubsystem::BeginTransfer()
{
    auto* D = Definitions();
    if (bTransferOpen || !D || !GetSelectedEntry().bCanTransfer) return false;
    const FName ID = SelectedNPC();
    FICDefinitionResult Lookup;
    const auto* NPC = D->Find<FICNPCRow>(ID, Lookup);
    const auto* Combat = NPC ? D->Find<FICRecruitCombatRow>(NPC->RecruitCombatID, Lookup) : nullptr;
    if (!Combat || Combat->UniqueSkillID.IsNone()) return false;
    PendingNPC = ID;
    PendingSkill = Combat->UniqueSkillID;
    bTransferOpen = true;
    OnChanged.Broadcast();
    return true;
}

bool UICNPCDirectorySubsystem::ConfirmTransfer(FText& Error)
{
    Error = FText::GetEmpty();
    auto* C = Codex();
    auto* D = Definitions();
    if (!bTransferOpen || !C || !D || PendingNPC != SelectedNPC() || !GetSelectedEntry().bCanTransfer) return false;
    FICDefinitionResult Lookup;
    const auto* NPC = D->Find<FICNPCRow>(PendingNPC, Lookup);
    const auto* Combat = NPC ? D->Find<FICRecruitCombatRow>(NPC->RecruitCombatID, Lookup) : nullptr;
    if (!Combat || Combat->UniqueSkillID != PendingSkill || !C->SetPlayerSkill(PendingSkill, Error)) return false;
    CancelTransfer();
    return true;
}

void UICNPCDirectorySubsystem::CancelTransfer()
{
    if (!bTransferOpen) return;
    bTransferOpen = false;
    PendingNPC = PendingSkill = NAME_None;
    OnChanged.Broadcast();
}
