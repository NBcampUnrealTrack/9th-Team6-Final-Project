// 최종 시련의 맵 진입부터 보스·완료 상태까지 진행을 관리합니다.
// 최종전이 어디까지 진행됐는지 기록해 다음 연출이나 보상과 연결합니다.

#include "Quest/ICFinalTrial.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "Core/Flow/ICLoadingScreenSubsystem.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Save/ICSaveSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Dialogue/ICStoryTextWidget.h"
#include "UI/Framework/ICText.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Components/TextRenderComponent.h"

const UICFinalTrialDefinition* UICFinalTrialSubsystem::GetDefinition() const
{
    if (!Definition) const_cast<UICFinalTrialSubsystem*>(this)->Definition = LoadObject<UICFinalTrialDefinition>(nullptr,
        TEXT("/Game/IsekaiClass/Quest/FinalTrial/DA_FinalTrial.DA_FinalTrial"));
    return Definition;
}
bool UICFinalTrialSubsystem::IsArena() const
{
    const auto* Config = GetDefinition();
    return GetWorld() && Config && !Config->ArenaMap.IsNull() &&
        UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName()) == Config->ArenaMap.GetLongPackageName();
}
bool UICFinalTrialSubsystem::CanEnter() const
{
    const auto* Config = GetDefinition();
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!Config || !State || bEntering || IsArena()) return false;
    const auto World = State->ExportState();
    const auto* Quest = World.Quests.Find(Config->QuestID);
    return World.bPlayerCreated && Quest && Quest->bAccepted && !Quest->bCompleted;
}
FVector UICFinalTrialSubsystem::GetArrivalLocation(const FVector& Otherwise) const
{
    return IsArena() ? GetDefinition()->PlayerArrival.GetLocation() : Otherwise;
}
// 최종 시련 입장을 요청하면 현재 퀘스트와 월드 상태가 조건을 충족하는지 확인합니다.
// 준비가 되면 이후의 입장 연출과 최종전 흐름으로 연결합니다.
bool UICFinalTrialSubsystem::RequestEntry(AICPlayerController* PC)
{
    if (!PC || Story || !CanEnter() || PC->IsDead()) return false;
    auto* Saves = GetGameInstance()->GetSubsystem<UICSaveSubsystem>();
    const auto* Config = GetDefinition();
    if (!Saves || Saves->bSaving || !FPackageName::DoesPackageExist(Config->ArenaMap.GetLongPackageName()))
    { PC->ShowLocalized(ICText::Get(TEXT("FinalTrialNotReady"))); return false; }
    return OpenStory(PC, true);
}
bool UICFinalTrialSubsystem::OpenStory(AICPlayerController* PC, bool Warning)
{
    if (!PC) return false;
    CloseStory();
    auto* StoryClass=LoadClass<UICStoryTextWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_StoryText.WBP_IC_StoryText_C"));
    Story = StoryClass?CreateWidget<UICStoryTextWidget>(PC,StoryClass):nullptr;
    if (!Story) return false;
    if (!Story->AddToPlayerScreen(10000))
    {
        Story = nullptr;
        return false;
    }
    StoryController = PC; bWarning = Warning; Page = 0;
    Story->OnAdvance.AddUniqueDynamic(this, &ThisClass::Advance);
    Story->OnAbort.AddUniqueDynamic(this, &ThisClass::Abort);
    PC->SetMenu(TEXT("FinalTrialStory"));
    PresentPage();
    Story->SetAllowAbort(Warning);
    FInputModeUIOnly Input; Input.SetWidgetToFocus(Story->TakeWidget()); PC->SetInputMode(Input);
    PC->bShowMouseCursor = true; Story->SetKeyboardFocus();
    UGameplayStatics::SetGamePaused(PC, true);
    return true;
}
void UICFinalTrialSubsystem::PresentPage()
{
    if (!Story) return;
    const auto* Config = GetDefinition();
    const int32 Count = bNormalEnding ? Config->FirstEndingTextKeys.Num() : bWarning || !bWon ? 1 : Config->EndingTextKeys.Num();
    const FText Body = bNormalEnding ? ICText::Get(*Config->FirstEndingTextKeys[Page].ToString()) : bWarning ? ICText::Get(TEXT("FinalTrialWarning")) : !bWon ? ICText::Get(TEXT("FinalTrialDeath"))
        : ICText::Get(*Config->EndingTextKeys[Page].ToString());
    Story->Present(ICText::Get(bNormalEnding ? TEXT("NormalEndingTitle") : bWarning ? TEXT("FinalTrialWarningTitle") : bWon ? TEXT("FinalTrialTitle") : TEXT("FinalTrialDeathTitle")),
        FText::GetEmpty(), Body, ICText::Get(bWarning ? TEXT("FinalTrialEnter") : Page + 1 < Count ? TEXT("FinalTrialNext") : bNormalEnding ? TEXT("NormalEndingContinue") : TEXT("FinalTrialFinish")), Page + 1, Count);
}
void UICFinalTrialSubsystem::CloseStory()
{
    if (Story) { Story->RemoveFromParent(); Story = nullptr; }
    if (auto* PC = StoryController.Get()) { PC->SetMenu(TEXT("")); UGameplayStatics::SetGamePaused(PC, false); }
    StoryController.Reset();
}
// 확인 입력이 들어왔을 때 최종 시련의 다음 문장이나 다음 단계로 넘어갑니다.
// 일반 엔딩을 읽는 흐름과 최종전 경고·결과 흐름의 진행 상태를 구분합니다.
void UICFinalTrialSubsystem::Advance()
{
    auto* PC = StoryController.Get();
    if (!PC) return;
    if (bNormalEnding)
    {
        if (++Page < GetDefinition()->FirstEndingTextKeys.Num()) { PresentPage(); return; }
        auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
        auto World = State->ExportState(); World.Flags.Add(TEXT("Story.FirstEndingRead"), true);
        State->ApplyWorldProgress(World); bNormalEnding = false; CloseStory(); return;
    }
    if (bWarning)
    {
        if (!CanEnter()) { CloseStory(); return; }
        auto* Saves = GetGameInstance()->GetSubsystem<UICSaveSubsystem>();
        if (Saves->bSaving) { PC->ShowLocalized(ICText::Get(TEXT("FinalTrialNotReady"))); return; }
        const auto Map = GetDefinition()->ArenaMap;
        GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->FlushParticipants();
        CloseStory(); bEntering = true; Saves->SetAutoSaveSuspended(true);
        GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>()->ShowLoadingThen(PC, FSimpleDelegate::CreateWeakLambda(PC, [PC, Map]
        {
            PC->GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->PrepareForTravel();
            PC->GetGameInstance()->GetSubsystem<UICLoadingScreenSubsystem>()->Arm();
            UGameplayStatics::SetGamePaused(PC, false);
            UGameplayStatics::OpenLevelBySoftObjectPtr(PC, Map);
        }));
        return;
    }
    if (bWon && ++Page < GetDefinition()->EndingTextKeys.Num()) { PresentPage(); return; }
    CloseStory();
    // Return to title without saving or marking a clear. Continue reloads the last village save.
    GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>()->ReturnToTitle(PC);
}
void UICFinalTrialSubsystem::Abort()
{
    if (bWarning) CloseStory(); // Endings cannot be dismissed back into combat.
}
bool UICFinalTrialSubsystem::OnEnemyDefeated(AICEnemyBase* Enemy)
{
    if (!IsArena() || !Enemy || Enemy != TrialEnemy.Get()) return false;
    if (bFinished) return true; // A simultaneous death must never fall through to normal rewards.
    bFinished = true; bWon = true; EndingAt = FPlatformTime::Seconds() + 1.5;
    return true;
}
bool UICFinalTrialSubsystem::OnPlayerDefeated(AICPlayerController* PC)
{
    if (!IsArena()) return false;
    if (bFinished) return true;
    bFinished = true; bWon = false; EndingAt = 0;
    OpenStory(PC, false);
    return true;
}
TStatId UICFinalTrialSubsystem::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UICFinalTrialSubsystem, STATGROUP_Tickables); }
void UICFinalTrialSubsystem::Tick(float)
{
    if (!GetWorld() || !GetWorld()->IsGameWorld() || !GetDefinition()) return;
    if (!IsArena())
    {
        if (EncounterWorld.IsValid()) { EncounterWorld.Reset(); TrialEnemy.Reset(); bSpawned = bFinished = bWon = bEntering = false; }
        auto* PC = Cast<AICPlayerController>(GetWorld()->GetFirstPlayerController());
        if (PC && !Story && !bEntering && !PC->IsMainMenuLevel() && PC->Menu.IsEmpty() && !PC->IsDead()
            && FPlatformTime::Seconds() >= NextStoryCheckAt)
        {
            NextStoryCheckAt = FPlatformTime::Seconds() + 0.5;
            const auto State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
            if (State.Quests.FindRef(TEXT("QST_MAIN_400")).bCompleted && !State.Flags.FindRef(TEXT("Story.FirstEndingRead"))
                && !GetDefinition()->FirstEndingTextKeys.IsEmpty())
            { bNormalEnding = true; OpenStory(PC, false); }
        }
        return;
    }
    if (EncounterWorld.Get() != GetWorld())
    { EncounterWorld = GetWorld(); bEntering = false; bSpawned = bFinished = bWon = false; TrialEnemy.Reset(); }
    auto* PC = Cast<AICPlayerController>(GetWorld()->GetFirstPlayerController());
    if (!PC) return;
    if (bFinished)
    {
        if (!Story && EndingAt > 0 && FPlatformTime::Seconds() >= EndingAt) { EndingAt = 0; OpenStory(PC, false); }
        return;
    }
    auto* Clock = GetGameInstance()->GetSubsystem<UICTimeSubsystem>();
    if (bSpawned || !Clock->IsRunning() || !PC->GetPawn() || !PC->Menu.IsEmpty()) return;
    const auto* Config = GetDefinition();
    UClass* Class = Config->EnemyClass.LoadSynchronous();
    if (!Class) return;
    AICEnemyBase* Enemy = nullptr;
    for (TActorIterator<AICEnemyBase> It(GetWorld()); It; ++It) if (It->ActorHasTag(TEXT("FinalTrial.Enemy"))) { Enemy = *It; break; }
    const bool bNew = Enemy == nullptr;
    if (bNew) Enemy = GetWorld()->SpawnActorDeferred<AICEnemyBase>(Class, Config->MonsterOrigin, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Enemy) return;
    Enemy->bInitializeWhenPlaced = false; Enemy->PlacementGuid.Invalidate();
    if (bNew) UGameplayStatics::FinishSpawningActor(Enemy, Config->MonsterOrigin);
    FICSpawnSlotDefinition Slot; Slot.MonsterID = Config->MonsterID; Slot.LeashRadiusCm = 15000;
    if (!Enemy->InitializeEnemy(TEXT("PLACED_MONSTER_49e5c9824d0b4f3eaa12dc4a7dfee991"), Slot, Config->MonsterOrigin))
    { Enemy->Destroy(); return; }
    TrialEnemy = Enemy; bSpawned = true;
}
void UICFinalTrialSubsystem::Deinitialize() { CloseStory(); Super::Deinitialize(); }
AICFinalTrialDoor::AICFinalTrialDoor() { Action = TEXT("FinalTrial"); Label->SetVisibility(false); }
FText AICFinalTrialDoor::GetInteractionText() const
{
    auto* Flow = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICFinalTrialSubsystem>() : nullptr;
    return Flow && Flow->CanEnter() ? ICText::Get(TEXT("FinalTrialDoor")) : FText::GetEmpty();
}
bool AICFinalTrialDoor::TryInteract_Implementation(AICPlayerController* PC)
{
    auto* Flow = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICFinalTrialSubsystem>() : nullptr;
    return Flow && Flow->RequestEntry(PC);
}
