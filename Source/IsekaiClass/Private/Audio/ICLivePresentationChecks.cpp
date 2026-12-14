// 실행 중에 사용하는 연출이 프로젝트 에셋과 연결됐는지 검사합니다.
// 설정값이 존재하는지만 보는 대신 실제 오브젝트를 만들어 화면·소리 연출의 연결을 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Audio/ICBGMSubsystem.h"
#include "Audio/ICBGMZone.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "UI/Life/ICLifeWidgets.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Life/World/ICPlayerHomeActors.h"
#include "Slate/SGameLayerManager.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Components/TextBlock.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Components/BoxComponent.h"
#include "Widgets/SOverlay.h"
#include "UObject/UObjectIterator.h"

namespace ICSleepPresentationChecks
{
UICSleepChoiceWidget* OpenPickerFor(const AICPlayerController& PC)
{
    for (TObjectIterator<UICSleepChoiceWidget> It; It; ++It)
        if (It->GetOwningPlayer() == &PC && It->GetParent()) return *It;
    return nullptr;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICBGMContextCheck,"IC.Presentation.Music.ZonePriorityAndCombat",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICBGMContextCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();World->InitializeActorsForPlay(FURL(),false);
    auto* Music=World->GetSubsystem<UICBGMSubsystem>();
    if(TestNotNull(TEXT("Game world owns BGM subsystem"),Music))
    {
        auto* Village=World->SpawnActor<AICBGMZone>();Village->Bounds->SetBoxExtent(FVector(1000));Village->MusicRowID=TEXT("BGM_Village");
        auto* Area=World->SpawnActor<AICBGMZone>();Area->Bounds->SetBoxExtent(FVector(100));Area->Priority=20;Area->MusicRowID=TEXT("BGM_Area_01");
        TestEqual(TEXT("Outside every box uses outside music"),Music->ResolveMusicRow(FVector(10000),false),FName(TEXT("BGM_Outside")));
        TestEqual(TEXT("Village uses its row"),Music->ResolveMusicRow(FVector(500),false),FName(TEXT("BGM_Village")));
        TestEqual(TEXT("Higher priority area overrides village"),Music->ResolveMusicRow(FVector::ZeroVector,false),FName(TEXT("BGM_Area_01")));
        TestEqual(TEXT("Combat overrides area music"),Music->ResolveMusicRow(FVector::ZeroVector,true),FName(TEXT("BGM_Combat")));
        TestEqual(TEXT("Combat end returns to current area"),Music->ResolveMusicRow(FVector::ZeroVector,false),FName(TEXT("BGM_Area_01")));
        Music->SetMusicOverride(TEXT("BGM_Area_02"));TestEqual(TEXT("Preview/quest override supported"),Music->ResolveMusicRow(FVector::ZeroVector,false),FName(TEXT("BGM_Area_02")));Music->ClearMusicOverride();
        auto* Table=Music->MusicTable.LoadSynchronous();TestTrue(TEXT("Editable five-context BGM DT exists"),Table&&Table->GetRowNames().Num()>=5);
        if(Table)for(const auto& ID:Table->GetRowNames())if(const auto* Row=Table->FindRow<FICBGMRow>(ID,TEXT("Test")))TestTrue(TEXT("Authored music resolves to a project asset"),Row->Music.LoadSynchronous()!=nullptr);
    }
    GI->Shutdown();World->DestroyWorld(false);return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICClockPresentationCheck,"IC.Presentation.HUDClock",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICClockPresentationCheck::RunTest(const FString&)
{
    TestEqual(TEXT("Clock starts with day and two-digit time"),UICGameplayWidget::FormatGameClock(480).ToString(),FString(TEXT("1일차  08:00")));
    TestEqual(TEXT("Midnight advances day"),UICGameplayWidget::FormatGameClock(1440).ToString(),FString(TEXT("2일차  00:00")));
    TestEqual(TEXT("Minute updates correctly"),UICGameplayWidget::FormatGameClock(1505).ToString(),FString(TEXT("2일차  01:05")));
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNPCBedAccessCheck,"IC.Presentation.NPCBedAffinityAndOccupancy",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICNPCBedAccessCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();auto& Context=*GEngine->GetWorldContextFromWorld(World);
    auto* Viewport=NewObject<UGameViewportClient>(GEngine);Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);
    PRAGMA_DISABLE_DEPRECATION_WARNINGS
    Viewport->SetViewportOverlayWidget(nullptr,SNew(SOverlay));
    PRAGMA_ENABLE_DEPRECATION_WARNINGS
    World->InitializeActorsForPlay(FURL(),false);
    auto* PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
    auto* Pawn=World->SpawnActor<AICPlayerCharacter>();PC->Possess(Pawn);PC->bCreated=true;PC->Menu.Empty();
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("침대 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Initial.Characters.Add(Player.CharacterId,Player);State->RestoreState(Initial);
    Pawn->InitializeState(Player.CharacterId);Pawn->Inventory->BindWorldState(State);auto* Time=GI->GetSubsystem<UICTimeSubsystem>();Time->SetRunning(true);Time->SetMenuPaused(false);
    auto* Bed=World->SpawnActor<AICLifeObjectActor>();Bed->ObjectType=EICLifeObjectType::Bed;Bed->OwnerNPCID=TEXT("NPC_R01_001");Bed->ObjectID=TEXT("TEST_OWNER_BED");
    State->EnsureCharacter(Bed->OwnerNPCID,EICCharacterKind::Recruitable);State->SetAffinity(Bed->OwnerNPCID,200);
    TestFalse(TEXT("Exactly 200 affinity is insufficient for NPC bed"),Bed->TryInteract(PC));
    State->SetAffinity(Bed->OwnerNPCID,201);
    TestTrue(TEXT("An empty bed unlocks above 200"),Bed->TryInteract(PC));
    if (auto* Picker = ICSleepPresentationChecks::OpenPickerFor(*PC); TestNotNull(TEXT("NPC bed opens the picker"), Picker))
    {
        Picker->Choose(240);
        Picker->Confirm();
    }
    TestTrue(TEXT("Confirmed sleep transition starts"),Pawn->LifeActions->IsSleeping());TestTrue(TEXT("Bed is reserved throughout sleep"),Bed->IsPlayerLocked());
    Pawn->LifeActions->EndWork();TestFalse(TEXT("Waking releases bed"),Bed->IsPlayerLocked());
    auto* NPC=World->SpawnActor<AICNPCBase>();
    // This fixture drives the sleep occupancy directly without a level StateTree context.
    NPC->AIControllerClass = nullptr;
    NPC->InitializeNPC(Bed->OwnerNPCID);NPC->SetActorLocation(Bed->GetActorLocation());
    FICClockState Night;Night.GameMinute=60;Time->RestoreClock(Night);NPC->LifeObjectUser->RefreshRoutine(true);NPC->LifeObjectUser->SetFloorSleeping(true);
    TestTrue(TEXT("Actual sleeping NPC is detected"),NPC->IsSleepingForInteraction());TestEqual(TEXT("Sleeping NPC exposes only sleeping text"),NPC->GetInteractionText().ToString(),FString(TEXT("(자는 중)")));
    TestFalse(TEXT("Sleeping NPC cannot open dialogue"),NPC->TryInteract(PC));TestFalse(TEXT("Player cannot use an occupied bed"),Bed->TryInteract(PC));
    NPC->LifeObjectUser->ReleaseAll(TEXT("TestDone"));NPC->ReleaseForLoad();Pawn->ReleaseForLoad();GI->Shutdown();World->DestroyWorld(false);return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICSleepSummaryCheck,"IC.Presentation.SleepSummary",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICSleepSummaryCheck::RunTest(const FString&)
{
    auto* GI = NewObject<UGameInstance>(GEngine);
    GI->InitializeStandalone();
    auto* World = GI->GetWorld();
    auto& Context = *GEngine->GetWorldContextFromWorld(World);
    auto* Viewport = NewObject<UGameViewportClient>(GEngine);
    Context.GameViewport = Viewport;
    Viewport->Init(Context, GI, false);
    const auto Layers = SNew(SGameLayerManager);
    Viewport->SetGameLayerManager(Layers);
    const auto Overlay = SNew(SOverlay);
    PRAGMA_DISABLE_DEPRECATION_WARNINGS
    Viewport->SetViewportOverlayWidget(nullptr, Overlay);
    PRAGMA_ENABLE_DEPRECATION_WARNINGS
    World->InitializeActorsForPlay(FURL(), false);
    auto* PC = World->SpawnActor<AICPlayerController>();
    FString Error;
    PC->SetPlayer(GI->CreateLocalPlayer(0, Error, false));
    auto* Pawn = World->SpawnActor<AICPlayerCharacter>();
    PC->Possess(Pawn);
    PC->bCreated = true;
    PC->Menu.Empty();
    auto* State = GI->GetSubsystem<UICWorldStateSubsystem>();
    FICWorldState Initial;
    Initial.bPlayerCreated = true;
    Initial.PlayerName = TEXT("침대 검증");
    Initial.FirstSkill = TEXT("SKL_NPC_R01_002");
    FICCharacterState Player;
    Player.CharacterId = UICWorldStateSubsystem::PlayerId();
    Player.Kind = EICCharacterKind::Player;
    Initial.Characters.Add(Player.CharacterId, Player);
    State->RestoreState(Initial);
    Pawn->EnableCombat(true, true);
    Pawn->InitializeState(Player.CharacterId);
    Pawn->Inventory->BindWorldState(State);
    TestTrue(TEXT("Player stats are connected as the live state participant"), State->RegisterStateParticipant(Player.CharacterId, PC));
    auto* Time = GI->GetSubsystem<UICTimeSubsystem>();
    auto* Bed = World->SpawnActor<AICPlayerBed>();
    TestTrue(TEXT("The actual player bed opens its picker"), Bed->TryInteract(PC));
    if (auto* Picker = ICSleepPresentationChecks::OpenPickerFor(*PC); TestNotNull(TEXT("Player bed picker is mounted"), Picker))
        Picker->Close();
    const auto FindSummary = [PC]() -> UICSleepSummaryWidget*
    {
        for (TObjectIterator<UICSleepSummaryWidget> It; It; ++It)
            if (It->GetOwningPlayer() == PC && It->IsInViewport()) return *It;
        return nullptr;
    };
    TestNull(TEXT("Cancelling sleep before recovery leaves no notification"), FindSummary());
    auto* Ability = Pawn->GetICAbilitySystem();
    const auto Vitals = Ability->Capture();
    Ability->SetVitals(Vitals.MaxHP - 45, Vitals.MaxMP, Vitals.MaxSP - 30);
    FICClockState Late; Late.GameMinute = 1350; Time->RestoreClock(Late);
    TestTrue(TEXT("Player can rest again after cancelling"), Bed->TryInteract(PC));
    if (auto* Picker = ICSleepPresentationChecks::OpenPickerFor(*PC); TestNotNull(TEXT("Player can pick four hours"), Picker))
    {
        Picker->Choose(240);
        Picker->Confirm();
    }
    Pawn->LifeActions->TickComponent(.6f, LEVELTICK_All, nullptr);
    TestNull(TEXT("Summary waits until the wake fade finishes"), FindSummary());
    Pawn->LifeActions->TickComponent(1.f, LEVELTICK_All, nullptr);
    if (auto* Summary = FindSummary(); TestNotNull(TEXT("Waking shows a mounted summary widget"), Summary))
    {
        const auto Read = [Summary](FName Name)
        {
            const auto* Label = Cast<UTextBlock>(Summary->GetWidgetFromName(Name));
            return Label ? Label->GetText().ToString() : FString();
        };
        TestEqual(TEXT("Clock range wraps past midnight"), Read(TEXT("TXT_SleepTimeRange")), FString(TEXT("22:30 → 02:30")));
        const auto Recovery = Read(TEXT("TXT_SleepRecovery"));
        TestTrue(TEXT("The gained HP and SP are shown"), Recovery.Contains(TEXT("45")) && Recovery.Contains(TEXT("30")));
        Summary->RemoveFromParent();
    }

    Pawn->ReleaseForLoad();
    GI->Shutdown();
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
