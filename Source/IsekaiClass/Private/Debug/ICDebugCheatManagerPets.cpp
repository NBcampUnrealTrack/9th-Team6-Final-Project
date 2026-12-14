// 펫과 사육 관련 개발용 콘솔 치트를 구현합니다.
// 검증하려는 펫 또는 입력 대상이 올바른지 확인한 뒤 사육 데이터를 변경합니다.

#include "Debug/ICDebugCheatManager.h"
#include "Core/Controller/ICPlayerController.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Codex/ICPetFollowerSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Combat/ICMonsterRows.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Debug/ICLog.h"
#include "Misc/DefaultValueHelper.h"
#include "Debug/ICDebugCheatText.h"

#if !UE_BUILD_SHIPPING
namespace
{
TArray<const FICMonsterRow*> RanchMonsters(const AICPlayerController& PC)
{
    const auto* GI = PC.GetGameInstance();
    const auto* Definitions = GI ? GI->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    TArray<const FICMonsterRow*> Monsters;
    TArray<FName> IDs;
    if (Definitions && Definitions->GetDefinitionIDs(EICDefinitionType::Monster, IDs).bSuccess)
    {
        for (FName ID : IDs)
        {
            FICDefinitionResult Lookup;
            if (const auto* Monster = Definitions->Find<FICMonsterRow>(ID, Lookup)) Monsters.Add(Monster);
        }
    }
    return Monsters;
}

void GrantRanchPets(AICPlayerController& PC, const TArray<const FICMonsterRow*>& Monsters)
{
    auto* GI = PC.GetGameInstance();
    auto* Pets = GI ? GI->GetSubsystem<UICPetActivitySubsystem>() : nullptr;
    const auto* State = PC.GetWorldState();
    if (!Pets || !State || !State->GetStoredCharacter(UICWorldStateSubsystem::PlayerId()))
    {
        PC.ShowLocalized(ICCheatText::Get(TEXT("CheatPlayerRequired")));
        return;
    }
    FText Reason;
    PC.ShowLocalized(Pets->DebugGrantRanchPets(Monsters, Reason)
        ? ICCheatText::Format(TEXT("CheatRanchGranted"), Monsters.Num()) : Reason);
}
}
#endif

void UICDebugCheatManager::ICGiveRanchPets()
{
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    auto* GI = PC->GetGameInstance();
    auto* Codex = GI ? GI->GetSubsystem<UICCodexSubsystem>() : nullptr;
    constexpr int32 Count = 4;
    auto Monsters = Codex ? Codex->PetSpecies() : TArray<const FICMonsterRow*>();
    if (Monsters.Num() < Count)
    {
        PC->ShowLocalized(ICText::Get(TEXT("PetRosterUnavailable")));
        return;
    }
    Monsters.SetNum(Count);
    GrantRanchPets(*PC, Monsters);
#endif
}

void UICDebugCheatManager::ICGiveRanchPet(const FString& Number)
{
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    const auto Monsters = RanchMonsters(*PC);
    int32 Index = 0;
    if (Monsters.IsEmpty())
        PC->ShowLocalized(ICText::Get(TEXT("PetRosterUnavailable")));
    else if (!FDefaultValueHelper::ParseInt(Number, Index) || Index < 1 || Index > Monsters.Num())
        PC->ShowLocalized(ICCheatText::Format(TEXT("CheatRanchNumber"), Monsters.Num()));
    else
        GrantRanchPets(*PC, {Monsters[Index - 1]});
#endif
}

void UICDebugCheatManager::ICRanchPets()
{
#if !UE_BUILD_SHIPPING
    auto* PC = Cast<AICPlayerController>(GetOuterAPlayerController());
    if (!PC) return;
    auto* GI = PC->GetGameInstance();
    auto* Codex = GI ? GI->GetSubsystem<UICCodexSubsystem>() : nullptr;
    const auto Monsters = RanchMonsters(*PC);
    if (!Codex || Monsters.IsEmpty())
    {
        PC->ShowLocalized(ICText::Get(TEXT("PetRosterUnavailable")));
        return;
    }
    PC->ClientMessage(ICCheatText::Format(TEXT("CheatRanchNumber"), Monsters.Num()).ToString());
    for (int32 Index = 0; Index < Monsters.Num(); ++Index)
    {
        const auto& Monster = *Monsters[Index];
        const FText Name = ICLocalization::Localize(Codex->DefinitionText(Monster.NameKey, Monster.ID));
        PC->ClientMessage(FString::Printf(TEXT("%2d  %s  [%s]"), Index + 1, *Name.ToString(), *Monster.ID.ToString()));
    }
#endif
}

void UICDebugCheatManager::ICGiveAllPetEssence()
{
#if !UE_BUILD_SHIPPING
    auto* PC=Cast<AICPlayerController>(GetOuterAPlayerController());
    auto* State=PC?PC->GetWorldState():nullptr;
    auto* Codex=PC&&PC->GetGameInstance()?PC->GetGameInstance()->GetSubsystem<UICCodexSubsystem>():nullptr;
    if(!State||!Codex||!State->ExportState().bPlayerCreated)
    {if(PC)PC->Show(TEXT("플레이어를 생성한 뒤 사용하세요."));return;}
    if(!State->FlushParticipants())return;
    const auto Pets=Codex->PetDefinitions();auto Next=State->ExportState();
    for(const auto* Pet:Pets)
    {
        auto& Count=Next.Codex.PetEssence.FindOrAdd(Pet->PetCodexIndex);
        Count=FMath::Max(Count,UICCodexSubsystem::EssenceRequired);
    }
    if(Pets.IsEmpty()||!State->CommitGameplayTransaction(Next,FGuid::NewGuid()))
    {PC->Show(TEXT("펫 정의 또는 정수 지급 상태를 확인할 수 없습니다."));return;}
    PC->Show(FString::Printf(TEXT("펫 %d종의 정수를 각각 100개 이상으로 설정했습니다. ICEquipTestPets로 현재 파티에 장착할 수 있습니다."),Pets.Num()));
    UE_LOG(LogICCore,Log,TEXT("[Cheat.AllPetEssence] Pets=%d MinimumEssence=%d"),Pets.Num(),UICCodexSubsystem::EssenceRequired);
#endif
}

void UICDebugCheatManager::ICEquipTestPets()
{
#if !UE_BUILD_SHIPPING
    auto* PC=Cast<AICPlayerController>(GetOuterAPlayerController());auto* State=PC?PC->GetWorldState():nullptr;
    auto* Codex=PC&&PC->GetGameInstance()?PC->GetGameInstance()->GetSubsystem<UICCodexSubsystem>():nullptr;
    if(!State||!Codex||!State->ExportState().bPlayerCreated||!State->FlushParticipants())return;
    const auto Members=Codex->GetPartyMembers();TArray<int32> Unlocked;
    for(const auto* Pet:Codex->PetDefinitions())if(Codex->IsPetUnlocked(Pet->PetCodexIndex))Unlocked.Add(Pet->PetCodexIndex);
    if(Unlocked.IsEmpty()){PC->Show(TEXT("먼저 ICGiveAllPetEssence로 펫을 해금하세요."));return;}
    auto Next=State->ExportState();
    for(int32 Index=0;Index<Members.Num();++Index)Next.Codex.CharacterPets.Add(Members[Index],Unlocked[Index%Unlocked.Num()]);
    if(!State->CommitGameplayTransaction(Next,FGuid::NewGuid()))return;
    if(auto* Followers=GetWorld()->GetSubsystem<UICPetFollowerSubsystem>())Followers->RefreshFollowers();
    PC->Show(FString::Printf(TEXT("플레이어와 현재 동료 %d명에게 동행 펫을 장착했습니다."),FMath::Max(0,Members.Num()-1)));
#endif
}
