#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivityRows.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Save/ICSaveGame.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Codex/ICPetActivitiesWidget.h"
#include "World/ICAtlasCatalog.h"
#include "World/State/ICWorldStateSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPetActivityCheck, "IC.UI.PetActivities", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICPetActivityCheck::RunTest(const FString&)
{
    auto* Game = NewObject<UGameInstance>(GEngine);
    Game->InitializeStandalone();
    auto* State = Game->GetSubsystem<UICWorldStateSubsystem>();
    auto* Activity = Game->GetSubsystem<UICPetActivitySubsystem>();
    auto* Clock = Game->GetSubsystem<UICTimeSubsystem>();
    auto* Codex = Game->GetSubsystem<UICCodexSubsystem>();
    FICWorldState Start;
    Start.bPlayerCreated = true;
    Start.PlayerName = TEXT("Test");
    Start.FirstSkill = TEXT("SKL_NPC_R01_002");
    FICCharacterState Player;
    Player.CharacterId = UICWorldStateSubsystem::PlayerId();
    Player.Kind = EICCharacterKind::Player;
    Start.Characters.Add(Player.CharacterId, Player);
    Start.Codex.PetEssence.Add(0, 100);
    Start.Codex.PetEssence.Add(1, 100);
    FICHousePiece Fence;
    Fence.ID = FGuid::NewGuid();
    Fence.Kind = EICHousePiece::PetFence;
    Fence.Cell = {12, -2};
    Start.PlayerHouse.Pieces.Add(Fence);
    TestTrue(TEXT("A pet fence is stored as a ground piece"), Start.PlayerHouse.IsValid());
    TestTrue(TEXT("Restore two available pets"), State->RestoreState(Start));
    TestFalse(TEXT("An unactivated portal cannot be a tracking target"), Activity->StartTracking(0, TEXT("R01")));
    Start.UnlockedWarps.Add(TEXT("WRP_ATLAS_R01"));
    TestTrue(TEXT("Restore the activated portal"), State->RestoreState(Start));

    const auto* Rule = Activity->Rules(TEXT("R01"));
    if (!TestNotNull(TEXT("Imported pet tracking table"), Rule)) return false;
    TestTrue(TEXT("Tracking has several rewards including a 20-minute result"),
        Rule->Tracking.Num() >= 3 && Rule->Tracking.ContainsByPredicate([](const auto& Entry) {
            return Entry.Weight > 0 && FMath::IsNearlyEqual(Entry.DurationSeconds, 1200.);
        }));
    TestEqual(TEXT("Breeding lasts seven game days"), Rule->BreedMinutes, 10080.);
    TestEqual(TEXT("One in ten thousand regional boss hatch chance"), Rule->RegionalBossChance, .0001);

    TestTrue(TEXT("Dispatch an idle pet to an opened portal"), Activity->StartTracking(0, TEXT("R01")));
    TestFalse(TEXT("A dispatched pet cannot be assigned to a party member"), Codex->EquipPet(0, Player.CharacterId));
    TestFalse(TEXT("A dispatched pet cannot be bred"), Activity->StartBreeding(Fence.ID, 0, 1));
    TestFalse(TEXT("A tracking job cannot be collected early"), Activity->ClaimTracking());
    auto Later = Clock->GetClock();
    Later.PlaySecond = State->GetCodexState().Tracking.ReadyAtSecond;
    TestTrue(TEXT("Advance play time"), Clock->RestoreClock(Later));
    TestTrue(TEXT("Claim the tracking reward through the inventory"), Activity->ClaimTracking());
    TestFalse(TEXT("The same tracking reward cannot be collected twice"), Activity->ClaimTracking());

    TestTrue(TEXT("Breeding starts with two idle pets and a placed fence"), Activity->StartBreeding(Fence.ID, 0, 1));
    TestFalse(TEXT("A hatch cannot be claimed early"), Activity->ClaimHatch(Fence.ID, TEXT("달별")));
    auto* Save = NewObject<UICSaveGame>();
    Save->WorldState = State->ExportState();
    TArray<uint8> Bytes;
    TestTrue(TEXT("Serialize the breeding job"), UGameplayStatics::SaveGameToMemory(Save, Bytes));
    auto* Reopened = Cast<UICSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Reload breeding from the save"), Reopened)) return false;
    TestTrue(TEXT("Restore the pending hatch without rerolling"), State->RestoreState(Reopened->WorldState));
    Later = Clock->GetClock();
    Later.GameMinute = State->GetCodexState().Breeding.FindChecked(Fence.ID).ReadyAtMinute;
    Clock->RestoreClock(Later);
    auto* Mastery = Game->GetSubsystem<UICLifeMasterySubsystem>();
    const int32 BeforeHatchXP = Mastery->GetExperience(TEXT("breed"));
    const int32 HatchXP = Mastery->GetMastery(TEXT("breed")).GrantedXP;
    TestTrue(TEXT("Claim a named newborn once"), Activity->ClaimHatch(Fence.ID, TEXT("달별")));
    TestFalse(TEXT("Cannot claim the hatch twice"), Activity->ClaimHatch(Fence.ID, TEXT("두번째")));
    TestTrue(TEXT("The named hatch grants exactly one DT award"), HatchXP > 0 &&
        Mastery->GetExperience(TEXT("breed")) == BeforeHatchXP + HatchXP);
    TestTrue(TEXT("The individual pet can be used through the codex"), Codex->IsPetUnlocked(1000));
    TestEqual(TEXT("Its player-entered Korean name is preserved"), Codex->PetName(1000).ToString(), FString(TEXT("달별")));
    TestTrue(TEXT("Equip the new pet"), Codex->EquipPet(1000, Player.CharacterId));
    TestNotNull(TEXT("The interactable fence WBP parent exists"),
        LoadClass<UICPetActivitiesWidget>(nullptr, TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PetActivities.WBP_IC_PetActivities_C")));
    auto* Definitions = Game->GetSubsystem<UICDefinitionSubsystem>();
    FICDefinitionResult Result;
    const auto* First = Definitions->Find<FICMonsterRow>(TEXT("MON_R01_001"), Result);
    const auto* Last = Definitions->Find<FICMonsterRow>(TEXT("MON_R17_001"), Result);
    TestTrue(TEXT("The regional rise is applied in the real monster DT"), First && Last && Last->CombatStats.MaxHP > 40 * First->CombatStats.MaxHP);
    TestTrue(TEXT("The final stage sword can be found in the real weapon DT"),
        Definitions->Find<FICEquipmentRow>(TEXT("EQU_NEW_SWORD_10"), Result) != nullptr);
    return !HasAnyErrors();
}
#endif
