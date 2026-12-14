// 타이틀에서 월드 파티션 맵으로 들어가는 실제 플레이를 검증합니다.
// 새 게임, 지역 워프, 저장과 이어하기처럼 구역이 로드되어야 하는 흐름을 테스트합니다.

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Tests/AutomationEditorCommon.h"
#include "PlayInEditorDataTypes.h"
#include "Widgets/SWindow.h"
#include "Framework/Application/SlateApplication.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/UniformGridPanel.h"
#include "Components/Slider.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Audio/ICBGMSubsystem.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "UI/MainMenu/ICMainMenuWidget.h"
#include "UI/CharacterCreate/ICCharacterCreateWidget.h"
#include "UI/Framework/ICPrologueWidget.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Gameplay/ICCombatFeedbackWidget.h"
#include "UI/Gameplay/ICGatherProgressWidget.h"
#include "UI/Codex/ICPetActivitiesWidget.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Codex/ICCodexSubsystem.h"
#include "Quest/ICQuestGuideComponent.h"
#include "UI/Gameplay/ICPartyMenuWidget.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "UI/Gameplay/ICHungerBubble.h"
#include "UI/Map/ICMapTextureImage.h"
#include "UI/Map/ICMapWidget.h"
#include "UI/Map/ICAtlasMapView.h"
#include "UI/Map/ICAtlasMapMask.h"
#include "UI/Settings/ICSettingsWidget.h"
#include "UI/Settings/ICUnstuckWidget.h"
#include "InputMappingContext.h"
#include "InputKeyEventArgs.h"
#include "EnhancedInputSubsystems.h"
#include "NavigationPath.h"
#include "UI/Dialogue/ICDialogueEntryWidget.h"
#include "UI/Dialogue/ICNPCDialogueWidget.h"
#include "UI/Dialogue/ICNPCGiftWidget.h"
#include "Character/Animation/ICFacialAnimationComponent.h"
#include "Components/VerticalBox.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/VFX/ICCombatVFX.h"
#include "Combat/VFX/ICCombatAssetCache.h"
#include "NiagaraSystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "AI/ICAIController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Life/World/ICLifeActor.h"
#include "Life/World/ICFishingWaterArea.h"
#include "Life/Production/ICGatheringSubsystem.h"
#include "Life/Crafting/ICGrowthDesk.h"
#include "Life/World/ICPlayerHomeActors.h"
#include "Codex/ICPetFence.h"
#include "Life/World/ICPlayerHouse.h"
#include "UI/Life/ICPlayerHouseWidget.h"
#include "UI/Life/ICStorageWidget.h"
#include "UI/Life/ICLifeWidgets.h"
#include "UI/Life/ICGrowthDeskWidget.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Time/ICTimeSubsystem.h"
#include "Save/ICSaveSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/Warp/ICWarpStone.h"
#include "World/Warp/ICPartyWarpComponent.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "HAL/PlatformMemory.h"
#include "HAL/IConsoleManager.h"
#include "World/Streaming/ICDestinationStreaming.h"

namespace ICWPCheck
{
FString CaptureDirectory()
{
    FString Directory;
    if (FParse::Value(FCommandLine::Get(), TEXT("-ICWPStartupOutput="), Directory))
        return Directory;
    return TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/WorldPartition_20261207/Startup");
}

const FString Output = CaptureDirectory();
struct FGameFrame
{
    TArray<FColor> Pixels;
    FIntVector Size;
    double At = 0.0;
    float Angle = 0.0f;
};
bool ReadGameWindow(UWorld* World, FGameFrame& Frame)
{
    auto* Viewport=World?World->GetGameViewport():nullptr;
    const auto Window=Viewport?Viewport->GetWindow():TSharedPtr<SWindow>();
    return Window.IsValid() && FSlateApplication::Get().TakeScreenshot(Window.ToSharedRef(), Frame.Pixels, Frame.Size);
}
bool WriteGameFrame(const FGameFrame& Frame, const FString& Filename)
{
    TArray64<uint8> PNG;
    FImageUtils::PNGCompressImageArray(Frame.Size.X, Frame.Size.Y, Frame.Pixels, PNG);
    IFileManager::Get().MakeDirectory(*Output,true);
    return FFileHelper::SaveArrayToFile(PNG,*(Output/Filename));
}
bool CaptureGameWindow(UWorld* World,const TCHAR* Filename)
{
    FGameFrame Frame;
    return ReadGameWindow(World, Frame) && WriteGameFrame(Frame, Filename);
}

bool ClickWidget(UWorld& World, UWidget* Widget, TOptional<FVector2D> AtlasUV = {})
{
    auto* Client = World.GetGameViewport();
    const auto Window = Client ? Client->GetWindow() : nullptr;
    if (!Widget || !Window || !Widget->IsVisible()) return false;
    const auto Geometry = Widget->GetCachedGeometry();
    const FVector2D Size = Geometry.GetLocalSize();
    if (Size.GetMin() <= 1.) return false;
    FVector2D Local = Size * .5;
    if (AtlasUV)
    {
        const auto Art = ICAtlasMapMask::ArtSize;
        const FVector2D Bounds = Art * FMath::Min(Size.X / Art.X, Size.Y / Art.Y);
        Local = (Size - Bounds) * .5 + *AtlasUV * Bounds;
    }
    const FVector2D At = Geometry.LocalToAbsolute(Local);
    auto& Slate = FSlateApplication::Get();
    const FVector2D From = Slate.GetCursorPos();
    Slate.SetCursorPos(At);
    Slate.ProcessMouseMoveEvent(FPointerEvent(0, At, From, {}, EKeys::Invalid, 0, FModifierKeysState()));
    Slate.ProcessMouseButtonDownEvent(Window->GetNativeWindow(),
        FPointerEvent(0, At, At, {EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0, FModifierKeysState()));
    Slate.ProcessMouseButtonUpEvent(FPointerEvent(0, At, At, {}, EKeys::LeftMouseButton, 0, FModifierKeysState()));
    return true;
}
AICEnemyBase* StageMonsterHUDPreview(FAutomationTestBase& Test, UWorld& World, AICPlayerController& PC, AICPlayerCharacter& Player)
{
    auto* Definitions = Player.GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    FVector Eye;
    FRotator Rotation;
    PC.GetPlayerViewPoint(Eye, Rotation);
    const auto Facing = FRotator(0, Rotation.Yaw, 0);
    const FVector Forward = Facing.Vector();
    const FVector Right = FRotationMatrix(Facing).GetUnitAxis(EAxis::Y);
    auto Spawn = [&](FName ID, FName SpawnID, double ForwardOffset, double RightOffset) -> AICEnemyBase*
    {
        FICDefinitionResult Lookup;
        const auto* Definition = Definitions->Find<FICMonsterRow>(ID, Lookup);
        if (!Definition) return nullptr;
        FVector Position = Player.GetActorLocation() + Forward * ForwardOffset + Right * RightOffset;
        FHitResult Ground;
        FCollisionQueryParams Trace(SCENE_QUERY_STAT(MonsterHUDPreviewGround), false, &Player);
        if (World.LineTraceSingleByChannel(Ground, Position + FVector(0,0,900), Position - FVector(0,0,900), ECC_Visibility, Trace))
            Position.Z = Ground.ImpactPoint.Z + Player.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        FActorSpawnParameters SpawnParams;
        SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FTransform Origin((Facing + FRotator(0,160,0)).Quaternion(), Position);
        auto* Enemy = World.SpawnActor<AICEnemyBase>(Definition->PawnClass.LoadSynchronous(), Origin, SpawnParams);
        FICSpawnSlotDefinition Slot;
        Slot.MonsterID = ID;
        if (!Enemy || !Enemy->InitializeEnemy(SpawnID, Slot, Origin)) return nullptr;
        if (auto* AI = Cast<AICAIController>(Enemy->GetController()))
        {
            AI->StopExecution();
            if (Definition->Kind == EICMonsterKind::Normal) AI->SetMonsterBehaviorTarget(&Player);
        }
        return Enemy;
    };
    auto* Normal = Spawn(TEXT("MON_R01_001"), TEXT("MONSTER_HUD_DEMO_NORMAL"), 235, 130);
    auto* Boss = Spawn(TEXT("MON_R01_BOSS_001"), TEXT("MONSTER_HUD_DEMO_BOSS"), 1050, 785);
    if (!Test.TestNotNull(TEXT("Real ordinary monster spawns for HUD capture"), Normal) ||
        !Test.TestNotNull(TEXT("Real regional boss spawns for HUD capture"), Boss) ||
        !Test.TestNotNull(TEXT("Player uses the live HUD Blueprint"), PC.Screen.Get())) return nullptr;
    const auto SetHealth = [](UICAbilitySystemComponent& ASC, float Ratio)
    {
        const auto Vitals = ASC.Capture();
        ASC.SetVitals(Vitals.MaxHP * Ratio, Vitals.MP, Vitals.SP);
    };
    auto* NormalASC = Normal->GetICAbilitySystem();
    auto* BossASC = Boss->GetICAbilitySystem();
    SetHealth(*NormalASC, .68f);
    SetHealth(*BossASC, .654f);
    Test.TestTrue(TEXT("Ordinary monster gains a shield"), NormalASC->ApplyStatus(TEXT("STE_ATLAS_36"), NormalASC));
    Test.TestTrue(TEXT("Ordinary monster is slowed"), NormalASC->ApplyStatus(TEXT("STE_ATLAS_30"), Player.GetICAbilitySystem()));
    Test.TestTrue(TEXT("Boss gains a shield"), BossASC->ApplyStatus(TEXT("STE_ATLAS_36"), BossASC));
    Test.TestTrue(TEXT("Boss is slowed"), BossASC->ApplyStatus(TEXT("STE_ATLAS_30"), Player.GetICAbilitySystem()));
    Test.TestTrue(TEXT("Boss starts burning"), BossASC->ApplyStatus(TEXT("STE_ATLAS_29"), Player.GetICAbilitySystem()));
    PC.NotifyPlayerHitEnemy(Boss);
    PC.Screen->RefreshTargetInfo();
    Normal->Tick(0);
    Test.TestTrue(TEXT("Ordinary bar appears over the monster"), Normal->HealthBar->IsVisible());
    Test.TestFalse(TEXT("Boss has no duplicate overhead bar"), Boss->HealthBar->IsVisible());
    if (const auto* BossBar = PC.Screen->GetWidgetFromName(TEXT("HUD_BossBar")); Test.TestNotNull(TEXT("Live HUD contains the boss panel"), BossBar))
        Test.TestEqual(TEXT("Boss bar is visible on the live HUD"), BossBar->GetVisibility(), ESlateVisibility::HitTestInvisible);
    return Normal;
}
class FRun final : public IAutomationLatentCommand
{
public:
    explicit FRun(FAutomationTestBase* InTest, bool bInFirstQuestOnly = false)
        : Test(InTest), Started(FPlatformTime::Seconds()), bFirstQuestOnly(bInFirstQuestOnly),
          bStarterRanchOnly(FParse::Param(FCommandLine::Get(), TEXT("ICWPStarterRanchOnly"))),
          bBagOnly(FParse::Param(FCommandLine::Get(), TEXT("ICWPBagOnly"))),
          bSessionOnly(FParse::Param(FCommandLine::Get(), TEXT("ICWPSessionOnly"))),
          bMinimapOnly(FParse::Param(FCommandLine::Get(), TEXT("ICWPMinimapOnly"))),
          bHungerOnly(FParse::Param(FCommandLine::Get(), TEXT("ICWPHungerOnly"))),
          bHungerFemale(FParse::Param(FCommandLine::Get(), TEXT("ICWPHungerFemale"))) {}
    bool Update() override
    {
        const double Now=FPlatformTime::Seconds();
        const double Timeout = bFirstQuestOnly || bMinimapOnly || bHungerOnly ? 180.0 : 1200.0;
        if (Now - Started > Timeout)
        {
            Test->AddError(FString::Printf(TEXT("WP startup/streaming checks timed out at stage %d"), Stage));
            return Finish();
        }
        UWorld* World=GEditor?GEditor->PlayWorld:nullptr;
        auto* PC=World?Cast<AICPlayerController>(UGameplayStatics::GetPlayerController(World,0)):nullptr;
        if(!PC)return false;
        auto* Flow=PC->GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>();
        if(Flow->Phase==EICGameFlowPhase::Failed){Test->AddError(Flow->LastError);return Finish();}
        if(Stage==0)
        {
            if(!PC->IsMainMenuLevel())return false;
            TArray<UUserWidget*> Widgets;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Widgets,UICMainMenuWidget::StaticClass(),false);
            for(auto* W:Widgets)
            {
                auto* Menu=Cast<UICMainMenuWidget>(W);if(!Menu||!Menu->IsActivated())continue;
                auto* Button=Cast<UButton>(Menu->GetWidgetFromName(TEXT("BTN_Start")));if(!Button)return false;
                if(!bFirstQuestOnly&&!bHungerOnly&&!bCapturedTitle){Test->TestTrue(TEXT("Capture actual title window"),CaptureGameWindow(World,TEXT("01_Title.png")));bCapturedTitle=true;return false;}
                Test->TestNull(TEXT("L_Title starts with menu and no pawn"),PC->GetPawn());
                Test->TestTrue(TEXT("Isolate test saves"),PC->GetSaves()->ConfigureServices(PC->GetWorldState(),PC->GetTime(),TEXT("IC_Test_WP_")+FGuid::NewGuid().ToString(EGuidFormats::Digits)));
                if (bFirstQuestOnly || bHungerOnly)
                {
                    Flow->BeginQuestions();
                    FICCreationAnswers Draft;
                    Draft.Name = bHungerOnly ? TEXT("이세계클래스") : TEXT("QuestTest");
                    Draft.Gender = bHungerOnly && bHungerFemale ? 1 : 0;
                    Draft.Story = 1;
                    Draft.Music = 3;
                    Draft.Happiness = 0;
                    Flow->SetAnswers(Draft);
                    if (!Test->TestTrue(TEXT("Start a new game from the title world"), Flow->BeginNewGame(PC))) return true;
                    Next(2);
                    return false;
                }
                Button->OnClicked.Broadcast();Next(1);return false;
            }
            return false;
        }
        if(Stage==1)
        {
            if(Flow->Phase==EICGameFlowPhase::Prologue||Flow->Phase==EICGameFlowPhase::Loading||Flow->Phase==EICGameFlowPhase::Initializing||Flow->Phase==EICGameFlowPhase::Playing)
            {Next(2);return false;}
            auto* Wizard=PC->CharacterCreateScreen.Get();if(!Wizard||Now-StageAt<.5)return false;
            const int32 Step=Wizard->GetStep();
            if(Step==0)
            {
                auto Identity = Flow->Answers;
                Identity.Name = TEXT("월드검증");
                Identity.Gender = 0;
                Flow->SetAnswers(Identity);
                Wizard->RefreshState();
                Wizard->Next();
                if (!Test->TestEqual(TEXT("Initial identity advances to the questions"), Wizard->GetStep(), 2))
                    return Finish();
            }
            else {const int32 Answers[]={0,0,1,3,0};Wizard->SelectAnswer(Answers[FMath::Clamp(Step,1,4)]);}
            StageAt=Now;
            if(Flow->Phase==EICGameFlowPhase::Prologue)Next(2);
            return false;
        }
        if(Stage==2)
        {
            TArray<UUserWidget*> Widgets;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Widgets,UICPrologueWidget::StaticClass(),false);
            for(auto* W:Widgets)if(auto* P=Cast<UICPrologueWidget>(W);P&&P->IsVisible())P->HandleProgressKey(FKeyEvent(EKeys::H,FModifierKeysState(),0,false,0,0));
            if(Flow->Phase==EICGameFlowPhase::Playing&&PC->bCreated&&PC->Menu.IsEmpty())Next(3);
            return false;
        }
        if(Stage==7)
        {
            if(!PC->IsMainMenuLevel()||PC->Menu!=TEXT("MainMenu"))return false;
            Test->TestTrue(TEXT("Continue accepts the isolated distant save"),PC->ContinueLatestSave());Next(8);return false;
        }
        auto* Player=Cast<AICPlayerCharacter>(PC->GetPawn());if(!Player)return false;
        auto* Partition=World->GetSubsystem<UWorldPartitionSubsystem>();
        if(Stage==3)
        {
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWPPerformanceCapture")))
                return CapturePerformance(*World, *PC, *Player, Now, Partition);
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWPWalkCapture")))
                return CaptureWalkPerformance(*World, *PC, *Player, Now, Partition);
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWPRouteCapture")))
                return CapturePerformanceRoute(*World, *PC, *Player, Now, Partition);
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWPWorkGripReview")))
                return ReviewWorkGrip(*World,*PC,*Player,Now,Partition);
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWPLifeUIPreview")))
            {
                if (Now-StageAt<7. || !Partition || !Partition->IsAllStreamingCompleted()) return false;
                Test->TestTrue(TEXT("The actual autosave succeeds in the isolated live game"),PC->GetSaves()->SaveSlotSynchronously(0));
                auto* State=PC->GetWorldState();
                auto Progress=State->ExportState();
                const FName Hunt(TEXT("QST_MAIN_014"));
                auto& Quest=Progress.Quests.FindOrAdd(Hunt);
                Quest.bAccepted=true;Quest.bStarted=true;
                Quest.AcceptedAtGameMinute=PC->GetTime()->GetClock().GameMinute+1.;
                if (!Test->TestTrue(TEXT("Track a real regional monster quest"),State->ApplyWorldProgress(Progress))) return Finish();
                Player->QuestGuide->SetQuestGuideEnabled(Hunt,true);
                const auto& Target=Player->QuestGuide->GetGuidedTargetLocation();
                Test->TestTrue(TEXT("Defeat objective resolves a location before the enemy spawns"),
                    Target.IsSet() && FVector::Dist2D(*Target,Player->GetActorLocation())>1000.);
                FICItemAmount Apple;Apple.ItemID=TEXT("ITM_PLAN_PROLOGUE_APPLE_TEA_01");Apple.Count=3;
                State->OnMonsterRewardReceived.Broadcast(4000,{Apple},NAME_None,0);
                auto* Type=LoadClass<UICGatherProgressWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_GatherProgress.WBP_IC_GatherProgress_C"));
                auto* Gauge=Type?CreateWidget<UICGatherProgressWidget>(PC,Type):nullptr;
                if (!Test->TestNotNull(TEXT("Live WBP for gathering and fishing"),Gauge)) return Finish();
                Gauge->SetGatherProgress(INVTEXT("채집"),.58f);
                Gauge->AddToPlayerScreen(20);
                LifePreviewGauge=Gauge;
                Next(69);
                return false;
            }
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWPTravelMenuPreview")))
            {
                if (Now - StageAt < 5 || !Partition || !Partition->IsAllStreamingCompleted()) return false;
                const APostProcessVolume* Exposure = nullptr;
                for (TActorIterator<APostProcessVolume> It(World); It; ++It)
                    if (It->bUnbound && It->bEnabled && It->BlendWeight > 0.f && It->Settings.bOverride_AutoExposureMinBrightness &&
                        It->Settings.bOverride_AutoExposureMaxBrightness && (!Exposure || It->Priority > Exposure->Priority))
                        Exposure = *It;
                if (Test->TestNotNull(TEXT("The outdoor exposure volume is active"), Exposure))
                    Test->TestEqual(TEXT("The highest priority outdoor EV is fixed"), Exposure->Settings.AutoExposureMinBrightness, Exposure->Settings.AutoExposureMaxBrightness);
                Test->TestEqual(TEXT("R01 resolves its own lake music"), World->GetSubsystem<UICBGMSubsystem>()->ResolveMusicRow(Player->GetActorLocation(), false), FName(TEXT("BGM_R01")));
                Test->TestTrue(TEXT("Capture the village before opening menus"), CaptureGameWindow(World, TEXT("02_R01.png")));
                PC->SetMenu(TEXT("Inventory"));
                Next(54);
                return false;
            }
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWPSleepPreview")))
            {
                if (Now - StageAt < 7 || !Partition || !Partition->IsAllStreamingCompleted()) return false;
                const bool bShadowReview = FParse::Param(FCommandLine::Get(), TEXT("ICWPVSMReview"));
                if (bShadowReview)
                {
                    // 두 조건에서 해상도와 그림자 품질을 고정하고 임시 테스트 슬롯만 사용합니다.
                    PC->GetSaves()->SetAutoSaveSuspended(true);
                    for (const TCHAR* Command : {TEXT("sg.ShadowQuality 3"), TEXT("r.ScreenPercentage 100"),
                        TEXT("r.SecondaryScreenPercentage.GameViewport 100"), TEXT("r.DynamicRes.OperationMode 0"),
                        TEXT("r.AntiAliasingMethod 4"), TEXT("r.VSync 0"), TEXT("t.MaxFPS 60"),
                        TEXT("r.Editor.Viewport.OverridePIEScreenPercentage 0")})
                        PC->ConsoleCommand(Command);
                    const auto* CoarsePages = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages"));
                    const auto* VSM = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.Enable"));
                    Test->TestTrue(TEXT("Virtual Shadow Maps are enabled for the sleep comparison"), VSM && VSM->GetInt() == 1);
                    UE_LOG(LogTemp, Display, TEXT("IC VSM sleep review coarse pages %d"), CoarsePages ? CoarsePages->GetInt() : -1);
                    // 침대 쪽으로 카메라를 옮기는 첫 프레임부터 수면 종료까지 기록합니다.
                    ShadowCaptureStart = GFrameCounter;
                    PC->ConsoleCommand(TEXT("r.Shadow.Virtual.AccumulateStats 421"));
                    PC->ConsoleCommand(TEXT("r.Shadow.Virtual.NonNanite.NumPageAreaDiagSlots 8"));
#if CSV_PROFILER
                    FCsvProfiler::Get()->BeginCapture(420, Output, TEXT("SleepFrames.csv"));
#endif
                }
                TActorIterator<AICPlayerHouse> Sign(World);
                if (!Test->TestTrue(TEXT("The player's cottage is loaded"), bool(Sign))) return Finish();
                for (TActorIterator<AICLifeObjectActor> It(World); It; ++It)
                    if (It->GetOwner() == *Sign && It->ObjectType == EICLifeObjectType::Bed)
                    {
                        SleepPreviewBed = *It;
                        break;
                    }
                auto* Bed = SleepPreviewBed.Get();
                if (!Test->TestNotNull(TEXT("The installed player bed is available"), Bed)) return Finish();
                const auto Plot = Sign->GetPlotTransform();
                const FVector BedLocation = Bed->GetActorLocation();
                const FVector Interior = Plot.TransformPosition(FVector(6540, -1400, 0));
                const FVector Direction = (Interior - BedLocation).GetSafeNormal2D();
                FVector At = BedLocation + Direction * 155.;
                At.Z = Sign->GetCottageFloorZ() + Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
                Player->GetCharacterMovement()->StopMovementImmediately();
                Player->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
                const FRotator Facing(-12., (-Direction).Rotation().Yaw, 0.);
                Player->SetActorRotation(Facing.Yaw == 0. ? FRotator::ZeroRotator : FRotator(0., Facing.Yaw, 0.));
                PC->SetControlRotation(Facing);
                auto Clock = PC->GetTime()->GetClock();
                Clock.GameMinute = bShadowReview ? 484. : 1350.;
                PC->GetTime()->RestoreClock(Clock);
                Next(49);
                return false;
            }
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWPMonsterHUDPreview")))
            {
                if (Now - StageAt < 7 || !Partition || !Partition->IsAllStreamingCompleted()) return false;
                MonsterHUDPreviewEnemy = StageMonsterHUDPreview(*Test, *World, *PC, *Player);
                if (!MonsterHUDPreviewEnemy.IsValid()) return Finish();
                Next(48);
                return false;
            }
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWPStoragePreview")))
            {
                if (Now - StageAt < 7 || !Partition || !Partition->IsAllStreamingCompleted()) return false;
                TActorIterator<AICPlayerHouse> Sign(World);
                auto* Inventory = PC->GetInventory();
                if (!Sign || !Inventory) return Finish();
                const FName Home(TEXT("PlayerHome"));
                Inventory->EnsureStorage(Home);
                auto Snapshot = Inventory->GetSnapshot();
                Snapshot.Bag.Slots.Init(FPlayerItemInstance{}, 40);
                for (auto& Binding : Snapshot.QuickSlots) Binding = NAME_None;
                auto& Chest = Snapshot.Storage.FindChecked(Home).Slots;
                Chest.Init(FPlayerItemInstance{}, 40);
                const TPair<const TCHAR*, int32> BagItems[] = {
                    {TEXT("ITM_PLAN_PROLOGUE_APPLE_TEA_01"),5}, {TEXT("ITM_NEW_CROP_R01_02"),5},
                    {TEXT("ITM_FSH_NEW_R01_01"),8}, {TEXT("ITM_NEW_R01_RANCH_01"),3}, {TEXT("ITM_NEW_CROP_R01_03"),11},
                    {TEXT("ITM_NEW_CROP_R01_04"),6}, {TEXT("ITM_FSH_NEW_R01_02"),1}, {TEXT("ITM_FSH_NEW_R01_03"),8},
                    {TEXT("ITM_NEW_R01_RANCH_02"),3}, {TEXT("ITM_NEW_R01_RANCH_03"),10}, {TEXT("ITM_NEW_R01_RANCH_04"),5},
                    {TEXT("ITM_NEW_R03_G06"),3}, {TEXT("ITM_NEW_R03_G05"),8}, {TEXT("ITM_NEW_R03_G01"),4}
                };
                const TPair<const TCHAR*, int32> ChestItems[] = {
                    {TEXT("ITM_NEW_TREE_R01"),6}, {TEXT("ITM_NEW_R01_M01"),4}, {TEXT("ITM_NEW_R01_M02"),5},
                    {TEXT("ITM_NEW_R01_M05"),9}, {TEXT("ITM_NEW_R01_M03"),7}, {TEXT("ITM_NEW_R02_M01"),11},
                    {TEXT("ITM_NEW_R01_M04"),2}, {TEXT("ITM_NEW_R02_M02"),6}, {TEXT("ITM_NEW_CROP_R01_01"),12},
                    {TEXT("ITM_NEW_CROP_R01_05"),7}, {TEXT("ITM_NEW_R03_G01"),4}, {TEXT("ITM_NEW_R01_RANCH_05"),12},
                    {TEXT("ITM_NEW_R03_G02"),1}, {TEXT("ITM_NEW_R02_G04"),4}
                };
                const auto Seed = [Inventory](TArray<FPlayerItemInstance>& Slots, TConstArrayView<TPair<const TCHAR*,int32>> Items)
                {
                    int32 Index = 0;
                    for (const auto& Item : Items)
                        if (Inventory->Find(FName(Item.Key)))
                        {
                            auto& Entry = Slots[Index++];
                            Entry.ItemID = FName(Item.Key);
                            Entry.Count = Item.Value;
                            Entry.InstanceID = FGuid::NewGuid();
                        }
                };
                Seed(Snapshot.Bag.Slots, BagItems);
                Seed(Chest, ChestItems);
                if (!Test->TestTrue(TEXT("Prepare live sample items for the storage screenshot"), Inventory->ApplySnapshot(Snapshot))) return Finish();
                const auto Plot = Sign->GetPlotTransform();
                const FVector FloorOffset(0,0,Sign->GetCottageFloorZ()-Plot.GetLocation().Z);
                const FVector Eye = Plot.TransformPosition(FVector(6150,-1680,150)) + FloorOffset;
                const FVector Target = Plot.TransformPosition(FVector(6850,-1340,120)) + FloorOffset;
                auto* Camera = World->SpawnActor<ACameraActor>(Eye,(Target-Eye).Rotation());
                if (!Test->TestNotNull(TEXT("Create the storage capture camera inside the cottage"), Camera)) return Finish();
                Camera->GetCameraComponent()->SetFieldOfView(91.f);
                PC->SetViewTarget(Camera);
                PC->PlayerCameraManager->UpdateCamera(0.f);
                PC->OpenContainer(Home, false, true);
                if (!Test->TestNotNull(TEXT("Open the actual storage Widget Blueprint"), PC->StorageScreen.Get())) return Finish();
                if (PC->Screen) PC->Screen->SetVisibility(ESlateVisibility::Collapsed);
                Next(46);
                return false;
            }
            if (bFirstQuestOnly)
                return CheckFirstQuest(World, PC, Player, Partition, Now);
            if (bHungerOnly)
                return CheckHungerBubble(World, PC, Player, Now);
            if (bMinimapOnly)
            {
                if (Now - StageAt < 2.0) return false;
                auto* Map = PC->Screen ? Cast<UICMapWidget>(PC->Screen->GetWidgetFromName(TEXT("HUD_Minimap"))) : nullptr;
                auto* Image = Map ? Cast<UICMapTextureImage>(Map->GetWidgetFromName(TEXT("IMG_Map"))) : nullptr;
                if (!Test->TestNotNull(TEXT("Actual minimap renders in the village"), Image)) return Finish();
                Test->TestEqual(TEXT("The minimap identifies the village"), Map->GetMinimapRegion(), FName(TEXT("R01")));
                const auto& View = Image->GetMinimapView();
                Test->TestTrue(TEXT("The village's placed portal supplies a direction on the live HUD"), View && View->PortalDirection);
                Test->TestTrue(TEXT("Capture gameplay HUD in the village"), CaptureGameWindow(World, TEXT("02_R01_Play.png")));
                return Finish();
            }
            if (bSessionOnly)
            {
                Test->TestEqual(TEXT("New game uses 300 base SP"), Player->GetICAbilitySystem()->Capture().MaxSP, 300.f);
                WarpIndex = 3;
                Next(5);
                return false;
            }
            if(Now-StageAt<10||!Partition||!Partition->IsAllStreamingCompleted())return false;
            FNavLocation Projected;auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
            const bool NavigationReady=Nav&&Nav->ProjectPointToNavigation(Player->GetActorLocation(),Projected,FVector(500,500,500));
            if(!NavigationReady&&Now-StageAt<60)return false;
            Test->TestTrue(TEXT("Actual gameplay world is partitioned"),World->IsPartitionedWorld());
            Test->TestTrue(TEXT("New game enters the new WP map"),World->GetMapName().EndsWith(TEXT("L_NewOpenWorld_WP")));
            const FVector P=Player->GetActorLocation();
            Test->TestTrue(TEXT("Player spawns in R01 instead of origin"),FVector::Dist2D(P,FVector(-47033,624358,0))<2000);
            Test->TestFalse(TEXT("Player is alive"),PC->IsDead());
            Test->TestEqual(TEXT("New game uses 300 base SP"), Player->GetICAbilitySystem()->Capture().MaxSP, 300.f);
            FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(Player);
            Test->TestTrue(TEXT("Ground collision is active beneath the player"),World->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,450),ECC_Visibility,Q));
            Test->TestTrue(TEXT("Player is supported on ground"),Player->GetCharacterMovement()->IsMovingOnGround());
            int32 NPCs=0;for(TActorIterator<AICNPCBase> It(World);It;++It)++NPCs;
            Test->TestTrue(TEXT("Village NPCs spawned after loading"),NPCs>0);
            int32 HouseBeds=0;
            for(TActorIterator<AICLifeObjectActor> It(World);It;++It)
                if(It->bPlayerCanSleep && It->OwnerNPCID.IsNone())++HouseBeds;
            Test->TestTrue(TEXT("Player house regenerates its runtime bed"),HouseBeds>0);
            int32 StarterRanches = 0;
            for (TActorIterator<AICPetFence> It(World); It; ++It)
            {
                if (It->PieceID != AICPetFence::StarterRanchID()) continue;
                ++StarterRanches;
                Test->TestTrue(TEXT("The ranch streams with the R01 player house"), It->GetOwner() && It->GetOwner()->IsA<AICPlayerHouse>());
                UE_LOG(LogTemp, Display, TEXT("[StarterRanchCheck] Entrance %s"), *It->GetActorLocation().ToString());
                for (const FVector Interior : {FVector(110,-200,0), FVector(650,0,0), FVector(1100,200,0)})
                {
                    FHitResult RanchGround;
                    FCollisionQueryParams GroundQuery(SCENE_QUERY_STAT(StarterRanchCheck), false, *It);
                    const FVector Spot = It->GetActorTransform().TransformPosition(Interior);
                    Test->TestTrue(TEXT("Ranch has terrain beneath its roaming area"), World->LineTraceSingleByObjectType(RanchGround,
                        Spot+FVector(0,0,100), Spot-FVector(0,0,260), FCollisionObjectQueryParams(ECC_WorldStatic), GroundQuery));
                }
                const FRotator OriginalView = PC->GetControlRotation();
                for (const FVector Side : {FVector(-100,0,90), FVector(1300,0,90), FVector(600,-500,90), FVector(600,500,90)})
                {
                    const FVector Approach = It->GetActorTransform().TransformPosition(Side);
                    const FVector Target = It->GetInteractionPoint(Approach);
                    Player->SetActorLocation(Approach, false, nullptr, ETeleportType::TeleportPhysics);
                    PC->SetControlRotation((Target - Approach).Rotation());
                    Test->TestTrue(TEXT("The ranch is usable from every side"), It->CanUse(PC));
                    Test->TestTrue(TEXT("The ranch target follows its nearest side"), FVector::Dist2D(Approach, Target) < 110.);
                    TArray<AActor*> Candidates;
                    PC->FindInteractionTarget(&Candidates);
                    Test->TestTrue(TEXT("The standard F interaction can target each side of the ranch"), Candidates.Contains(*It));
                }
                Player->SetActorLocation(P, false, nullptr, ETeleportType::TeleportPhysics);
                PC->SetControlRotation(OriginalView);
            }
            Test->TestEqual(TEXT("New game starts with one fixed ranch"), StarterRanches, 1);
            Test->TestTrue(TEXT("Village navigation is available"),NavigationReady);
            const auto InitialState = PC->GetWorldState()->ExportState();
            Test->TestFalse(TEXT("The cottage has one storey and no stairs"), InitialState.PlayerHouse.Pieces.ContainsByPredicate([](const auto& Piece)
                { return Piece.Storey != 0 || Piece.Kind == EICHousePiece::Stairs; }));
            Test->TestFalse(TEXT("The cottage has no raised foundations"), InitialState.PlayerHouse.Pieces.ContainsByPredicate([](const auto& Piece)
                { return Piece.Kind == EICHousePiece::Foundation; }));
            if (bBagOnly)
            {
                AICPlayerHouse* Sign = nullptr;
                for (TActorIterator<AICPlayerHouse> It(World); It; ++It) { Sign = *It; break; }
                if (!Test->TestNotNull(TEXT("The garden sign is loaded in R01"), Sign)) return Finish();
                int32 Beds = 0;
                for (TActorIterator<AICLifeObjectActor> It(World); It; ++It)
                    if (It->GetOwner() == Sign && It->ObjectType == EICLifeObjectType::Bed)
                    {
                        ++Beds;
                        Test->TestEqual(TEXT("Player bed uses the NPC bed class"), It->GetClass(), Sign->BedClass.Get());
                    }
                Test->TestEqual(TEXT("One bed is spawned inside the player cottage"), Beds, 1);
                int32 Chests = 0;
                for (TActorIterator<AICPlayerStorage> It(World); It; ++It)
                    if (It->GetOwner() == Sign)
                    {
                        ++Chests;
                        Test->TestEqual(TEXT("The cottage storage opens the shared home chest"), It->ContainerID, FName(TEXT("PlayerHome")));
                    }
                Test->TestEqual(TEXT("Exactly one cottage chest is spawned"), Chests, 1);
                const auto Plot = Sign->GetPlotTransform();
                const auto Cottage = FICHouseBuildState::CottageBounds();
                const double FloorZ = Sign->GetCottageFloorZ();
                UE_LOG(LogTemp, Display, TEXT("[CottageFloor] Original Z=%.1f Grounded Z=%.1f"), Plot.GetLocation().Z, FloorZ);
                Test->TestTrue(TEXT("The cottage was lowered onto the terrain"), FloorZ < Plot.GetLocation().Z - 5.);
                const FVector Entrance = Plot.TransformPosition(FVector(6200,-1890,0));
                FHitResult EntranceGround;
                if (Test->TestTrue(TEXT("Natural ground reaches the doorstep"), World->LineTraceSingleByObjectType(EntranceGround,
                    Entrance + FVector(0,0,70), Entrance - FVector(0,0,220), FCollisionObjectQueryParams(ECC_WorldStatic))))
                    Test->TestTrue(TEXT("The ground-floor doorway can be stepped through without a platform"),
                        FMath::Abs(FloorZ - EntranceGround.ImpactPoint.Z) <= Player->GetCharacterMovement()->MaxStepHeight);
                const auto IsIndoors = [&Plot, &Cottage](const AActor& Actor)
                {
                    const FVector Local = Plot.InverseTransformPosition(Actor.GetActorLocation()) / FICHouseBuildState::CellSize;
                    return Cottage.Contains(FIntPoint(FMath::FloorToInt(Local.X), FMath::FloorToInt(Local.Y)));
                };
                int32 GrowthDesks = 0;
                for (TActorIterator<AICGrowthDesk> It(World); It; ++It)
                    if (It->GetOwner() == Sign)
                    {
                        ++GrowthDesks;
                        Test->TestTrue(TEXT("The player's growth desk is indoors"), IsIndoors(**It));
                    }
                Test->TestEqual(TEXT("Exactly one player growth desk is spawned"), GrowthDesks, 1);
                int32 WhiteLights = 0;
                for (TActorIterator<APointLight> It(World); It; ++It)
                    if (It->GetActorLabel().StartsWith(TEXT("R01_PlayerCottage_WhiteLight_")))
                    {
                        ++WhiteLights;
                        Test->TestTrue(TEXT("The white light is inside the cottage"), IsIndoors(**It));
                        if (auto* Light = It->FindComponentByClass<UPointLightComponent>())
                        {
                            Test->TestTrue(TEXT("The cottage light is neutral white"),
                                !Light->bUseTemperature && Light->GetLightColor().Equals(FLinearColor::White));
                            Test->TestTrue(TEXT("The fill light reaches nearby floor and walls"), Light->Intensity > 0.f && Light->AttenuationRadius >= 650.f);
                        }
                        else Test->AddError(TEXT("The cottage light has no point-light component"));
                    }
                Test->TestEqual(TEXT("Four white fills light the cottage evenly"), WhiteLights, 4);
                const FRotator OldRotation = PC->GetControlRotation();
                const FVector Approach = Sign->GetActorLocation() - Sign->GetActorForwardVector() * 110 + FVector(0,0,75);
                Player->SetActorLocation(Approach, false, nullptr, ETeleportType::TeleportPhysics);
                PC->SetControlRotation((Sign->GetActorLocation() - Approach).Rotation());
                PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::C, IE_Pressed, 1.f));
                Test->TestTrue(TEXT("C does not open the garden"), PC->Menu.IsEmpty());
                PC->HandleInputCommand(EICInputCommand::Interact);
                TArray<UUserWidget*> GardenWidgets;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, GardenWidgets, UICPlayerHouseWidget::StaticClass(), false);
                Test->TestTrue(TEXT("The sign interaction opens the garden widget"), GardenWidgets.Num() == 1);
                if (GardenWidgets.Num() == 1)
                {
                    auto* Title = Cast<UTextBlock>(GardenWidgets[0]->GetWidgetFromName(TEXT("HouseTitle")));
                    if (Test->TestNotNull(TEXT("Garden widget has a title"), Title))
                    {
                        Test->TestEqual(TEXT("Garden title is localized"), Title->GetText().ToString(), FString(TEXT("정원 꾸미기")));
                        const auto* Header = Title->GetParent();
                        Test->TestTrue(TEXT("The live title fits on one line in the inventory header"),
                            Header && Header->GetFName() == TEXT("HouseTitleRow") && !Title->GetAutoWrapText());
                    }
                    auto* Garden = CastChecked<UICPlayerHouseWidget>(GardenWidgets[0]);
                    Test->TestNotNull(TEXT("The editable WBP contains the indoor furniture tab"), Garden->GetWidgetFromName(TEXT("HouseCategory3")));
                    Test->TestTrue(TEXT("The indoor furniture category can be selected"), Garden->HandleBuildKey(EKeys::Four));
                    if (auto* Selection = Cast<UTextBlock>(Garden->GetWidgetFromName(TEXT("HouseCatalogSelection"))))
                        Test->TestEqual(TEXT("The indoor furniture catalogue opens with the bed"), Selection->GetText().ToString(), FString(TEXT("침대")));
                    if (auto* BedCard = Cast<UICHouseCatalogButton>(Garden->GetWidgetFromName(TEXT("HouseCatalogCard0"))))
                    {
                        BedCard->Click.ExecuteIfBound();
                        const auto* Hint = Cast<UTextBlock>(Garden->GetWidgetFromName(TEXT("HouseHint")));
                        Test->TestTrue(TEXT("Selecting the already placed bed starts moving it without new stock"),
                            Hint && Hint->GetText().ToString() == TEXT("이미 설치한 물건을 옮길 위치를 클릭하세요."));
                    }
                    if (auto* Camera = Cast<ACameraActor>(PC->GetViewTarget()))
                    {
                        const auto PreviousCamera = Camera->GetActorTransform();
                        const FVector Eye = Plot.TransformPosition(FVector(6040,-2280,2150));
                        const FVector LookAt = Plot.TransformPosition(FVector(6600,-1400,0));
                        Camera->SetActorLocationAndRotation(Eye,(LookAt-Eye).Rotation());
                        PC->PlayerCameraManager->UpdateCamera(0.f);
                        const auto* OriginalBed = InitialState.PlayerHouse.Pieces.FindByPredicate([](const FICHousePiece& Piece)
                            { return Piece.Kind == EICHousePiece::Bed; });
                        FVector2D Pointer;
                        FVector Aiming = Plot.TransformPosition(FVector(7010,-1450,0));
                        Aiming.Z = FloorZ;
                        FICHousePiece AimedBed;
                        const bool bAtFloor = PC->ProjectWorldLocationToScreen(Aiming,Pointer) &&
                            Sign->AimPiece(*PC,Pointer,EICHousePiece::Bed,0,AimedBed);
                        if (Test->TestTrue(TEXT("A real cursor ray finds the empty indoor floor in the last grid column"), bAtFloor) && OriginalBed)
                        {
                            Test->TestFalse(TEXT("A second bed requires placement stock"), Sign->CanPlace(AimedBed));
                            Test->TestTrue(TEXT("The existing bed can move into the empty space beside the wall"),
                                Sign->Place(AimedBed,*PC,OriginalBed->ID));
                        }
                        Camera->SetActorTransform(PreviousCamera);
                        PC->PlayerCameraManager->UpdateCamera(0.f);
                    }
                    else Test->AddError(TEXT("The garden camera was unavailable for the pointer test"));
                    const auto Place = [PC, Sign](EICHousePiece Kind, FName Variant, bool bFreePlacement)
                    {
                        FICHousePiece Piece;
                        Piece.Kind = Kind;
                        Piece.Variant = Variant;
                        Piece.bFreePlacement = bFreePlacement;
                        const FIntRect Bounds = Sign->GetBuildBounds();
                        for (int32 Y = Bounds.Min.Y; Y < Bounds.Max.Y; ++Y)
                            for (int32 X = Bounds.Min.X; X < Bounds.Max.X; ++X)
                            {
                                Piece.Cell = FIntPoint(X, Y);
                                if (Sign->Place(Piece, *PC)) return true;
                            }
                        return false;
                    };
                    Test->TestTrue(TEXT("A field can be added to the garden"), Place(EICHousePiece::FarmPlot, TEXT("ATLAS_FARM_PLOT"), false));
                    Test->TestTrue(TEXT("A production station can be installed in the garden"),
                        Place(EICHousePiece::Workbench1, TEXT("ATLAS_STATION_CRAFT_01"), true));
                    Test->TestTrue(TEXT("A tree can be planted in the garden"), Place(EICHousePiece::GardenTree, TEXT("GARDEN_Tree_R01"), false));
                    const auto PutInside = [PC, Sign, &Cottage](FICHousePiece Piece, FGuid Moving = {})
                    {
                        const auto* Layout = Sign->GetHouseState();
                        const auto* Original = Layout->Find(Moving);
                        const FIntPoint OldCell = Original ? Original->Cell : FIntPoint(INDEX_NONE);
                        Piece.bFreePlacement = true;
                        Piece.PlacementOffset = FVector::ZeroVector;
                        for (int32 Y = Cottage.Min.Y; Y < Cottage.Max.Y; ++Y)
                            for (int32 X = Cottage.Min.X; X < Cottage.Max.X; ++X)
                            {
                                Piece.Cell = FIntPoint(X,Y);
                                if (Piece.Cell == OldCell) continue;
                                const auto* Floor = Layout->Pieces.FindByPredicate([&Piece](const FICHousePiece& Part)
                                    { return Part.Kind == EICHousePiece::Floor && Part.Footprint().Contains(Piece.Cell); });
                                if (!Floor) continue;
                                Piece.SupportPieceID = Floor->ID;
                                if (Sign->Place(Piece, *PC, Moving)) return true;
                            }
                        return false;
                    };
                    FICHousePiece Bench;
                    Bench.Kind = EICHousePiece::Workbench1;
                    Bench.Variant = TEXT("ATLAS_STATION_BUILD_01");
                    Test->TestTrue(TEXT("A production bench can be installed on an indoor floor"), PutInside(Bench));
                    for (const FICHousePiece& Furniture : InitialState.PlayerHouse.Pieces)
                    {
                        if (!Furniture.IsCottageFurnishing()) continue;
                        const FName Name = Furniture.Variant.IsNone() ? StaticEnum<EICHousePiece>()->GetNameByValue(int64(Furniture.Kind)) : Furniture.Variant;
                        Test->TestTrue(*FString::Printf(TEXT("Indoor furniture can move while retaining its identity: %s"), *Name.ToString()),
                            PutInside(Furniture, Furniture.ID) && Sign->GetHouseState()->Find(Furniture.ID));
                        if (Test->TestTrue(*FString::Printf(TEXT("Indoor furniture can be put away: %s"), *Name.ToString()),
                            Sign->Demolish(Furniture.ID, *PC)))
                            Test->TestTrue(*FString::Printf(TEXT("Stored indoor furniture can be installed again: %s"), *Name.ToString()), PutInside(Furniture));
                    }
                    FICHousePiece Wall;
                    Wall.Kind = EICHousePiece::Wall;
                    Wall.Cell = FICHouseBuildState::CottageBounds().Min;
                    Test->TestFalse(TEXT("The fixed cottage walls cannot be built by the player"), Sign->CanPlace(Wall));
                }
                PC->CloseSessionMenu();
                const auto OriginalBounds = Sign->GetBuildBounds();
                const auto OriginalPieces = PC->GetWorldState()->GetPlayerHouse().Pieces;
                if (Test->TestTrue(TEXT("The first garden expansion goes through"), Sign->AdvancePlotTier()))
                {
                    const auto& Expanded = PC->GetWorldState()->GetPlayerHouse();
                    const auto NewBounds = Sign->GetBuildBounds();
                    Test->TestTrue(TEXT("The first expansion increases the garden area"),
                        NewBounds.Width() > OriginalBounds.Width() && NewBounds.Height() > OriginalBounds.Height());
                    Test->TestTrue(TEXT("The first expansion leaves all cottage and garden pieces in place"),
                        Expanded.Pieces.Num() == OriginalPieces.Num() &&
                        !OriginalPieces.ContainsByPredicate([&Expanded](const FICHousePiece& Original)
                        {
                            const auto* Current = Expanded.Find(Original.ID);
                            return !Current || !FICHousePiece::StaticStruct()->CompareScriptStruct(&Original, Current, 0);
                        }));
                }
                if (!Test->TestTrue(TEXT("Restore the original cottage and garden after the placement check"),
                    PC->GetWorldState()->RestoreState(InitialState))) return Finish();
                Player->SetActorLocation(P, false, nullptr, ETeleportType::TeleportPhysics);
                PC->SetControlRotation(OldRotation);
                if (FParse::Param(FCommandLine::Get(), TEXT("ICWPBuildDraft")))
                {
                    Player->SetActorLocation(Approach, false, nullptr, ETeleportType::TeleportPhysics);
                    PC->SetControlRotation((Sign->GetActorLocation() - Approach).Rotation());
                    PC->HandleInputCommand(EICInputCommand::Interact);
                    if (!Test->TestTrue(TEXT("The garden opens again for the visual check"), PC->Menu == TEXT("PlayerHouse"))) return Finish();
                    const FVector Eye = Plot.TransformPosition(FVector(5300,-2010,1730));
                    const FVector Target = Plot.TransformPosition(FVector(6590,-1170,0));
                    auto* Camera = World->SpawnActor<ACameraActor>(Eye, (Target-Eye).Rotation());
                    if (!Test->TestNotNull(TEXT("The garden preview camera spawns"), Camera)) return Finish();
                    Camera->GetCameraComponent()->SetFieldOfView(69.f);
                    PC->SetViewTarget(Camera);
                    Next(45);
                    return false;
                }
                if (FParse::Param(FCommandLine::Get(), TEXT("ICWPCottagePreview")))
                {
                    const FVector FloorOffset(0,0,Sign->GetCottageFloorZ()-Plot.GetLocation().Z);
                    const FVector Eye = Plot.TransformPosition(FVector(6150,-1680,150)) + FloorOffset;
                    const FVector Target = Plot.TransformPosition(FVector(6850,-1340,120)) + FloorOffset;
                    auto* Camera = World->SpawnActor<ACameraActor>(Eye, (Target-Eye).Rotation());
                    if (!Test->TestNotNull(TEXT("The interior preview camera spawns"), Camera)) return Finish();
                    Camera->GetCameraComponent()->SetFieldOfView(91.f);
                    PC->SetViewTarget(Camera);
                    if (PC->Screen) PC->Screen->SetVisibility(ESlateVisibility::Collapsed);
                    Next(41);
                    return false;
                }
            }
            Test->TestTrue(TEXT("New game discovers the village before interacting with the warp stone"),
                           InitialState.DiscoveredRegionIDs.Contains(TEXT("R01")));
            Test->TestTrue(TEXT("New game unlocks the village warp"),
                           InitialState.UnlockedWarps.Contains(TEXT("WRP_ATLAS_R01")));
            const auto* Keyboard = PC->GetKeyboardInputMapping();
            const auto HasBinding = [Keyboard, PC](FKey Key, EICInputCommand Command)
            {
                if (Keyboard)
                    for (const auto& Mapping : Keyboard->GetMappings())
                        if (Mapping.Key == Key && PC->CommandActions.ContainsByPredicate([&](const FICInputCommandBinding& Binding) {
                            return Binding.Action == Mapping.Action && Binding.Command == Command;
                        }))
                            return true;
                return false;
            };
            Test->TestTrue(TEXT("Esc is mapped to the gameplay menu"), HasBinding(EKeys::Escape, EICInputCommand::Menu));
            Test->TestTrue(TEXT("F is mapped to normal interaction"), HasBinding(EKeys::F, EICInputCommand::Interact));
            Test->TestTrue(TEXT("F10 is mapped to game settings"), HasBinding(EKeys::F10, EICInputCommand::Settings));
            Test->TestFalse(TEXT("Esc does not map to game settings"), HasBinding(EKeys::Escape, EICInputCommand::Settings));
            Test->TestFalse(TEXT("A new game does not queue the retired control guide"),
                InitialState.Flags.Contains(TEXT("TUT_CONTROLS_PENDING")));
            if (Test->TestNotNull(TEXT("The gameplay HUD is mounted"), PC->Screen.Get()))
                Test->TestNull(TEXT("Gameplay starts without the control guide"), PC->Screen->GetWidgetFromName(TEXT("HUD_ControlGuide")));
            PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::Escape, IE_Pressed, 1.f));
            Test->TestEqual(TEXT("Gameplay controller routes Esc to the menu"), PC->Menu, FString(TEXT("Pause")));
            if (bBagOnly)
            {
                auto* Menu=PC->Screen?Cast<UICGameMenuWidget>(PC->Screen->GetWidgetFromName(TEXT("GameMenu"))):nullptr;
                if(!Test->TestTrue(TEXT("Bag opens in the actual R01 game"),Menu&&Menu->SelectTab(TEXT("Inventory"))))return Finish();
                auto* Bag=PC->GetInventory();
                for(const auto* ID:{TEXT("ITM_PLAN_PROLOGUE_APPLE_TEA_01"),TEXT("ITM_NEW_CROP_R01_02"),TEXT("ITM_FSH_NEW_R01_01"),
                                  TEXT("ITM_NEW_R01_M01"),TEXT("ITM_NEW_TREE_R01"),TEXT("ITM_NEW_R01_RANCH_01"),TEXT("ITM_PLAN_REGION_DISH_003")})
                    Bag->AddItem(ID,4,false);
                const auto FindSlot=[Bag](FName ItemID){return Bag->GetSnapshot().Bag.Slots.IndexOfByPredicate([ItemID](const auto& Item){return !Item.IsEmpty()&&Item.ItemID==ItemID;});};
                const FName Weapons[]={TEXT("EQP_WPN_SWORD_001"),TEXT("EQP_WPN_BOW_001"),TEXT("EQP_WPN_STAFF_001"),TEXT("EQP_NEW_WAND_01")};
                for(FName Weapon:Weapons){Bag->AddItem(Weapon,1,false);Bag->Equip(FindSlot(Weapon));}
                Bag->AddItem(Weapons[0],1,false);
                Bag->BindQuickSlot(1,FindSlot(TEXT("ITM_PLAN_PROLOGUE_APPLE_TEA_01")));
                const FName NPC=TEXT("NPC_R01_002");
                auto* State=PC->GetWorldState();State->EnsureCharacter(NPC,EICCharacterKind::Recruitable);State->SetAffinity(NPC,300);State->SetPartySlot(NPC,0);
                auto* Inventory=Cast<UICInventoryMenuWidget>(Menu->GetWidgetFromName(TEXT("InventoryContent")));
                if(!Test->TestNotNull(TEXT("Actual bag widget is mounted"),Inventory))return Finish();
                Inventory->SelectBagView(EICBagView::All);
                Inventory->OpenItem(FindSlot(TEXT("ITM_PLAN_PROLOGUE_APPLE_TEA_01")));
                if(bStarterRanchOnly)
                {
                    const int32 Tea=FindSlot(TEXT("ITM_PLAN_PROLOGUE_APPLE_TEA_01"));
                    if(Tea!=INDEX_NONE)
                    {
                        Inventory->OpenItem(Tea);
                        const FName LongItem=TEXT("ITM_PLAN_REGION_DISH_004");
                        if(Bag->AddItem(LongItem,3,false))Inventory->OpenItem(FindSlot(LongItem));
                    }
                }
                Next(35);return false;
            }
            if (bStarterRanchOnly)
            {
                auto* Menu = PC->Screen ? Cast<UICGameMenuWidget>(PC->Screen->GetWidgetFromName(TEXT("GameMenu"))) : nullptr;
                if (!Test->TestTrue(TEXT("Party opens in the actual play session"), Menu && Menu->SelectTab(TEXT("Party")))) return Finish();
                Next(34);
                return false;
            }
            PC->CloseSessionMenu();
            Start=P;Test->TestTrue(TEXT("Capture actual R01 play window"),CaptureGameWindow(World,TEXT("02_R01_Play.png")));Next(4);return false;
        }
        if (Stage >= 69 && Stage <= 86) return CheckLifePresentation(*World,*PC,*Player,Now);
        if (Stage >= 49 && Stage <= 53)
        {
            if (Stage == 49)
            {
                if (Now - StageAt < .65) return false;
                Test->TestTrue(TEXT("Actual bed interaction shows the common F prompt"), PC->InteractionHint.Contains(TEXT("[F] 잠자기")));
                Test->TestTrue(TEXT("Capture the actual WBP prompt"), CaptureGameWindow(World, TEXT("01_SleepPrompt.png")));
                SleepEntryTransform = Player->GetActorTransform();
                SleepEntryRotation = PC->GetControlRotation();
                SleepEntryView = PC->GetViewTarget();
                SleepEntryMinute = PC->GetTime()->GetClock().GameMinute;
                PC->HandleInputCommand(EICInputCommand::Interact);
                TArray<UUserWidget*> Pickers;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Pickers, UICSleepChoiceWidget::StaticClass(), false);
                for (auto* Widget : Pickers)
                    if (Widget->GetParent()) { SleepPreviewPicker = Cast<UICSleepChoiceWidget>(Widget); break; }
                if (!Test->TestTrue(TEXT("F opens the actual sleep time picker"), SleepPreviewPicker.IsValid())) return Finish();
                Next(50);
                return false;
            }
            if (Stage == 50 || Stage == 51)
            {
                if (Now - StageAt < .24) return false;
                auto* Picker = SleepPreviewPicker.Get();
                if (!Test->TestNotNull(TEXT("Sleep flow remains mounted"), Picker)) return Finish();
                if (Stage == 50)
                {
                    Test->TestTrue(TEXT("Capture the duration WBP"), CaptureGameWindow(World, TEXT("02_SleepChoice.png")));
                    auto* Hours = Cast<UButton>(Picker->GetWidgetFromName(TEXT("BTN_Sleep8")));
                    if (!Test->TestNotNull(TEXT("The 8-hour choice is available"), Hours)) return Finish();
                    Hours->OnClicked.Broadcast();
                    Next(51);
                    return false;
                }
                Test->TestFalse(TEXT("The confirmation screen has not started sleeping"), Player->LifeActions->IsSleeping());
                Test->TestTrue(TEXT("Capture the confirmation WBP"), CaptureGameWindow(World, TEXT("03_SleepConfirm.png")));
                auto* Confirm = Cast<UUserWidget>(Picker->GetWidgetFromName(TEXT("SleepConfirmation")));
                auto* ConfirmButton = Confirm ? Cast<UButton>(Confirm->GetWidgetFromName(TEXT("BTN_SleepConfirm"))) : nullptr;
                if (!Test->TestNotNull(TEXT("Confirm button is in the confirmation WBP"), ConfirmButton)) return Finish();
                ConfirmButton->OnClicked.Broadcast();
                Next(52);
                return false;
            }
            if (Stage == 52)
            {
                if (Now - StageAt < .42) return false;
                Test->TestTrue(TEXT("Confirmed sleep is still displaying its loading cover"), Player->LifeActions->IsSleeping());
                Test->TestTrue(TEXT("Capture the sleep loading WBP"), CaptureGameWindow(World, TEXT("04_SleepLoading.png")));
                Next(53);
                return false;
            }
            if (Player->LifeActions->IsSleeping()) return false;
            Test->TestTrue(TEXT("Sleep has advanced eight game hours"), PC->GetTime()->GetClock().GameMinute >= SleepEntryMinute + 480.);
            Test->TestTrue(TEXT("Player wakes at the exact interaction position"), Player->GetActorTransform().Equals(SleepEntryTransform, .5));
            Test->TestEqual(TEXT("Camera never switches to the bed"), PC->GetViewTarget(), SleepEntryView.Get());
            Test->TestEqual(TEXT("Camera direction remains unchanged"), PC->GetControlRotation(), SleepEntryRotation);
            Next(63);
            return false;
        }
        if (Stage == 63)
        {
            if (Now - StageAt < .35) return false;
            TArray<UUserWidget*> Summaries;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Summaries, UICSleepSummaryWidget::StaticClass(), false);
            const auto* MountedSummary = Summaries.FindByPredicate([](const auto* Widget){return Widget->IsInViewport();});
            const UUserWidget* Summary = MountedSummary ? *MountedSummary : nullptr;
            const auto* Paper = Summary ? Cast<UBorder>(Summary->GetWidgetFromName(TEXT("SleepSummaryCard"))) : nullptr;
            Test->TestTrue(TEXT("The live wake summary uses the watercolor paper and moon"),
                Paper && Paper->Background.GetResourceObject() && Summary->GetWidgetFromName(TEXT("IMG_SleepSummaryMoon")));
            Test->TestTrue(TEXT("Capture the watercolor summary in the original room view"), CaptureGameWindow(World, TEXT("05_SleepWake.png")));
            Next(67);
            return false;
        }
        if (Stage == 67)
        {
            if (ShadowCaptureStart)
            {
                // 통계가 GPU에서 CPU로 돌아와 CSV에 기록될 시간도 포함합니다.
                if (GFrameCounter - ShadowCaptureStart < 545) return false;
                return Finish();
            }
            if (Now - StageAt < 2.9) return false;
            if (!Test->TestTrue(TEXT("Add a real growth book for the desk presentation"),
                PC->GetInventory()->AddItem(TEXT("ITM_GROWTH_STR_01"),1,false))) return Finish();
            for (TActorIterator<AICGrowthDesk> Desk(World); Desk; ++Desk)
                if (auto* House = Cast<AICPlayerHouse>(Desk->GetOwner()))
                {
                    const FVector Direction = (Player->GetActorLocation() - Desk->GetActorLocation()).GetSafeNormal2D();
                    FVector At = Desk->GetActorLocation() + Direction * 155.;
                    At.Z = House->GetCottageFloorZ() + Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
                    Player->GetCharacterMovement()->StopMovementImmediately();
                    Player->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
                    PC->SetControlRotation(FRotator(-10.,(-Direction).Rotation().Yaw,0.));
                    if (Desk->TryInteract(PC))
                    {
                        Next(64);
                        return false;
                    }
                }
            Test->AddError(TEXT("The room's growth desk could not open"));
            return Finish();
        }
        if (Stage == 64 || Stage == 65 || Stage == 66)
        {
            if (Now - StageAt < .45) return false;
            TArray<UUserWidget*> Widgets;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICGrowthDeskWidget::StaticClass(), false);
            const auto* Mounted = Widgets.FindByPredicate([](const auto* Widget){return Widget->GetParent() || Widget->IsInViewport();});
            auto* Desk = Mounted ? *Mounted : nullptr;
            if (!Test->TestNotNull(TEXT("The real growth desk WBP is mounted"), Desk)) return Finish();
            if (Stage == 64)
            {
                const auto* Paper = Cast<UBorder>(Desk->GetWidgetFromName(TEXT("GrowthDeskPaper")));
                Test->TestTrue(TEXT("The growth desk uses the matching watercolor paper"), Paper && Paper->Background.GetResourceObject());
                Test->TestTrue(TEXT("Capture the growth target selection"), CaptureGameWindow(World, TEXT("08_GrowthTarget.png")));
                auto* Members = Cast<UHorizontalBox>(Desk->GetWidgetFromName(TEXT("DeskMembers")));
                if (!Test->TestTrue(TEXT("Choose the actual player portrait with the mouse"),
                    Members && ClickWidget(*World, Members->GetChildAt(0)))) return Finish();
                Next(65);
                return false;
            }
            if (Stage == 65)
            {
                auto* Books = Cast<UScrollBox>(Desk->GetWidgetFromName(TEXT("DeskBooks")));
                const bool bBookClicked = Books && ClickWidget(*World, Books->GetChildAt(0));
                if (!Test->TestTrue(TEXT("Choose the actual growth book with the mouse"), bBookClicked)) return Finish();
                Next(66);
                return false;
            }
            Test->TestTrue(TEXT("Capture the growth book preview and apply action"), CaptureGameWindow(World, TEXT("09_GrowthApply.png")));
            auto* Apply = Desk->GetWidgetFromName(TEXT("BTN_ApplyBook"));
            const auto* Close = Desk->GetWidgetFromName(TEXT("BTN_CloseDesk"));
            Test->TestTrue(TEXT("The growth preview has no decorative book icon or rules paragraph"),
                !Desk->GetWidgetFromName(TEXT("IMG_GrowthBook")) && !Desk->GetWidgetFromName(TEXT("TXT_DeskRule")));
            if (Apply && Close)
            {
                const auto ApplyGeometry = Apply->GetCachedGeometry();
                const auto CloseGeometry = Close->GetCachedGeometry();
                Test->TestTrue(TEXT("The apply and close buttons are separated in the footer"),
                    ApplyGeometry.LocalToAbsolute(ApplyGeometry.GetLocalSize()).X < CloseGeometry.GetAbsolutePosition().X);
            }
            const auto* Books = Cast<UScrollBox>(Desk->GetWidgetFromName(TEXT("DeskBooks")));
            const auto* Selected = Books ? Cast<UUserWidget>(Books->GetChildAt(0)) : nullptr;
            const auto* Button = Selected ? Cast<UButton>(Selected->GetWidgetFromName(TEXT("BTN_Select"))) : nullptr;
            const auto* Paint = Button ? Button->GetStyle().Normal.GetResourceObject() : nullptr;
            Test->TestTrue(TEXT("The locally selected book uses the new watercolor texture"),
                Paint && Paint->GetFName() == TEXT("T_IC_GrowthBookWashSelected"));
            Test->TestTrue(TEXT("The chosen book activates the apply button"),
                Apply && Apply->GetIsEnabled() && ClickWidget(*World, Apply));
            Test->TestEqual(TEXT("Applying the book consumes the one seeded book"),
                PC->GetInventory()->CountItem(TEXT("ITM_GROWTH_STR_01")),0);
            return Finish();
        }
        if (Stage == 48)
        {
            if (Now - StageAt < .75) return false;
            auto* Enemy = MonsterHUDPreviewEnemy.Get();
            auto* Bar = Enemy ? Enemy->HealthBar->GetUserWidgetObject() : nullptr;
            if (Test->TestNotNull(TEXT("World-projected enemy WBP exists during capture"), Bar))
            {
                Test->TestTrue(TEXT("World-projected enemy WBP is visible"), Bar->IsVisible());
                Test->TestTrue(TEXT("World-projected enemy WBP was laid out by Slate"), Bar->GetCachedGeometry().GetLocalSize().X > 1);
            }
            Test->TestTrue(TEXT("Capture both actual enemy health widgets in play"), CaptureGameWindow(World, TEXT("MonsterHUD_InGame.png")));
            return Finish();
        }
        if (Stage == 46 || Stage == 47)
        {
            if (Now - StageAt < 1.5) return false;
            auto* Storage = PC->StorageScreen.Get();
            if (!Test->TestNotNull(TEXT("Storage remains open for capture"), Storage)) return Finish();
            if (Stage == 46)
            {
                Test->TestTrue(TEXT("Capture the storage WBP in game"), CaptureGameWindow(World, TEXT("03_Storage_InGame.png")));
                auto* Open = Cast<UButton>(Storage->GetWidgetFromName(TEXT("BTN_OpenStorageQuantity")));
                if (!Test->TestNotNull(TEXT("The transfer strip has an authored action"), Open)) return Finish();
                Open->OnClicked.Broadcast();
                if (!Test->TestTrue(TEXT("Transfer action opens the amount WBP"), Storage->bPopupOpen)) return Finish();
                Storage->AdjustQuantity(1);
                Next(47);
                return false;
            }
            Test->TestTrue(TEXT("Capture the quantity WBP in game"), CaptureGameWindow(World, TEXT("04_StorageQuantity_InGame.png")));
            Storage->CloseStorage();
            return Finish();
        }
        if (Stage == 45)
        {
            if (Now - StageAt < 2.5) return false;
            TArray<UUserWidget*> GardenWidgets;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, GardenWidgets, UICPlayerHouseWidget::StaticClass(), false);
            GardenWidgets.RemoveAll([](const UUserWidget* Widget)
                { return !CastChecked<UICPlayerHouseWidget>(Widget)->IsActivated(); });
            if (Test->TestEqual(TEXT("The real garden WBP is open"), GardenWidgets.Num(), 1))
            {
                auto* Garden = GardenWidgets[0];
                for (const TCHAR* Name : {TEXT("CloseButton"), TEXT("InstallToolButton"), TEXT("MoveToolButton"), TEXT("RemoveToolButton"),
                    TEXT("HouseCatalogCard9"), TEXT("HouseDraftDetail"), TEXT("HouseTitle"), TEXT("HouseDetailDescription")})
                    Test->TestNotNull(Name, Garden->GetWidgetFromName(Name));
                const auto* FirstCard = Cast<UTextBlock>(Garden->GetWidgetFromName(TEXT("HouseCatalogCaption0")));
                Test->TestTrue(TEXT("The first page opens with the basic workbench"), FirstCard && FirstCard->GetText().ToString() == TEXT("제작대"));
            }
            Test->TestTrue(TEXT("Capture the real garden Blueprint in play"), CaptureGameWindow(World, TEXT("07_Build_UI_Reference.png")));
            return Finish();
        }
        if (Stage >= 41 && Stage <= 44)
        {
            if (Now - StageAt < 2.) return false;
            const TCHAR* Views[] = {TEXT("02_Cottage_Interior.png"), TEXT("03_Cottage_Front.png"), TEXT("04_Cottage_Back.png"), TEXT("05_Cottage_BuildView.png")};
            Test->TestTrue(TEXT("Capture the cottage in game"), CaptureGameWindow(World, Views[Stage-41]));
            if (Stage == 44) return Finish();
            TActorIterator<AICPlayerHouse> Sign(World);
            auto* Camera = Cast<ACameraActor>(PC->GetViewTarget());
            if (!Sign || !Test->TestNotNull(TEXT("The cottage preview camera remains active"), Camera)) return Finish();
            const auto Plot = Sign->GetPlotTransform();
            const FVector Eye = Plot.TransformPosition(Stage == 41 ? FVector(5400,-2350,500) :
                Stage == 42 ? FVector(7800,-420,510) : FVector(5560,-2520,1750));
            const FVector Target = Plot.TransformPosition(Stage == 43 ? FVector(6800,-1540,0) : FVector(6600,-1400,185));
            if (Stage == 43) Sign->SetBuildCutaway(0);
            Camera->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
            Camera->GetCameraComponent()->SetFieldOfView(Stage == 43 ? 69.f : 63.f);
            Next(Stage+1);
            return false;
        }
        if (Stage >= 35 && Stage <= 38)
        {
            if(Now-StageAt<.75)return false;
            auto* Menu=PC->Screen?Cast<UICGameMenuWidget>(PC->Screen->GetWidgetFromName(TEXT("GameMenu"))):nullptr;
            auto* Bag=Menu?Cast<UICInventoryMenuWidget>(Menu->GetWidgetFromName(TEXT("InventoryContent"))):nullptr;
            if(!Test->TestNotNull(TEXT("Inventory stays mounted over the world"),Bag))return Finish();
            const TCHAR* Files[]={TEXT("02_All.png"),TEXT("03_Use.png"),TEXT("04_Weapons.png"),TEXT("05_Companion.png")};
            Test->TestTrue(TEXT("Capture the actual bag over R01 gameplay"),CaptureGameWindow(World,Files[Stage-35]));
            if(Stage==35)
            {
                Bag->SelectBagView(EICBagView::Use);Bag->OpenItem(0);
                Player->GetICAbilitySystem()->SetVitals(48,100,270);
                Bag->BeginUseSelected();
            }
            if(Stage==36){Bag->SelectBagView(EICBagView::Weapons);Bag->OpenItem(0);}
            if(Stage==37)Bag->SelectMember(1);
            if(Stage==38)
            {
                if(!bStarterRanchOnly){PC->CloseSessionMenu();return Finish();}
                if(!Test->TestTrue(TEXT("Party opens beside the new bag"),Menu->SelectTab(TEXT("Party"))))return Finish();
            }
            Next(Stage+1);return false;
        }
        if(Stage==39||Stage==40)
        {
            if(Now-StageAt<.75)return false;
            auto* Menu=PC->Screen?Cast<UICGameMenuWidget>(PC->Screen->GetWidgetFromName(TEXT("GameMenu"))):nullptr;
            auto* Party=Menu?Cast<UICPartyMenuWidget>(Menu->GetWidgetFromName(TEXT("PartyContent"))):nullptr;
            if(!Test->TestNotNull(TEXT("Party remains available in the play window"),Party))return Finish();
            Test->TestTrue(TEXT("Capture the single-member party view"),CaptureGameWindow(World,Stage==39?TEXT("06_PartyPlayer.png"):TEXT("07_PartyCompanion.png")));
            if(Stage==39)
            {
                Test->TestTrue(TEXT("The next party member can be selected"),Party->MoveSelection(1));
                Next(40);return false;
            }
            PC->CloseSessionMenu();return Finish();
        }
        if (Stage == 34)
        {
            if (Now - StageAt < 1.) return false;
            Test->TestTrue(TEXT("Capture the party tab over the gameplay world"), CaptureGameWindow(World, TEXT("02_Party.png")));
            PC->CloseSessionMenu();
            return Finish();
        }
        if(Stage==4)
        {
            if(Now-StageAt<2){Player->AddMovementInput(Player->GetActorForwardVector(),1.f);return false;}
            Test->TestTrue(TEXT("Movement input moves the player"),FVector::Dist2D(Start,Player->GetActorLocation())>20);
            Test->TestFalse(TEXT("No fall/death after movement"),PC->IsDead());
            Next(5);return false;
        }
        if(Stage==5)
        {
            const FName Regions[]={TEXT("R08"),TEXT("R09"),TEXT("R01"),TEXT("R16")};
            AICWarpStone* Target=nullptr;
            for(TActorIterator<AICWarpStone> It(World);It;++It)if(It->AtlasRegionID==Regions[WarpIndex]){Target=*It;break;}
            if(!Test->TestNotNull(TEXT("Distant portal metadata remains available"),Target))return Finish();
            const FName ID=Target->GetEffectiveWarpID();
            if (Regions[WarpIndex] != TEXT("R01"))
            {
                auto Snapshot=PC->GetWorldState()->ExportState();Snapshot.UnlockedWarps.Add(ID);Snapshot.DiscoveredRegionIDs.Add(Regions[WarpIndex]);
                Test->TestTrue(TEXT("Unlock portal in isolated test state"),PC->GetWorldState()->ApplyWorldProgress(Snapshot));
            }
            FString Reason;
            const bool Moved=Player->PartyWarp->WarpParty(ID,0,Reason);
            Test->TestTrue(*FString::Printf(TEXT("Destination cells load before warp %s: %s"),*Regions[WarpIndex].ToString(),*Reason),Moved);
            if(!Moved)return Finish();
            Next(6);return false;
        }
        if(Stage==6)
        {
            if(Now-StageAt<(bSessionOnly?2.0:5.0)||!Partition||!Partition->IsAllStreamingCompleted())return false;
            FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(Player);const FVector P=Player->GetActorLocation();
            FNavLocation Projected;auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
            const bool NavigationReady=Nav&&Nav->ProjectPointToNavigation(P,Projected,FVector(500,500,500));
            if(!bSessionOnly)
            {
                if(!NavigationReady&&Now-StageAt<60)return false;
                Test->TestTrue(*FString::Printf(TEXT("Warp destination %d has streamed navigation"),WarpIndex),NavigationReady);
            }
            Test->TestTrue(TEXT("Distant warp retains ground collision"),World->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,450),ECC_Visibility,Q));
            Test->TestFalse(TEXT("Distant warp does not kill the player"),PC->IsDead());
            if(WarpIndex==0)
            {
                int32 ChildDoors=0;
                for(TActorIterator<AActor> It(World);It;++It)
                    if(It->GetParentActor() && It->GetClass()->GetName()==TEXT("BP_R08_GrasslandDoor_C"))++ChildDoors;
                Test->TestTrue(TEXT("R08 retains its three component-owned automatic doors"),ChildDoors>=3);
            }
            if(++WarpIndex<4){Next(5);return false;}
            SavedPosition=P;
            SavedGold=PC->GetWorldState()->ExportState().Gold;
            if(!Test->TestTrue(TEXT("Save at distant R16 destination"),PC->GetSaves()->SaveSlotSynchronously(1)))return Finish();
            PC->SetMenu(TEXT("MenuSettings"));
            Next(12);
            return false;
        }
        if (Stage == 12)
        {
            auto* Menu = PC->Screen ? Cast<UICGameMenuWidget>(PC->Screen->GetWidgetFromName(TEXT("GameMenu"))) : nullptr;
            auto* Title = Menu ? Cast<UButton>(Menu->GetWidgetFromName(TEXT("BTN_ReturnToTitle"))) : nullptr;
            auto* Quit = Menu ? Menu->GetWidgetFromName(TEXT("BTN_Quit")) : nullptr;
            auto* Actions = Menu ? Cast<UPanelWidget>(Menu->GetWidgetFromName(TEXT("MenuActions"))) : nullptr;
            if (!Test->TestNotNull(TEXT("The settings menu has the title-screen button"), Title) || !Actions || !Quit) return Finish();
            Test->TestTrue(TEXT("The title-screen action is directly above quit"),
                Actions->GetChildIndex(Title->GetParent()) + 1 == Actions->GetChildIndex(Quit->GetParent()));
            auto* Caption = Cast<UTextBlock>(Title->GetContent());
            Test->TestTrue(TEXT("The title-screen action has a localized caption"), Caption && !Caption->GetText().IsEmpty());
            Test->TestTrue(TEXT("Capture the settings page with the title-screen action"), CaptureGameWindow(World, TEXT("04_Title_Button.png")));
            Menu->SelectTab(TEXT("Settings"));
            for (int32 Index = 0; Index < 4; ++Index) Menu->HandleMenuKey(EKeys::Gamepad_DPad_Down);
            Test->TestEqual(TEXT("Gamepad navigation highlights the title-screen action"), Menu->SettingsActionIndex, 4);
            Menu->HandleMenuKey(EKeys::Gamepad_FaceButton_Bottom);
            if (!Test->TestEqual(TEXT("Using the settings action enters the title flow"), Flow->Phase, EICGameFlowPhase::Title)) return Finish();
            Next(7);
            return false;
        }
        if(Stage==8)
        {
            if(PC->IsMainMenuLevel()||Flow->Phase!=EICGameFlowPhase::Playing||!PC->Menu.IsEmpty()||!Partition||!Partition->IsAllStreamingCompleted())return false;
            Test->TestTrue(TEXT("Continue restores the far position"),FVector::Dist(Player->GetActorLocation(),SavedPosition)<150);
            FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(Player);const FVector P=Player->GetActorLocation();
            Test->TestTrue(TEXT("Continue waits for far ground collision"),World->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,450),ECC_Visibility,Q));
            Next(9);return false;
        }
        if(Stage==9)
        {
            if(Now-StageAt<5)return false;
            Test->TestFalse(TEXT("Restored player remains alive"),PC->IsDead());
            Test->TestTrue(TEXT("Capture actual continued play window"),CaptureGameWindow(World,TEXT("03_R16_Continue.png")));
            PC->SetGold(SavedGold + 42);
            PC->OpenLoadMenu();
            PC->SelectSessionSlot(1);
            PC->RequestLoadPlayer();
            Test->TestEqual(TEXT("Reloading the active slot prompts for confirmation"), PC->Menu, FString(TEXT("Confirm")));
            PC->ConfirmModal(true);
            Test->TestEqual(TEXT("Refreshing the active slot shows the loading cover"), PC->Menu, FString(TEXT("Loading")));
            Next(10);
            return false;
        }
        if (Stage == 10)
        {
            if (Now - StageAt > 55.0)
            {
                Test->AddError(TEXT("Reloading the active slot did not return to gameplay"));
                return Finish();
            }
            if (Flow->Phase != EICGameFlowPhase::Playing || !PC->Menu.IsEmpty()) return false;
            Test->TestEqual(TEXT("Reloading the active slot restores saved gold"), PC->GetWorldState()->ExportState().Gold, SavedGold);
            Test->TestTrue(TEXT("Reloading the active slot restores the far position"), FVector::Dist(Player->GetActorLocation(), SavedPosition) < 150);
            PC->SetMenu(TEXT("Settings"));
            auto* Settings = PC->SettingsScreen.Get();
            auto* Button = Settings ? Cast<UButton>(Settings->GetWidgetFromName(TEXT("BTN_Unstuck"))) : nullptr;
            if (!Test->TestNotNull(TEXT("Settings has a recovery button in the distant region"), Button)) return Finish();
            Button->OnClicked.Broadcast();
            Next(11);
            return false;
        }
        if (Stage == 11)
        {
            if (Now - StageAt > 43.0)
            {
                Test->AddError(TEXT("The recovery countdown did not return to gameplay"));
                return Finish();
            }
            if (!PC->Menu.IsEmpty())
            {
                TArray<UUserWidget*> Widgets;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICUnstuckWidget::StaticClass(), false);
                for (auto* Widget : Widgets)
                    if (auto* Cover = Widget->GetWidgetFromName(TEXT("UnstuckLoading")); Widget->GetParent() && Cover && Cover->IsVisible())
                    {
                        if (UnstuckCoverAt <= 0.0) UnstuckCoverAt = Now;
                        else if (!bCapturedUnstuckCover && Now - UnstuckCoverAt >= .1)
                            bCapturedUnstuckCover = CaptureGameWindow(World, TEXT("05_Unstuck_Loading.png"));
                    }
                return false;
            }
            FVector Home;
            Test->TestTrue(TEXT("The recovery loading cover was rendered before returning to gameplay"), bCapturedUnstuckCover);
            Test->TestTrue(TEXT("Recovery arrives at the village home anchor"),
                Player->PartyWarp->GetHomeRecoveryLocation(Home) && FVector::Dist2D(Player->GetActorLocation(), Home) < 100);
            Test->TestEqual(TEXT("Recovery preserves the saved gold"), PC->GetWorldState()->ExportState().Gold, SavedGold);
            return Finish();
        }
        if ((Stage >= 54 && Stage <= 62) || Stage == 68) return CheckTravelAndMenus(*World, *PC, *Player, Now);
        return false;
    }
private:
    bool ReviewWorkGrip(UWorld& World,AICPlayerController& PC,AICPlayerCharacter& Player,double Now,
        UWorldPartitionSubsystem* Partition)
    {
        if (Now-StageAt<3. || !Partition || !Partition->IsAllStreamingCompleted()) return false;
        auto* Gather=PC.GetGameInstance()->GetSubsystem<UICGatheringSubsystem>();
        const FName Resources[]={TEXT("RES_NEW_TREE_R01"),TEXT("RES_NEW_R01_M01")};
        const int32 ToolIndex=WorkReviewIndex%UE_ARRAY_COUNT(Resources);
        const bool bFemale=WorkReviewIndex>=UE_ARRAY_COUNT(Resources);
        const FString Folder=FString(ToolIndex==0?TEXT("Axe"):TEXT("Pickaxe"))+(bFemale?TEXT("_Female"):TEXT(""));
        if (WorkReviewStarted<0.)
        {
            auto* Definitions=PC.GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
            FICDefinitionResult Lookup;
            const auto* Resource=Definitions->Find<FICResourceRow>(Resources[ToolIndex],Lookup);
            const auto* Production=Resource?Definitions->Find<FICProductionRow>(Resource->ProductionID,Lookup):nullptr;
            if (!Test->TestTrue(TEXT("Load the live woodcutting or mining definition"),Resource&&Production)) return Finish();
            auto* NodeClass=Resource->ResourceActorClass.LoadSynchronous();
            WorkReviewToolClass=Production->WorkToolClass.LoadSynchronous();
            if (!Test->TestTrue(TEXT("Load the authored resource and tool actors"),NodeClass&&WorkReviewToolClass.IsValid())) return Finish();

            const auto Location=Player.GetActorLocation();
            const auto Target=Location+FVector(152,0,0);
            FHitResult Ground;
            FCollisionQueryParams Trace(SCENE_QUERY_STAT(WorkGripReviewGround),false,&Player);
            const auto GroundPoint=World.LineTraceSingleByChannel(Ground,Target+FVector(0,0,150),Target-FVector(0,0,350),ECC_Visibility,Trace)
                ? Ground.ImpactPoint+FVector(0,0,2) : Target-FVector(0,0,Player.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            const FTransform NodePosition(GroundPoint);
            auto* Node=World.SpawnActorDeferred<AICLifeActor>(NodeClass,NodePosition,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
            if (!Test->TestNotNull(TEXT("Spawn the real resource actor in the test world"),Node)) return Finish();
            Node->LifeType=EICDefinitionType::Resource;
            Node->DefinitionID=Resources[ToolIndex];
            Node->PointID=FName(*FString::Printf(TEXT("IC_REVIEW_%s"),*Folder));
            Node->FinishSpawning(NodePosition);
            WorkReviewNode=Node;

            const auto Eye=Location+FVector(90,360,132);
            const auto LookAt=Location+FVector(42,0,40);
            auto* Camera=World.SpawnActor<ACameraActor>(Eye,(LookAt-Eye).Rotation());
            Camera->GetCameraComponent()->SetFieldOfView(47.f);
            PC.SetViewTarget(Camera);
            WorkReviewCamera=Camera;
            WorkReviewExpected=Resource->Yields[0].ItemID;
            WorkReviewInitialCount=PC.GetInventory()->CountItem(WorkReviewExpected);
            WorkReviewRequiredCount=Resource->Yields[0].Count;
            if (!Test->TestTrue(TEXT("Interact with the actual ore or tree"),Node->TryInteract(&PC)&&Gather->IsGathering())) return Finish();
            WorkReviewStarted=World.GetTimeSeconds();
            WorkReviewSamples=TEXT("Seconds,MontagePosition,GripDistanceCm,RotationStepDegrees,RollStepDegrees\n");
            return false;
        }

        if (Gather->IsGathering())
        {
            const double Elapsed=World.GetTimeSeconds()-WorkReviewStarted;
            if (!WorkReviewFrames.IsEmpty() && Elapsed-WorkReviewFrames.Last().At<.047) return false;
            TArray<AActor*> Attached;
            Player.GetAttachedActors(Attached);
            auto** Held=Attached.FindByPredicate([this](auto* Actor){return Actor->IsA(WorkReviewToolClass.Get())&&!Actor->IsHidden();});
            auto* Anim=Player.GetMesh()->GetAnimInstance();
            const auto* Montage=Anim?Anim->GetCurrentActiveMontage():nullptr;
            if (Held&&Montage)
            {
                const FName Socket=(*Held)->GetAttachParentSocketName();
                const double Grip=FVector::Dist((*Held)->GetActorLocation(),Player.GetMesh()->GetSocketLocation(Socket));
                const auto Rotation=(*Held)->GetActorQuat();
                const bool bFirst=WorkReviewFrames.IsEmpty();
                const auto Turn=bFirst?0.:FMath::RadiansToDegrees(WorkReviewRotation.AngularDistance(Rotation));
                const auto Aligned=FQuat::FindBetweenNormals(WorkReviewRotation.GetAxisZ(),Rotation.GetAxisZ())*WorkReviewRotation;
                const auto Roll=bFirst?0.:FMath::RadiansToDegrees(Aligned.AngularDistance(Rotation));
                const double Step=bFirst?0.:Elapsed-WorkReviewFrames.Last().At;
                FGameFrame Frame;
                Frame.At=Elapsed;
                Frame.Angle=Anim->Montage_GetPosition(Montage);
                if (ReadGameWindow(&World,Frame))
                {
                    WorkReviewSamples+=FString::Printf(TEXT("%.4f,%.4f,%.4f,%.3f,%.3f\n"),Elapsed,Frame.Angle,Grip,Turn,Roll);
                    WorkReviewRotation=Rotation;
                    WorkReviewFrames.Add(MoveTemp(Frame));
                    Test->TestTrue(TEXT("The tool's grip follows the hand during this frame"),Grip<1.);
                    if (Elapsed>.16 && Step<.11)
                        Test->TestTrue(TEXT("The tool does not flip around its shaft during the swing"),Roll<105.);
                }
            }
            return false;
        }

        Test->TestTrue(TEXT("Record the playable swing at multiple animation phases"),WorkReviewFrames.Num()>=20);
        Test->TestTrue(TEXT("The real gathering animation advances through at least half a second"),
            WorkReviewFrames.ContainsByPredicate([](const FGameFrame& Frame){return Frame.Angle>.5f;}));
        Test->TestTrue(TEXT("The normal gathering loop awards its material"),
            PC.GetInventory()->CountItem(WorkReviewExpected)>=WorkReviewInitialCount+WorkReviewRequiredCount);
        IFileManager::Get().MakeDirectory(*(Output/Folder),true);
        for (int32 Index=0;Index<WorkReviewFrames.Num();++Index)
            Test->TestTrue(TEXT("Save the actual gameplay frame"),WriteGameFrame(WorkReviewFrames[Index],
                Folder/FString::Printf(TEXT("Frame%03d.png"),Index)));
        Test->TestTrue(TEXT("Save animation and grip measurements"),FFileHelper::SaveStringToFile(WorkReviewSamples,*(Output/Folder/TEXT("Timing.csv"))));
        WorkReviewFrames.Reset();
        PC.SetViewTarget(&Player);
        WorkReviewCamera->Destroy();
        WorkReviewNode->Destroy();
        WorkReviewStarted=-1.;
        StageAt=Now;
        ++WorkReviewIndex;
        if (WorkReviewIndex==UE_ARRAY_COUNT(Resources)) Player.ApplyPreset(1);
        return WorkReviewIndex==UE_ARRAY_COUNT(Resources)*2?Finish():false;
    }

    bool CheckLifePresentation(UWorld& World, AICPlayerController& PC, AICPlayerCharacter& Player, double Now)
    {
        if (Now-StageAt<.55) return false;
        if (Stage == 78)
        {
            Test->TestTrue(TEXT("Capture settings with the watercolor controls"),PC.SettingsScreen&&
                CaptureGameWindow(&World,TEXT("07_Settings.png")));
            PC.PlayerDied();
            Next(79);return false;
        }
        if (Stage == 79)
        {
            Test->TestTrue(TEXT("Capture the three watercolor death actions"),PC.DeathScreen&&
                CaptureGameWindow(&World,TEXT("08_Death.png")));
            return Finish();
        }
        if (Stage == 69)
        {
            auto* Notice=PC.Screen?Cast<UICGameplayNoticeWidget>(PC.Screen->GetWidgetFromName(TEXT("HUD_GameplayNotice"))):nullptr;
            const auto* Caption=Notice?Cast<UTextBlock>(Notice->GetWidgetFromName(TEXT("TXT_GameplayNotice"))):nullptr;
            const auto* Wash=Notice?Cast<UBorder>(Notice->GetWidgetFromName(TEXT("GameplayNoticeWash"))):nullptr;
            const auto* NoticeSlot=Notice?Cast<UCanvasPanelSlot>(Notice->Slot):nullptr;
            Test->TestTrue(TEXT("The real autosave appears on watercolor at the lower right"),
                Notice&&Notice->IsVisible()&&Caption&&Caption->GetText().ToString()==TEXT("자동저장 완료")&&
                Wash&&Wash->Background.GetResourceObject()&&NoticeSlot&&NoticeSlot->GetAnchors().Minimum==FVector2D(1.,1.));
            TArray<UUserWidget*> Notices;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(&World,Notices,UICRewardNoticeWidget::StaticClass(),false);
            Test->TestTrue(TEXT("Reward HUD uses only the icon and actual amount in two vertical rows"),
                Notices.ContainsByPredicate([](const auto* Reward)
                {
                    const auto* Rows=Cast<UVerticalBox>(Reward->GetWidgetFromName(TEXT("RewardRows")));
                    if (!Reward->GetParent()||!Rows||Rows->GetChildrenCount()!=2) return false;
                    const auto* Gold=Cast<UUserWidget>(Rows->GetChildAt(0));
                    const auto* Item=Cast<UUserWidget>(Rows->GetChildAt(1));
                    const auto* GoldCount=Gold?Cast<UTextBlock>(Gold->GetWidgetFromName(TEXT("TXT_RewardCount"))):nullptr;
                    const auto* ItemCount=Item?Cast<UTextBlock>(Item->GetWidgetFromName(TEXT("TXT_RewardCount"))):nullptr;
                    return GoldCount&&ItemCount&&GoldCount->GetText().ToString()==TEXT("+4000")&&
                        ItemCount->GetText().ToString()==TEXT("+3")&&!Item->GetWidgetFromName(TEXT("RewardCloud"));
                }));
            Test->TestTrue(TEXT("Capture the reward HUD and gathering gauge"),CaptureGameWindow(&World,TEXT("02_RewardsAndGather.png")));
            LifePreviewGauge->SetFishingDirection(2,1,4,.66f,false);
            Next(70);return false;
        }
        if (Stage == 70)
        {
            TArray<UUserWidget*> Rewards;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(&World,Rewards,UICRewardNoticeWidget::StaticClass(),false);
            Test->TestFalse(TEXT("The quick reward flash has been removed after a second"),
                Rewards.ContainsByPredicate([](const auto* Reward){return Reward->GetParent()!=nullptr;}));
            const auto* Notice=PC.Screen?PC.Screen->GetWidgetFromName(TEXT("HUD_GameplayNotice")):nullptr;
            Test->TestTrue(TEXT("The autosave notice is still at full opacity after the reward is gone"),
                Notice&&Notice->IsVisible()&&FMath::IsNearlyEqual(Notice->GetRenderOpacity(),1.f));
            Test->TestTrue(TEXT("Capture the direction timing HUD"),CaptureGameWindow(&World,TEXT("03_FishingTiming.png")));
            Next(80);return false;
        }
        if (Stage == 80)
        {
            if (Now-StageAt<2.4) return false;
            auto* Notice=PC.Screen?PC.Screen->GetWidgetFromName(TEXT("HUD_GameplayNotice")):nullptr;
            Test->TestTrue(TEXT("The autosave notice disappears after the hold and fade"),Notice&&!Notice->IsVisible());
            const FText FishingHint=NSLOCTEXT("ICFishing","BusyCast","전투 또는 다른 행동 중에는 낚시할 수 없습니다.");
            PC.ShowLocalized(FishingHint);
            const auto* Caption=Notice?Cast<UTextBlock>(CastChecked<UUserWidget>(Notice)->GetWidgetFromName(TEXT("TXT_GameplayNotice"))):nullptr;
            Test->TestTrue(TEXT("Gameplay messages reuse the same watercolored notice"),
                Notice&&Notice->IsVisible()&&Caption&&Caption->GetText().EqualTo(FishingHint));
            LifePreviewGauge->RemoveFromParent();
            const FInputKeyEventArgs FishingRod(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::H,IE_Pressed,1.f);
            const FInputKeyEventArgs FishingCast(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::J,IE_Pressed,1.f);
            const FVector Landing=Player.GetActorLocation()+Player.GetActorForwardVector()*450.-FVector(0,0,20);
            const FVector Eye=Player.GetActorLocation()+FVector(0,0,140);
            const FTransform CameraBefore=Player.Camera->GetComponentTransform();
            auto* Water=World.SpawnActorDeferred<AICFishingWaterArea>(AICFishingWaterArea::StaticClass(),FTransform::Identity);
            if (!Test->TestNotNull(TEXT("An isolated gameplay fishing spot"),Water)) return Finish();
            Water->DefinitionID=TEXT("FPT_WATER_R01_A");
            auto& Patch=Water->Patches.AddDefaulted_GetRef();
            Patch.SurfaceHeight=Landing.Z;Patch.bClipToLandscape=false;
            for (const FVector2D Corner : {FVector2D(-90,-90),FVector2D(90,-90),FVector2D(90,90),FVector2D(-90,90)})
                Patch.Outline.Add(FVector2D(Landing)+Corner);
            Water->FinishSpawning(FTransform::Identity);
            PC.InputKey(FishingRod);
            Test->TestTrue(TEXT("H draws the real fishing rod during gameplay"),Player.LifeActions->IsFishingRodEquipped());
            Player.LifeActions->TickComponent(5.f,LEVELTICK_All,nullptr);
            Player.Camera->SetWorldLocationAndRotation(Eye,(Landing-Eye).Rotation());
            PC.InputKey(FishingCast);
            auto* Fishing=PC.GetGameInstance()->GetSubsystem<UICGatheringSubsystem>();
            Test->TestTrue(TEXT("J starts the real cast using the current water table"),Fishing->IsGathering());
            PC.InputKey(FishingRod);
            Test->TestFalse(TEXT("H puts the real fishing rod away"),Player.LifeActions->IsFishingRodEquipped());
            Test->TestFalse(TEXT("Putting away the rod clears the cast"),Fishing->IsGathering());
            Player.Camera->SetWorldTransform(CameraBefore);
            Water->Destroy();
            auto* State=PC.GetWorldState();
            auto Snapshot=State->ExportState();
            auto* Codex=PC.GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
            auto* Pets=PC.GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
            TArray<int32> Species;
            for (const auto Region : {FName(TEXT("R01")), FName(TEXT("R02"))})
                for (const auto* Row : Codex->PetSpecies())
                    if (Row->RegionID==Region && Species.Num()<5)
                    {
                        Species.Add(Row->PetCodexIndex);
                        Snapshot.Codex.PetEssence.Add(Row->PetCodexIndex,100);
                    }
            if (!Test->TestEqual(TEXT("Enough actual species for the populated ranch test"),Species.Num(),5) ||
                !Test->TestTrue(TEXT("Seed synthesis ingredients in the isolated preview"),State->CommitGameplayTransaction(Snapshot,FGuid::NewGuid()))) return Finish();
            for (int32 ID : Species)
            {
                FText Reason;
                const bool bCreated=Pets->Synthesize(ID,Reason);
                if (!Test->TestTrue(FString::Printf(TEXT("Synthesize pet %d (%s)"),ID,*Reason.ToString()),bCreated)) return Finish();
            }
            Test->TestTrue(TEXT("Equip the first pet"),Codex->EquipPet(Pets->OwnedPets()[0],UICWorldStateSubsystem::PlayerId()));
            for (TActorIterator<AICPetFence> Ranch(&World); Ranch; ++Ranch)
            {
                if (Ranch->PieceID!=AICPetFence::StarterRanchID()) continue;
                const FVector At=Ranch->GetInteractionPoint(Player.GetActorLocation());
                Player.GetCharacterMovement()->StopMovementImmediately();
                Player.SetActorLocation(At+FVector(0,0,Player.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),false,nullptr,ETeleportType::TeleportPhysics);
                if (!Test->TestTrue(TEXT("Open the actual starter ranch"),Ranch->TryInteract(&PC))) return Finish();
                Next(71);return false;
            }
            Test->AddError(TEXT("The starter ranch actor is missing"));
            return Finish();
        }
        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(&World,Widgets,UICPetActivitiesWidget::StaticClass(),false);
        const auto* Mounted=Widgets.FindByPredicate([](auto* Widget){return Widget->GetParent()&&Widget->GetWidgetFromName(TEXT("RanchRosterGrid"));});
        auto* Ranch=Mounted?*Mounted:nullptr;
        if (!Test->TestNotNull(TEXT("The dedicated ranch WBP stays mounted"),Ranch)) return Finish();
        auto* Grid=Cast<UUniformGridPanel>(Ranch->GetWidgetFromName(TEXT("RanchRosterGrid")));
        const auto Click = [&](const TCHAR* Name){return ClickWidget(World,Ranch->GetWidgetFromName(Name));};
        const auto Status = PC.GetWorldState()->GetCodexState();
        const auto Fence=AICPetFence::StarterRanchID();
        switch (Stage)
        {
        case 71:
            if (!Test->TestEqual(TEXT("First ranch screen has ten cells"),Grid->GetChildrenCount(),10)) return Finish();
            Test->TestEqual(TEXT("The ranch has its own combine button"),
                CastChecked<UTextBlock>(Ranch->GetWidgetFromName(TEXT("PetCareLabel")))->GetText().ToString(),FString(TEXT("조합하기")));
            Test->TestEqual(TEXT("The ranch has a separate scout button"),
                CastChecked<UTextBlock>(Ranch->GetWidgetFromName(TEXT("PetFarmLabel")))->GetText().ToString(),FString(TEXT("정찰하기")));
            {
                auto* Cell=Cast<UUserWidget>(Grid->GetChildAt(2));
                if (!Test->TestTrue(TEXT("Click an actual pet card"),Cell&&ClickWidget(World,Cell->GetWidgetFromName(TEXT("BTN_Cell"))))) return Finish();
                const auto* Selection=Cast<UTextBlock>(Ranch->GetWidgetFromName(TEXT("RanchSelectedPet")));
                const auto* Label=Cast<UTextBlock>(Cell->GetWidgetFromName(TEXT("TXT_Name")));
                Test->TestTrue(TEXT("The selected pet is shown in the detail column"),
                    Selection && Label && Selection->GetText().ToString().Contains(Label->GetText().ToString()));
            }
            if (!Click(TEXT("PetCare"))) return Finish();
            break;
        case 72:
            Test->TestTrue(TEXT("Capture the parent cards before starting"),CaptureGameWindow(&World,TEXT("10_BreedSelection.png")));
            if (!Click(TEXT("PetPrimary"))) return Finish();
            break;
        case 73:
            if (!Test->TestTrue(TEXT("The clicked ranch workflow started an actual breeding job"),Status.Breeding.Contains(Fence))) return Finish();
            Test->TestTrue(TEXT("Capture the busy breeding screen"),CaptureGameWindow(&World,TEXT("05_Breeding.png")));
            if (!Click(TEXT("PetClose"))) return Finish();
            break;
        case 74:
            if (!Click(TEXT("PetFarm"))) return Finish();
            break;
        case 75:
            Test->TestTrue(TEXT("Capture the scout selector before dispatch"),CaptureGameWindow(&World,TEXT("11_ScoutSelection.png")));
            if (!Click(TEXT("RanchScoutDispatch"))) return Finish();
            break;
        case 76:
            if (!Test->TestTrue(TEXT("The clicked scout workflow dispatches a free pet"),Status.Tracking.ID.IsValid())) return Finish();
            {
                const auto* Breeding=Status.Breeding.Find(Fence);
                Test->TestTrue(TEXT("The dispatched dragon is neither a parent nor equipped"),Breeding &&
                    Status.Tracking.Pet!=Breeding->ParentA&&Status.Tracking.Pet!=Breeding->ParentB&&
                    !Status.CharacterPets.FindKey(Status.Tracking.Pet));
            }
            Test->TestTrue(TEXT("Capture the active scouting screen"),CaptureGameWindow(&World,TEXT("06_Scouting.png")));
            if (!Click(TEXT("PetClose"))) return Finish();
            break;
        case 77:
            {
                TSet<FString> Actual;
                for (auto* Widget : Grid->GetAllChildren())
                    if (auto* Cell=Cast<UUserWidget>(Widget))
                        if (auto* Label=Cast<UTextBlock>(Cell->GetWidgetFromName(TEXT("TXT_Progress"))))
                            Actual.Add(Label->GetText().ToString());
                Test->TestTrue(TEXT("Roster simultaneously displays equipped, breeding and scouting statuses"),
                    Actual.Contains(TEXT("[착용중]"))&&Actual.Contains(TEXT("[사육중]"))&&Actual.Contains(TEXT("[정찰중]")));
                Test->TestTrue(TEXT("Capture the inventory-style ranch roster"),CaptureGameWindow(&World,TEXT("04_RanchRoster.png")));
                auto* State=PC.GetWorldState();
                auto Snapshot=State->ExportState();
                auto& Job=Snapshot.Codex.Breeding.FindChecked(Fence);
                Job.ReadyAtMinute=PC.GetTime()->GetClock().GameMinute;
                TArray<FName> Donors;
                for (const auto& Pair : Snapshot.Codex.Individuals)
                    if (Pair.Value.Monster!=Job.Pending.Monster) Donors.AddUnique(Pair.Value.Monster);
                if (!Test->TestTrue(TEXT("There are two distinct color and face donors for the preview hatch"),Donors.Num()>=2)) return Finish();
                Job.Pending.ColorSource=Donors[0];
                Job.Pending.FaceSource=Donors[1];
                const bool bSaved=State->CommitGameplayTransaction(Snapshot,FGuid::NewGuid());
                auto* Pets=PC.GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
                if (!Test->TestTrue(TEXT("Claim an actual offspring with two inherited materials"),bSaved&&Pets->ClaimHatch(Fence,TEXT("별빛")))) return Finish();
                CastChecked<UICPetActivitiesWidget>(Ranch)->RefreshChoices();
                Next(81);return false;
            }
        case 81:
            {
                auto* Child=Cast<UUserWidget>(Grid->GetChildAt(5));
                if (!Test->TestTrue(TEXT("Select the newly hatched offspring card"),Child&&ClickWidget(World,Child->GetWidgetFromName(TEXT("BTN_Cell"))))) return Finish();
                break;
            }
        case 82:
            {
                auto* Child=CastChecked<UUserWidget>(Grid->GetChildAt(5));
                const auto* Icon=CastChecked<UImage>(Child->GetWidgetFromName(TEXT("IMG_Icon")));
                const auto* Detail=CastChecked<UImage>(Ranch->GetWidgetFromName(TEXT("PetPortrait")));
                auto* Brush=Cast<UMaterialInstanceDynamic>(Icon->GetBrush().GetResourceObject());
                if (!Test->TestTrue(TEXT("The hybrid card and details share the rendered offspring portrait"),
                    Brush&&Brush==Detail->GetBrush().GetResourceObject()&&Icon->IsVisible()&&Detail->IsVisible())) return Finish();
                const auto* BaseCell=CastChecked<UUserWidget>(Grid->GetChildAt(0));
                const auto* BaseIcon=CastChecked<UImage>(BaseCell->GetWidgetFromName(TEXT("IMG_Icon")));
                auto* BaseBrush=Cast<UMaterialInstanceDynamic>(BaseIcon->GetBrush().GetResourceObject());
                Test->TestTrue(TEXT("Basic and crossbred dragons use their own transparent portraits"),
                    BaseBrush&&BaseBrush!=Brush&&BaseBrush->GetBlendMode()==BLEND_Translucent&&Brush->GetBlendMode()==BLEND_Translucent);
                const auto FillsPortrait=[](UMaterialInstanceDynamic* Art)
                {
                    auto* Target=Art?Cast<UTextureRenderTarget2D>(Art->K2_GetTextureParameterValue(TEXT("PortraitCapture"))):nullptr;
                    if (!Target) return false;
                    TArray<FFloat16Color> Pixels;
                    if (!Target->GameThread_GetRenderTargetResource()->ReadFloat16Pixels(Pixels)) return false;
                    const int32 Width=Target->SizeX,Height=Target->SizeY;
                    FIntPoint Min(Width,Height),Max(-1,-1);
                    for (int32 Index=0;Index<Pixels.Num();++Index)
                    {
                        if (Pixels[Index].A.GetFloat()>=.15f) continue;
                        const FIntPoint Point(Index%Width,Index/Width);
                        Min=Min.ComponentMin(Point);
                        Max=Max.ComponentMax(Point);
                    }
                    const auto Size=Max-Min;
                    return FMath::Max(Size.X,Size.Y)>=Width*.77 && Min.X>1 && Min.Y>1 && Max.X<Width-2 && Max.Y<Height-2;
                };
                Test->TestTrue(TEXT("Both dragon portraits fill the frame with room for the silhouette"),FillsPortrait(BaseBrush)&&FillsPortrait(Brush));
                Test->TestTrue(TEXT("Capture the larger portraits and detail in the ranch"),CaptureGameWindow(&World,TEXT("09_DragonPortraits.png")));
                break;
            }
        case 83:
            if (!Click(TEXT("PetFarm"))) return Finish();
            break;
        case 84:
            {
                auto* State=PC.GetWorldState();
                auto Snapshot=State->ExportState();
                auto& Job=Snapshot.Codex.Tracking;
                if (!Test->TestTrue(TEXT("The saved scout is still on assignment"),Job.ID.IsValid()&&!Job.Item.IsNone())) return Finish();
                ScoutRewardItem=Job.Item;
                ExpectedScoutRewardCount=PC.GetInventory()->CountItem(Job.Item)+Job.Count;
                Job.ReadyAtSecond=PC.GetTime()->GetClock().PlaySecond;
                if (!Test->TestTrue(TEXT("Finish the assignment in this isolated playthrough"),State->CommitGameplayTransaction(Snapshot,FGuid::NewGuid()))) return Finish();
                CastChecked<UICPetActivitiesWidget>(Ranch)->RefreshChoices();
                break;
            }
        case 85:
            {
                auto* Reward=Cast<UTextBlock>(Ranch->GetWidgetFromName(TEXT("RanchResultName")));
                if (!Test->TestTrue(TEXT("The returned item appears in the result panel"),Reward&&Reward->IsVisible()&&!Reward->GetText().IsEmpty())) return Finish();
                Test->TestTrue(TEXT("Capture the returned scout reward"),CaptureGameWindow(&World,TEXT("12_ScoutReward.png")));
                if (!Click(TEXT("PetPrimary"))) return Finish();
                break;
            }
        case 86:
            {
                if (!Test->TestTrue(TEXT("One click collects the saved scout job"),!Status.Tracking.ID.IsValid())) return Finish();
                Test->TestEqual(TEXT("The actual inventory receives the scout reward once"),PC.GetInventory()->CountItem(ScoutRewardItem),ExpectedScoutRewardCount);
                if (!Click(TEXT("PetClose"))) return Finish();
                PC.SetMenu(TEXT("Settings"));
                Next(78);return false;
            }
        default: break;
        }
        Next(Stage+1);return false;
    }

    bool CheckTravelAndMenus(UWorld& World, AICPlayerController& PC, AICPlayerCharacter& Player, double Now)
    {
        if (Stage == 54)
        {
            if (Now - StageAt < .5) return false;
            auto* Menu = PC.Screen ? Cast<UICGameMenuWidget>(PC.Screen->GetWidgetFromName(TEXT("GameMenu"))) : nullptr;
            auto* Close = Menu ? Menu->GetWidgetFromName(TEXT("PartyMenuClose")) : nullptr;
            if (!Test->TestNotNull(TEXT("Shared menu has one close button"), Close)) return Finish();
            const auto Position = Close->GetRenderTransform().Translation;
            Test->TestTrue(TEXT("Capture inventory style"), CaptureGameWindow(&World, TEXT("03_Inventory.png")));
            for (const FName Tab : UICGameMenuWidget::Tabs())
            {
                Test->TestTrue(TEXT("Every tab uses the shared shell"), Menu->SelectTab(Tab));
                Test->TestTrue(TEXT("Tab change preserves the same visible close button and position"),
                    Close->IsVisible() && Close->GetRenderTransform().Translation == Position);
            }
            PC.SetMenu(TEXT("Settings"));
            Next(55);
            return false;
        }
        if (Stage == 55)
        {
            auto* Widget = PC.SettingsScreen.Get();
            if (!Widget || Now - StageAt < .4) return false;
            auto* Slider = Cast<USlider>(Widget->GetWidgetFromName(TEXT("OPTION_CameraSensitivity")));
            auto* Close = Cast<UButton>(Widget->GetWidgetFromName(TEXT("BTN_SettingsCloseX")));
            if (!Test->TestNotNull(TEXT("Real settings control"), Slider) || !Test->TestNotNull(TEXT("Settings uses the watercolor close icon"), Close)) return Finish();
            Slider->OnValueChanged.Broadcast(UICGameUserSettings::Get()->CameraSensitivity < 1.7f ? 1.85f : 1.25f);
            Close->OnClicked.Broadcast();
            Next(56);
            return false;
        }
        if (Stage == 56)
        {
            if (Now - StageAt < .4) return false;
            auto* Widget = PC.SettingsScreen.Get();
            auto* Modal = Widget ? Widget->GetWidgetFromName(TEXT("SettingsDiscardOverlay")) : nullptr;
            if (!Test->TestTrue(TEXT("Dirty settings stay open with their confirmation"), Modal && Modal->IsVisible())) return Finish();
            Test->TestTrue(TEXT("Capture the discard confirmation"), CaptureGameWindow(&World, TEXT("04_SettingsDiscard.png")));
            CastChecked<UButton>(Widget->GetWidgetFromName(TEXT("BTN_DiscardSettings")))->OnClicked.Broadcast();
            Test->TestTrue(TEXT("Confirmed discard leaves settings"), PC.Menu != TEXT("Settings"));
            auto Progress = PC.GetWorldState()->ExportState();
            Progress.UnlockedWarps.Remove(TEXT("WRP_ATLAS_R01"));
            Progress.UnlockedWarps.Add(TEXT("WRP_ATLAS_R02"));
            Progress.DiscoveredRegionIDs.Add(TEXT("R02"));
            if (!Test->TestTrue(TEXT("Unlock R02 in isolated test state"), PC.GetWorldState()->ApplyWorldProgress(Progress))) return Finish();
            PC.OpenPortalMap(TEXT("WRP_ATLAS_R01"));
            Next(68);
            return false;
        }
        if (Stage == 57 || Stage == 59 || Stage == 68)
        {
            if (Now - StageAt < .5) return false;
            TArray<UUserWidget*> Widgets;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(&World, Widgets, UICMapWidget::StaticClass(), false);
            for (auto* Candidate : Widgets)
                if (auto* Map = Cast<UICMapWidget>(Candidate); Map && !Map->bMinimap && Map->GetParent())
                {
                    auto* Host = Cast<USizeBox>(Map->GetWidgetFromName(TEXT("AtlasHost")));
                    auto* Atlas = Host ? Cast<UICAtlasMapView>(Host->GetContent()) : nullptr;
                    if (!Test->TestNotNull(TEXT("Portal WBP contains the editable atlas WBP"), Atlas)) return Finish();
                    if (Stage == 68)
                    {
                        auto* Paper = Map->GetWidgetFromName(TEXT("IMG_PortalPaper"));
                        auto* Title = Map->GetWidgetFromName(TEXT("TXT_MapTitle"));
                        auto* Help = Map->GetWidgetFromName(TEXT("TXT_MapHelp"));
                        auto* Close = Map->GetWidgetFromName(TEXT("BTN_MapClose"));
                        if (!Paper || !Title || !Help || !Close) { Test->AddError(TEXT("Portal framing widgets are missing")); return Finish(); }
                        const auto PaperGeometry = Paper->GetCachedGeometry();
                        const auto MapGeometry = Host->GetCachedGeometry();
                        const auto Center = [](const FGeometry& Geo) { return Geo.LocalToAbsolute(Geo.GetLocalSize() * .5); };
                        const double PaperWidth = PaperGeometry.GetLocalSize().X;
                        const FVector2D CloseCenter = PaperGeometry.AbsoluteToLocal(Center(Close->GetCachedGeometry()));
                        Test->TestTrue(TEXT("The panel leaves only a narrow horizontal watercolor margin"),
                            PaperWidth > 1. && MapGeometry.GetLocalSize().X / PaperWidth > .92);
                        Test->TestTrue(TEXT("The portal title is centered over the original map"),
                            FMath::Abs(Center(Title->GetCachedGeometry()).X - Center(MapGeometry).X) < 2.);
                        const auto TitleGeometry = Title->GetCachedGeometry();
                        const auto HelpGeometry = Help->GetCachedGeometry();
                        Test->TestTrue(TEXT("The title and help have space above the map"),
                            TitleGeometry.LocalToAbsolute(TitleGeometry.GetLocalSize()).Y < HelpGeometry.GetAbsolutePosition().Y &&
                            HelpGeometry.LocalToAbsolute(HelpGeometry.GetLocalSize()).Y < MapGeometry.GetAbsolutePosition().Y);
                        Test->TestTrue(TEXT("The inventory close icon sits at the upper-right edge of the paper"),
                            CloseCenter.X > PaperWidth * .94 && CloseCenter.X < PaperWidth &&
                            CloseCenter.Y > 0. && CloseCenter.Y < PaperGeometry.GetLocalSize().Y * .1);
                        if (!Test->TestTrue(TEXT("The portal can be closed with its actual X button"),
                            ClickWidget(World, Close) && PC.Menu.IsEmpty())) return Finish();
                        PC.OpenPortalMap(TEXT("WRP_ATLAS_R01"));
                        Next(57);
                        return false;
                    }
                    auto* Action = Map->GetWidgetFromName(TEXT("BTN_PortalTravel"));
                    const auto* R01 = ICAtlas::Region(TEXT("R01"));
                    const auto* R02 = ICAtlas::Region(TEXT("R02"));
                    if (!R01 || !R02 || !Action) return Finish();
                    const auto* Selection = Cast<UTextBlock>(Map->GetWidgetFromName(TEXT("TXT_PortalSelection")));
                    if (Stage == 57)
                    {
                        if (!Test->TestTrue(TEXT("Slate click selects the starting village pin"), ClickWidget(World, Atlas, R01->FeatureUV) &&
                            Atlas->SelectedWarp() == R01->WarpID)) return Finish();
                        Test->TestTrue(TEXT("The source marker is selectable and reads as current location"),
                            Selection && Selection->GetText().ToString().Contains(TEXT("현재 위치")) && !Action->GetIsEnabled());
                    }
                    const auto* Destination = Stage == 57 ? R02 : R01;
                    if (!Test->TestTrue(TEXT("Slate click selects the destination without opening a confirmation"),
                        ClickWidget(World, Atlas, Destination->FeatureUV) && Atlas->SelectedWarp() == Destination->WarpID &&
                        Action->GetIsEnabled() && !Map->IsConfirmingTravel())) return Finish();
                    if (Stage == 57)
                        Test->TestTrue(TEXT("Capture portal selection in the live WBP"), CaptureGameWindow(&World, TEXT("06_PortalSelection.png")));
                    if (!Test->TestTrue(TEXT("Mouse click on the travel button opens confirmation"),
                        ClickWidget(World, Action) && Map->IsConfirmingTravel())) return Finish();
                    Next(Stage == 57 ? 61 : 62);
                    return false;
                }
            Test->AddError(TEXT("The live atlas did not open"));
            return Finish();
        }
        if (Stage == 61 || Stage == 62)
        {
            if (Now - StageAt < .4) return false;
            TArray<UUserWidget*> Widgets;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(&World, Widgets, UICMapWidget::StaticClass(), false);
            for (auto* Candidate : Widgets)
                if (auto* Map = Cast<UICMapWidget>(Candidate); Map && Map->IsConfirmingTravel())
                {
                    if (Stage == 61)
                        Test->TestTrue(TEXT("Capture the themed travel confirmation"), CaptureGameWindow(&World, TEXT("07_PortalConfirmation.png")));
                    ClickWidget(World, Map->GetWidgetFromName(TEXT("BTN_WarpConfirm")));
                    if (!Test->TestTrue(TEXT("Confirmation starts asynchronous warp loading"), Map->IsTraveling())) return Finish();
                    Next(Stage == 61 ? 58 : 60);
                    return false;
                }
            Test->AddError(TEXT("The live travel confirmation did not open"));
            return Finish();
        }
        if (Now - StageAt < 3. || (!PC.Menu.IsEmpty() && Now - StageAt < 48.)) return false;
        const FVector Here = Player.GetActorLocation();
        if (Stage == 58)
        {
            if (!Test->TestTrue(TEXT("Warp arrives in the ruined village and resumes gameplay"),
                PC.Menu.IsEmpty() && !PC.bInEvent && FVector::Dist2D(Here, FVector(-52399, 512722, 0)) < 1500.)) return Finish();
            Test->TestEqual(TEXT("R02 resolves different music"), World.GetSubsystem<UICBGMSubsystem>()->ResolveMusicRow(Here, false), FName(TEXT("BGM_R02")));
            Test->TestTrue(TEXT("Capture the ruined village after streaming"), CaptureGameWindow(&World, TEXT("05_R02.png")));
            PC.OpenPortalMap(TEXT("WRP_ATLAS_R02"));
            Next(59);
            return false;
        }
        bool bAtStartingVillage = false;
        for (TActorIterator<AICWarpStone> Stone(&World); Stone; ++Stone)
            if (Stone->AtlasRegionID == TEXT("R01") && Stone->ArrivalPoint)
                bAtStartingVillage |= FVector::Dist2D(Here, Stone->ArrivalPoint->GetComponentLocation()) < 1500.;
        Test->TestTrue(TEXT("Mouse-selected return warp arrives at the starting village from R02"),
            PC.Menu.IsEmpty() && !PC.bInEvent && bAtStartingVillage);
        return Finish();
    }

    bool CheckFirstQuest(UWorld* World, AICPlayerController* PC, AICPlayerCharacter* Player,
        UWorldPartitionSubsystem* Partition, double Now)
    {
        const FName First(TEXT("QST_MAIN_001"));
        const FName Second(TEXT("QST_MAIN_002"));
        if (bFinishedFirstDialogue) return CheckDialogueOptions(World, PC, Player, Now);
        if (!bOpenedFirstDialogue)
        {
            if (Now - StageAt < 3 || !Partition || !Partition->IsAllStreamingCompleted()) return false;
            AICNPCBase* Helmon = nullptr;
            for (TActorIterator<AICNPCBase> It(World); It; ++It)
                if (It->GetCharacterID() == TEXT("NPC_R01_004")) { Helmon = *It; break; }
            if ((!Helmon || Helmon->IsSleepingForInteraction()) && Now - StageAt < 45) return false;
            if (!Test->TestNotNull(TEXT("Helmon spawned in actual R01"), Helmon)) return true;
            Test->TestTrue(TEXT("New game loaded the World Partition play map"), World->GetMapName().EndsWith(TEXT("L_NewOpenWorld_WP")));
            const auto Before = PC->GetWorldState()->ExportState();
            const auto InitialQuest = Before.Quests.FindRef(First);
            Test->TestTrue(TEXT("First quest was accepted and tracked before speaking"), InitialQuest.bAccepted && InitialQuest.bStarted);
            Test->TestFalse(TEXT("First quest starts incomplete"), InitialQuest.bCompleted);
            Test->TestFalse(TEXT("Second quest has not yet been accepted"), Before.Quests.FindRef(Second).bAccepted);
            const FVector InteractionPosition = Helmon->GetActorLocation() + FVector(150, 0, 0);
            Player->SetActorLocation(InteractionPosition, false, nullptr, ETeleportType::TeleportPhysics);
            PC->SetControlRotation((Helmon->GetActorLocation() - InteractionPosition).Rotation());
            FScriptDelegate OpenDialogue;
            OpenDialogue.BindUFunction(PC, TEXT("HandleNPCInteractionStarted"));
            Helmon->OnInteractionStarted.AddUnique(OpenDialogue);
            const bool bInteracted = Helmon->TryInteract(PC);
            Helmon->OnInteractionStarted.Remove(OpenDialogue);
            if (!Test->TestTrue(TEXT("The live Helmon actor accepts the interaction"), bInteracted)) return true;
            if (!Test->TestNotNull(TEXT("The live dialogue widget opens"), PC->DialogueScreen.Get())) return true;
            Test->TestTrue(TEXT("Helmon starts speech animation in PIE"), Helmon->FacialAnimation && Helmon->FacialAnimation->IsSpeaking());
            FirstSpeaker = Helmon;
            bOpenedFirstDialogue = true;
            StageAt = Now;
            return false;
        }

        if (const auto* Speaker = FirstSpeaker.Get())
        {
            const auto* Mesh = Speaker->GetMesh();
            const auto MorphWeight = [Mesh](FName Name)
            {
                const auto* Target = Mesh->GetSkeletalMeshAsset()->FindMorphTarget(Name);
                const int32* Index = Mesh->ActiveMorphTargets.Find(Target);
                return Index && Mesh->MorphTargetWeights.IsValidIndex(*Index) ? Mesh->MorphTargetWeights[*Index] : 0.f;
            };
            for (const FName Morph : {FName(TEXT("Fcl_MTH_A")), FName(TEXT("Fcl_MTH_I")), FName(TEXT("Fcl_MTH_U")),
                FName(TEXT("Fcl_MTH_E")), FName(TEXT("Fcl_MTH_O"))})
                bMouthMoved |= MorphWeight(Morph) > .08f;
            for (const FName Morph : {FName(TEXT("Fcl_BRW_Sorrow")), FName(TEXT("Fcl_EYE_Sorrow")), FName(TEXT("Fcl_MTH_Sorrow"))})
                bExpressionMoved |= MorphWeight(Morph) > .08f;
        }
        if (Now - StageAt < 1) return false;
        if (const auto* Speaker = FirstSpeaker.Get(); Speaker && Speaker->FacialAnimation && (!bMouthMoved || !bExpressionMoved))
        {
            const auto* Face = Speaker->FacialAnimation.Get();
            Test->AddInfo(FString::Printf(TEXT("Live face after 1s: paused=%d delta=%.4f registered=%d enabled=%d speaking=%d sleeping=%d morphs=%d"),
                World->IsPaused(), World->GetDeltaSeconds(), Face->PrimaryComponentTick.IsTickFunctionRegistered(), Face->IsComponentTickEnabled(),
                Face->IsSpeaking(), Speaker->IsSleepingForInteraction(), Speaker->GetMesh()->ActiveMorphTargets.Num()));
        }
        Test->TestTrue(TEXT("Helmon's mouth morph moves while the line is open"), bMouthMoved);
        Test->TestTrue(TEXT("The authored worried expression reaches the live mesh"), bExpressionMoved);
        const auto Open = PC->GetWorldState()->ExportState();
        Test->TestTrue(TEXT("Capture the quest conversation"), CaptureGameWindow(World, TEXT("01_Quest_Dialogue.png")));
        Test->TestFalse(TEXT("An open dialogue does not complete the first quest"), Open.Quests.FindRef(First).bCompleted);
        Test->TestFalse(TEXT("An open dialogue does not accept the second quest"), Open.Quests.FindRef(Second).bAccepted);
        auto* Dialogue = PC->DialogueScreen.Get();
        auto* Entries = Dialogue ? Cast<UVerticalBox>(Dialogue->GetWidgetFromName(TEXT("Entries"))) : nullptr;
        auto* NextEntry = Entries && Entries->GetChildrenCount() == 1
            ? Cast<UICDialogueEntryWidget>(Entries->GetChildAt(0)) : nullptr;
        const FName NextLine(TEXT("IC.Dialogue.Next"));
        int32 IntermediatePages = 0;
        while (NextEntry && NextEntry->GetEntryID() == NextLine && IntermediatePages < 20)
        {
            NextEntry->ActivateEntry();
            ++IntermediatePages;
            const auto DuringReunion = PC->GetWorldState()->ExportState();
            Test->TestFalse(TEXT("An intermediate reunion line does not complete the objective"),
                DuringReunion.Quests.FindRef(First).bCompleted);
            NextEntry = Entries->GetChildrenCount() == 1 ? Cast<UICDialogueEntryWidget>(Entries->GetChildAt(0)) : nullptr;
        }
        Test->TestTrue(TEXT("The reunion contains multiple lines"), IntermediatePages > 0);
        if (!Test->TestNotNull(TEXT("The final reunion line has one advance button"), NextEntry)) return true;
        Test->TestEqual(TEXT("The final line advances to options"), NextEntry->GetEntryID(), FName(TEXT("IC.Dialogue.Options")));
        NextEntry->ActivateEntry();
        const auto Advanced = PC->GetWorldState()->ExportState();
        Test->TestTrue(TEXT("Finishing the reunion completes the first quest"), Advanced.Quests.FindRef(First).bCompleted);
        Test->TestTrue(TEXT("Completing the first quest auto-accepts the second"), Advanced.Quests.FindRef(Second).bAccepted);
        bFinishedFirstDialogue = true;
        StageAt = Now;
        return false;
    }
    bool CheckDialogueOptions(UWorld* World, AICPlayerController* PC, AICPlayerCharacter* Player, double Now)
    {
        if (Now - StageAt < .4) return false;
        auto* Dialogue = PC->DialogueScreen.Get();
        auto* Entries = Dialogue ? Cast<UVerticalBox>(Dialogue->GetWidgetFromName(TEXT("Entries"))) : nullptr;
        if (!Test->TestNotNull(TEXT("Dialogue actions are on screen"), Entries)) return true;
        const int32 Count = Entries->GetChildrenCount();
        auto* Gift = Cast<UICDialogueEntryWidget>(Entries->GetChildAt(Count - 2));
        auto* Close = Cast<UICDialogueEntryWidget>(Entries->GetChildAt(Count - 1));
        if (!Test->TestNotNull(TEXT("The gift action is visible"), Gift) || !Test->TestNotNull(TEXT("The close action is visible"), Close)) return true;
        Test->TestEqual(TEXT("Gift is directly before close"), Gift->GetEntryID(), FName(TEXT("IC.Dialogue.Gift")));
        Test->TestEqual(TEXT("Close is last"), Close->GetEntryID(), FName(TEXT("IC.Dialogue.Close")));
        if (!bOpenedOrdinaryDialogue)
        {
            Test->TestTrue(TEXT("Capture options after the last quest line"), CaptureGameWindow(World, TEXT("02_Quest_Dialogue_Options.png")));
            Close->ActivateEntry();
            Test->TestTrue(TEXT("Close returns to gameplay"), PC->Menu.IsEmpty());
            AICNPCBase* Resident = nullptr;
            for (TActorIterator<AICNPCBase> It(World); It; ++It)
                if (It->GetCharacterID() == TEXT("NPC_R01_002")) { Resident = *It; break; }
            if (!Test->TestNotNull(TEXT("A resident without an actionable quest is available"), Resident)) return true;
            const FVector Position = Resident->GetActorLocation() + FVector(150, 0, 0);
            Player->SetActorLocation(Position, false, nullptr, ETeleportType::TeleportPhysics);
            PC->SetControlRotation((Resident->GetActorLocation() - Position).Rotation());
            FScriptDelegate OpenDialogue;
            OpenDialogue.BindUFunction(PC, TEXT("HandleNPCInteractionStarted"));
            Resident->OnInteractionStarted.AddUnique(OpenDialogue);
            const bool bInteracted = Resident->TryInteract(PC);
            Resident->OnInteractionStarted.Remove(OpenDialogue);
            if (!Test->TestTrue(TEXT("Open a regular NPC conversation"), bInteracted)) return true;
            bOpenedOrdinaryDialogue = true;
            StageAt = Now;
            return false;
        }
        Test->TestEqual(TEXT("The ordinary conversation shows exactly two actions without a continue step"), Count, 2);
        Test->TestTrue(TEXT("Capture the ordinary conversation immediately"), CaptureGameWindow(World, TEXT("03_Ordinary_Dialogue.png")));
        Gift->ActivateEntry();
        TArray<UUserWidget*> Pickers;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Pickers, UICNPCGiftWidget::StaticClass(), false);
        for (auto* Picker : Pickers)
        {
            auto* Back = Picker->GetParent() ? Cast<UButton>(Picker->GetWidgetFromName(TEXT("BTN_GiftBack"))) : nullptr;
            if (!Back) continue;
            Back->OnClicked.Broadcast();
            Test->TestEqual(TEXT("Closing the gift picker returns to the two actions"), Entries->GetChildrenCount(), 2);
            return true;
        }
        Test->AddError(TEXT("The gift action did not open the gift picker"));
        return true;
    }
    bool CheckHungerBubble(UWorld* World, AICPlayerController* PC, AICPlayerCharacter* Player, double Now)
    {
        if (HungerStartedAt < 0.0)
        {
            if (Now - StageAt < 2.0 || !PC->Screen || !PC->Menu.IsEmpty() || PC->IsPaused()) return false;
            Test->TestTrue(TEXT("Capture uses the actual R01 open world"), World->GetMapName().EndsWith(TEXT("L_NewOpenWorld_WP")));
            auto* Ability = Player->GetICAbilitySystem();
            const FVector Ground = Player->GetActorLocation() - FVector(0, 0, Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            const FTransform PlantPosition(Ground + Player->GetActorForwardVector()*150 + Player->GetActorRightVector()*60);
            auto* Plant = World->SpawnActorDeferred<AICLifeActor>(AICLifeActor::StaticClass(), PlantPosition, nullptr, nullptr,
                ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
            if (!Test->TestNotNull(TEXT("Wild levee wheat supplies a real interaction"), Plant)) return Finish();
            Plant->LifeType = EICDefinitionType::Resource;
            Plant->DefinitionID = TEXT("RES_NEW_R01_CROP_01");
            Plant->PointID = TEXT("IC_HUNGER_PREVIEW_WHEAT");
            Plant->FinishSpawning(PlantPosition);
            Ability->ChangeResource(TEXT("SP"), -Ability->Capture().SP);
            Test->TestEqual(TEXT("The live player runs out of SP"), Ability->Capture().SP, 0.f);
            Test->TestFalse(TEXT("Gathering is rejected with insufficient SP"), Plant->TryInteract(PC));
            HungerStartLocation = Player->GetActorLocation();
            HungerStartedAt = FPlatformTime::Seconds();
            return false;
        }

        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICHungerBubble::StaticClass(), false);
        UUserWidget* Bubble = nullptr;
        for (auto* Widget : Widgets)
            if (Widget->GetOwningPlayer() == PC && Widget->IsInViewport() && Widget->IsVisible()) Bubble = Widget;

        const double SinceStart = Now - HungerStartedAt;
        if (SinceStart < 2.06)
        {
            if (SinceStart >= .28 && SinceStart < 1.55)
                Player->AddMovementInput(-FRotationMatrix(PC->GetControlRotation()).GetUnitAxis(EAxis::Y), .46f);
            if (Bubble && (HungerFrames.IsEmpty() || SinceStart - HungerFrames.Last().At >= .08))
            {
                FGameFrame Frame;
                Frame.At = SinceStart;
                Frame.Angle = Bubble->GetRenderTransformAngle();
                const FName HeadBone(TEXT("J_Bip_C_Head"));
                FVector2D HeadPosition;
                if (Player->GetMesh()->DoesSocketExist(HeadBone) && UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
                    PC, Player->GetMesh()->GetSocketLocation(HeadBone), HeadPosition, true) && ReadGameWindow(World, Frame))
                {
                    const FGeometry PlayerLayer = UWidgetLayoutLibrary::GetPlayerScreenWidgetGeometry(PC);
                    const FGeometry& BubbleGeometry = Bubble->GetCachedGeometry();
                    const FVector2D BubbleBottom = PlayerLayer.AbsoluteToLocal(BubbleGeometry.LocalToAbsolute(
                        FVector2D(BubbleGeometry.GetLocalSize().X * .5, BubbleGeometry.GetLocalSize().Y)));
                    const FVector2D Offset = BubbleBottom - HeadPosition;
                    if (Offset.X > 9.0 && Offset.X < 40.0 && Offset.Y < -3.0 && Offset.Y > -85.0 &&
                        BubbleGeometry.GetLocalSize().Equals(FVector2D(99.0, 79.5), 1.0))
                    {
                        HungerFrames.Add(MoveTemp(Frame));
                        if (FVector::Dist2D(HungerStartLocation, Player->GetActorLocation()) > 40.0 && Player->GetVelocity().Size2D() > 40.0)
                            ++HungerMovingFrames;
                    }
                }
            }
            return false;
        }
        Test->TestNull(TEXT("The HUD icon disappears after two seconds"), Bubble);
        Test->TestTrue(TEXT("The 1.5x HUD icon sits above and right of the player's head"), HungerFrames.Num() >= 7);
        Test->TestTrue(TEXT("The icon follows the player while they move"), HungerMovingFrames >= 3);
        if (HungerFrames.IsEmpty()) return Finish();
        Test->TestTrue(TEXT("The icon swings in both directions"),
            HungerFrames.ContainsByPredicate([](const FGameFrame& Frame) { return Frame.Angle < -10.f; }) &&
            HungerFrames.ContainsByPredicate([](const FGameFrame& Frame) { return Frame.Angle > 10.f; }));
        Test->TestTrue(TEXT("The icon stays within the requested 15 degrees"),
            !HungerFrames.ContainsByPredicate([](const FGameFrame& Frame) { return FMath::Abs(Frame.Angle) > 15.01f; }));

        const FGameFrame* Still = &HungerFrames[0];
        FString Timing;
        IFileManager::Get().MakeDirectory(*(Output/TEXT("Frames")), true);
        for (int32 i = 0; i < HungerFrames.Num(); ++i)
        {
            const auto& Frame = HungerFrames[i];
            Timing += FString::Printf(TEXT("%.4f,%.3f\n"), Frame.At, Frame.Angle);
            Test->TestTrue(TEXT("Save a frame from the real gameplay window"), WriteGameFrame(Frame, FString::Printf(TEXT("Frames/Frame%03d.png"), i)));
            if (FMath::Abs(Frame.Angle - 7.f) < FMath::Abs(Still->Angle - 7.f)) Still = &Frame;
        }
        Test->TestTrue(TEXT("Save captured frame timing"), FFileHelper::SaveStringToFile(Timing, *(Output/TEXT("Frames/Timing.csv"))));
        Test->TestTrue(TEXT("Save actual gameplay screenshot"), WriteGameFrame(*Still, TEXT("배고픔_말풍선_게임화면.png")));
        return Finish();
    }

    bool CapturePerformance(UWorld& World, AICPlayerController& PC, AICPlayerCharacter& Player,
        double Now, UWorldPartitionSubsystem* Partition)
    {
#if CSV_PROFILER
        constexpr int32 CaptureFrames = 600;
        constexpr int32 Captures = 2;
        if (!PerformanceCaptureStart)
        {
            if (Now - StageAt < 8. || !Partition || !Partition->IsAllStreamingCompleted()) return false;
            PC.GetSaves()->SetAutoSaveSuspended(true);
            for (const TCHAR* Command : {TEXT("r.VSync 0"), TEXT("r.VSyncEditor 0"), TEXT("t.MaxFPS 0"),
                TEXT("r.DynamicRes.OperationMode 0"), TEXT("r.Editor.Viewport.OverridePIEScreenPercentage 0"),
                TEXT("r.SecondaryScreenPercentage.GameViewport 100"), TEXT("r.ScreenPercentage 100"), TEXT("r.AntiAliasingMethod 4")})
                PC.ConsoleCommand(Command);
            int32 NPCs = 0, Monsters = 0, Life = 0;
            for (TActorIterator<AICNPCBase> It(&World); It; ++It) ++NPCs;
            for (TActorIterator<AICEnemyBase> It(&World); It; ++It) ++Monsters;
            for (TActorIterator<AICLifeActor> It(&World); It; ++It) ++Life;
            const FVector Position = Player.GetActorLocation();
            const FString Setup = FString::Printf(TEXT("loaded_levels,npcs,monsters,life_actors,x,y,z,game_minute\n%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f\n"),
                World.GetLevels().Num(), NPCs, Monsters, Life, Position.X, Position.Y, Position.Z, PC.GetTime()->GetClock().GameMinute);
            FFileHelper::SaveStringToFile(Setup, *(Output / TEXT("PerformanceSetup.csv")));
            PerformancePosition = Position;
            PerformanceCaptureStart = GFrameCounter;
            FCsvProfiler::Get()->BeginCapture(CaptureFrames, Output, TEXT("Performance_00.csv"));
            return false;
        }
        if (GFrameCounter - PerformanceCaptureStart < CaptureFrames + 5 || FCsvProfiler::IsCapturing()) return false;
        Test->TestTrue(TEXT("Performance capture stays at the same camera and position"),
            Player.GetActorLocation().Equals(PerformancePosition, 35.));
        if (++PerformanceTrial == Captures)
        {
            CaptureGameWindow(&World, TEXT("02_PerformanceR01.png"));
            return Finish();
        }
        PerformanceCaptureStart = GFrameCounter;
        FCsvProfiler::Get()->BeginCapture(CaptureFrames, Output, TEXT("Performance_01.csv"));
        return false;
#else
        Test->AddError(TEXT("Performance capture requires CSV profiling"));
        return Finish();
#endif
    }

    bool CaptureWalkPerformance(UWorld& World, AICPlayerController& PC, AICPlayerCharacter& Player,
        double Now, UWorldPartitionSubsystem* Partition)
    {
#if CSV_PROFILER
        constexpr int32 CaptureFrames = 1800;
        auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC.GetLocalPlayer());
        if (!Test->TestTrue(TEXT("The live player has the gameplay movement input"), Input && PC.MoveAction)) return Finish();
        const FVector Position = Player.GetActorLocation();
        if (!PerformanceCaptureStart)
        {
            if (Now - StageAt < 5. || !Partition || !Partition->IsAllStreamingCompleted()) return false;
            PC.GetSaves()->SetAutoSaveSuspended(true);
            for (const TCHAR* Command : {TEXT("r.VSync 0"), TEXT("t.MaxFPS 60"), TEXT("r.DynamicRes.OperationMode 0"),
                TEXT("r.Editor.Viewport.OverridePIEScreenPercentage 0"), TEXT("r.ScreenPercentage 100"),
                TEXT("r.SecondaryScreenPercentage.GameViewport 100"), TEXT("r.AntiAliasingMethod 4")})
                PC.ConsoleCommand(Command);

            // 마을 길을 따라갈 좌표만 내비게이션에서 얻습니다. 이동은 실제 플레이어 입력으로 처리합니다.
            FVector From = Position;
            for (const FVector& Goal : {FVector(-49820., 620390., -5400.), FVector(-53620., 616710., -6270.),
                FVector(-55550., 609150., -5710.)})
            {
                FNavLocation Projected;
                const auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
                if (!Nav || !Nav->ProjectPointToNavigation(Goal, Projected, FVector(450, 450, 550))) continue;
                const auto* Path = UNavigationSystemV1::FindPathToLocationSynchronously(&World, From, Projected.Location, &Player);
                if (!Path || !Path->IsValid() || Path->IsPartial() || Path->PathPoints.Num() < 2) continue;
                WalkWaypoints.Append(Path->PathPoints.GetData() + 1, Path->PathPoints.Num() - 1);
                From = Projected.Location;
            }
            if (!Test->TestTrue(TEXT("A connected route leads from the R01 spawn toward the village"), !WalkWaypoints.IsEmpty())) return Finish();
            // 화면 읽기는 렌더 스레드 대기를 유발하므로 별도 사진 실행에서만 수행합니다.
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWalkPhotoOnly")))
            {
                FGameFrame Image;
                Test->TestTrue(TEXT("Capture a dedicated start photo"),
                    ReadGameWindow(&World, Image) && WriteGameFrame(Image, TEXT("02_WalkStart.png")));
                return Finish();
            }
            PerformancePosition = Position;
            WalkLastPosition = Position;
            PerformanceCaptureStart = GFrameCounter;
            UE_LOG(LogTemp, Display, TEXT("IC R01 walk capture start: %s, %d route points"), *Position.ToString(), WalkWaypoints.Num());
            FCsvProfiler::Get()->BeginCapture(CaptureFrames, Output, TEXT("Walk.csv"));
            return false;
        }

        const int32 Frame = static_cast<int32>(GFrameCounter - PerformanceCaptureStart);
        // 사용자의 실제 세이브와 분리한 R01 자동화에서만 실행합니다.
        // 같은 지점에서 상태 저장 준비와 변경 없는 거래, 최초 타격 연출의 호출 비용을 비교합니다.
        if (FParse::Param(FCommandLine::Get(),TEXT("ICLiveCostProbe")))
        {
            if (Frame==100 && FParse::Param(FCommandLine::Get(),TEXT("ICPreloadPartyProbe")))
            {
                FICDefinitionResult Lookup;
                const auto* Row = PC.GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICSkillRow>(TEXT("SKL_NPC_R01_007"), Lookup);
                if (Test->TestNotNull(TEXT("Recorded companion skill exists"), Row))
                {
                    const double WarmAt = FPlatformTime::Seconds();
                    UICCombatAssetCache::PrepareSkill(&World, *Row);
                    UE_LOG(LogTemp, Display, TEXT("LiveCost Warmup Frame=%d RequestMs=%.3f"),Frame,(FPlatformTime::Seconds()-WarmAt)*1000.);
                }
            }
            if (Frame >= 450 && Frame <= 1250 && Frame % 200 == 50)
            {
                auto* State = PC.GetWorldState();
                const double ProbeStart = FPlatformTime::Seconds();
                const bool Flushed = State && State->FlushParticipants();
                const double Middle = FPlatformTime::Seconds();
                const bool Committed = Flushed && State->CommitGameplayTransaction(State->GetStateView(), FGuid::NewGuid());
                const double End = FPlatformTime::Seconds();
                Test->TestTrue(TEXT("Live cost transaction succeeded"), Committed);
                UE_LOG(LogTemp, Display, TEXT("LiveCost Frame=%d Flush=%.3f Commit=%.3f"), Frame, (Middle-ProbeStart)*1000., (End-Middle)*1000.);
            }
            if (FirstEffectRequest>0 && ProbeEffects.Num()==3 && !ProbeEffects.ContainsByPredicate([](const auto& Asset){return !Asset.IsValid() || !Asset->IsReadyToRun();}))
            {
                UE_LOG(LogTemp, Display, TEXT("LiveCost Ready Frame=%d ElapsedMs=%.3f"),Frame,(FPlatformTime::Seconds()-FirstEffectRequest)*1000.);
                FirstEffectRequest=0.;
            }
            if (Frame == 700 || Frame == 1000 || Frame == 1300)
            {
                const double ProbeStart = FPlatformTime::Seconds();
                if (Frame==700) FirstEffectRequest=ProbeStart;
                int32 Loaded = 0;
                for (const TCHAR* Name : {TEXT("NS_S10_e0d37740_Impact"), TEXT("NS_S10_ce000e97_Finish"), TEXT("NS_S10_802e46a1_Accent")})
                {
                    FICNiagaraEffect Effect;
                    Effect.bUseComponentScale = true;
                    Effect.System = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(FString::Printf(TEXT("/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S10/SampleVFX/%s.%s"), Name, Name)));
                    if (Frame==700) ProbeEffects.Add(Effect.System);
                    if (Effect.System.IsValid()) ++Loaded;
                    if (Frame != 1300) ICCombatVFX::Spawn(&World, Player.GetActorTransform(), Effect);
                }
                UE_LOG(LogTemp, Display, TEXT("LiveCost Frame=%d S10=%.3f AlreadyLoaded=%d"), Frame, (FPlatformTime::Seconds()-ProbeStart)*1000., Loaded);
                if (Frame == 1000) Test->TestEqual(TEXT("S10 effects loaded after first request"), Loaded, 3);
            }
        }
        const double Step = FVector::Dist2D(Position, WalkLastPosition);
        WalkDistance += Step;
        WalkLargestStep = FMath::Max(WalkLargestStep, Step);
        WalkLastPosition = Position;
        CSV_CUSTOM_STAT_GLOBAL(ICWalkFrame, Frame, ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(ICWalkSpeed, Player.GetVelocity().Size2D(), ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(ICWalkDistance, WalkDistance, ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(ICWalkLevels, World.GetLevels().Num(), ECsvCustomStatOp::Set);

        if (Frame >= CaptureFrames)
        {
            if (FCsvProfiler::IsCapturing()) return false;
            Test->TestTrue(TEXT("The pawn walked at least 20 metres through character movement"), WalkDistance >= 2000.);
            Test->TestTrue(TEXT("The pawn reached the village side of the walking route"), FVector::Dist2D(PerformancePosition, Position) > 1500.);
            UE_LOG(LogTemp, Display, TEXT("IC R01 walk capture end: %s, distance %.1fm, largest step %.1fcm, route points %d/%d"),
                *Position.ToString(), WalkDistance / 100., WalkLargestStep, WalkWaypoint, WalkWaypoints.Num());
            CaptureGameWindow(&World, TEXT("03_WalkEnd.png"));
            return Finish();
        }

        while (WalkWaypoints.IsValidIndex(WalkWaypoint) && FVector::DistSquared2D(Position, WalkWaypoints[WalkWaypoint]) < FMath::Square(65.))
            ++WalkWaypoint;
        if (Frame < 30 || Frame >= CaptureFrames - 20 || !WalkWaypoints.IsValidIndex(WalkWaypoint)) return false;
        const FVector Direction = (WalkWaypoints[WalkWaypoint] - Position).GetSafeNormal2D();
        const FRotator Facing(-12., Direction.Rotation().Yaw, 0.);
        const FRotator Camera = FMath::RInterpTo(PC.GetControlRotation(), Facing, World.GetDeltaSeconds(), 7.f);
        PC.SetControlRotation(Camera);
        const FRotationMatrix CameraAxes(FRotator(0., Camera.Yaw, 0.));
        const FVector2D Movement(FVector::DotProduct(Direction, CameraAxes.GetUnitAxis(EAxis::Y)),
            FVector::DotProduct(Direction, CameraAxes.GetUnitAxis(EAxis::X)));
        Input->InjectInputForAction(PC.MoveAction, FInputActionValue(Movement), {}, {});
        return false;
#else
        Test->AddError(TEXT("Walking capture requires CSV profiling"));
        return Finish();
#endif
    }

    bool CapturePerformanceRoute(UWorld& World, AICPlayerController& PC, AICPlayerCharacter& Player,
        double Now, UWorldPartitionSubsystem* Partition)
    {
#if CSV_PROFILER
        // 측정용 좌표를 따로 관리하면 워프 수정 뒤 지면 검사가 엉뚱한 높이에서 실행됩니다.
        static const FName ArrivalIDs[] = { TEXT("ANC_WRP_OW_ARRIVAL_01_HOME"), TEXT("ANC_WRP_OW_ARRIVAL_02_INN"),
            TEXT("ANC_WRP_OW_ARRIVAL_03_BRIDGE"), TEXT("ANC_WRP_OW_ARRIVAL_04_RUINS") };
        const bool bWaitForArrival = FParse::Param(FCommandLine::Get(), TEXT("ICWPWaitForArrival"));
        const int32 RouteFrames = bWaitForArrival ? 1350 : 700;
        const int32 StartVisit = bWaitForArrival ? 80 : 40;
        const int32 VisitSpacing = bWaitForArrival ? 322 : 160;
        const int32 PreparationLead = bWaitForArrival ? 72 : 36;
        const bool bPrepare = FParse::Param(FCommandLine::Get(), TEXT("ICWPPrepareRoute"));
        const bool bFullArrivalRange = FParse::Param(FCommandLine::Get(), TEXT("ICWPFullArrivalRange"));
        if (!PerformanceCaptureStart)
        {
            if (Now - StageAt < 8. || !Partition || !Partition->IsAllStreamingCompleted()) return false;
            PC.GetSaves()->SetAutoSaveSuspended(true);
            for (const TCHAR* Command : {TEXT("r.VSync 0"), TEXT("r.VSyncEditor 0"), TEXT("t.MaxFPS 0"),
                TEXT("r.DynamicRes.OperationMode 0"), TEXT("r.Editor.Viewport.OverridePIEScreenPercentage 0"),
                TEXT("r.SecondaryScreenPercentage.GameViewport 100"), TEXT("r.ScreenPercentage 100"), TEXT("r.AntiAliasingMethod 4")})
                PC.ConsoleCommand(Command);
            const auto* ReuseLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("LevelStreaming.ShouldReuseUnloadedButStillAroundLevels"));
            if (ReuseLevels)
                UE_LOG(LogTemp, Display, TEXT("IC route unloaded level reuse: %d"), ReuseLevels->GetInt());
            if (FParse::Param(FCommandLine::Get(), TEXT("ICWPRouteNoReuse")))
                Test->TestTrue(TEXT("The read-only level reuse option was set at startup"), ReuseLevels && ReuseLevels->GetInt() == 0);
            PerformanceCaptureStart = GFrameCounter;
            auto* Definitions = PC.GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
            for (FName ID : ArrivalIDs)
            {
                FICDefinitionResult Lookup;
                const auto* Anchor = Definitions ? Definitions->Find<FICAnchorRow>(ID, Lookup) : nullptr;
                if (!Test->TestNotNull(*ID.ToString(), Anchor)) return Finish();
                RouteSites.Add(Anchor->WorldTransform.GetLocation());
            }
            RouteStatus = TEXT("site,visit_frame,prepared,levels,streaming_ready,ground,nav,rss_mib,prepare_frames,prepare_seconds\n");
            FCsvProfiler::Get()->BeginCapture(RouteFrames, Output, TEXT("Route.csv"));
            return false;
        }
        const int32 Frame = static_cast<int32>(GFrameCounter - PerformanceCaptureStart);
        CSV_CUSTOM_STAT_GLOBAL(ICPerformanceRouteFrame, Frame, ECsvCustomStatOp::Set);
        if (Frame >= RouteFrames + 5 && !FCsvProfiler::IsCapturing())
        {
            RouteDestination.Reset();
            FFileHelper::SaveStringToFile(RouteStatus, *(Output / TEXT("RouteChecks.csv")));
            Test->TestEqual(TEXT("All route destinations visited"), PerformanceTrial, int32(UE_ARRAY_COUNT(ArrivalIDs)));
            CaptureGameWindow(&World, TEXT("02_RouteRuins.png"));
            return Finish();
        }
        if (PerformanceTrial >= UE_ARRAY_COUNT(ArrivalIDs)) return false;
        const int32 TargetFrame = StartVisit + PerformanceTrial * VisitSpacing;
        const FVector Site = RouteSites[PerformanceTrial];
        if (bPrepare && !RouteDestination && Frame >= TargetFrame - PreparationLead && !RouteVisitFrame)
        {
            RouteDestination = MakeShared<FICDestinationStreaming>(&World, Site, false, TEXT("IC_RouteTest"),
                EStreamingSourcePriority::Highest, 16000.f);
            RoutePrepareFrame = Frame;
            RoutePrepareAt = Now;
            if (bFullArrivalRange) RouteDestination->ActivateForArrival();
        }
        if (bWaitForArrival && RouteDestination && !RouteVisitFrame && Frame >= TargetFrame + 170 && !RouteDestination->IsReady())
        {
            Test->AddError(TEXT("Destination did not finish preparing before the next route sample"));
            return Finish();
        }
        if (!RouteVisitFrame && Frame >= TargetFrame &&
            (!RouteDestination || RouteDestination->IsReady() || (!bWaitForArrival && Frame >= TargetFrame + 56)))
        {
            bRouteReadyBeforeVisit = RouteDestination && RouteDestination->IsReady();
            RouteVisitFrame = Frame;
            RoutePrepareSeconds = RoutePrepareFrame ? Now - RoutePrepareAt : 0.;
            Test->TestTrue(TEXT("Test pawn arrives at route coordinate"),
                Player.TeleportTo(Site, Player.GetActorRotation(), false, true));
            return false;
        }
        if (!RouteVisitFrame || Frame < RouteVisitFrame + 75) return false;
        FCollisionQueryParams GroundParams(SCENE_QUERY_STAT(ICPerformanceRouteGround), false, &Player);
        FHitResult Hit;
        const bool bGround = World.LineTraceSingleByObjectType(Hit, Site + FVector(0, 0, 200), Site - FVector(0, 0, 400),
            FCollisionObjectQueryParams(ECC_WorldStatic), GroundParams);
        auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
        FNavLocation Projected;
        const bool bNav = Nav && Nav->ProjectPointToNavigation(Site, Projected, FVector(500, 500, 500));
        if (bWaitForArrival)
        {
            Test->TestTrue(*FString::Printf(TEXT("%s has ground"), *ArrivalIDs[PerformanceTrial].ToString()), bGround);
            Test->TestTrue(*FString::Printf(TEXT("%s has navigation"), *ArrivalIDs[PerformanceTrial].ToString()), bNav);
        }
        if (!bGround || !bNav)
        {
            FHitResult Deep;
            FNavLocation Nearby;
            const bool Floor = World.LineTraceSingleByObjectType(Deep, Site+FVector(0,0,2000), Site-FVector(0,0,6000),
                FCollisionObjectQueryParams(ECC_WorldStatic), GroundParams);
            const bool Path = Nav && Nav->ProjectPointToNavigation(Site, Nearby, FVector(1800,1800,4000));
            UE_LOG(LogTemp, Warning, TEXT("RouteDiagnosis Site=%s Player=%s Floor=%d %s On=%s Nav=%d %s"),
                *Site.ToString(), *Player.GetActorLocation().ToString(), Floor, *Deep.ImpactPoint.ToString(),
                *GetNameSafe(Deep.GetActor()), Path, *Nearby.Location.ToString());
        }
        RouteStatus += FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%.2f,%d,%.3f\n"), PerformanceTrial + 1, RouteVisitFrame,
            bRouteReadyBeforeVisit, World.GetLevels().Num(), Partition->IsAllStreamingCompleted(), bGround, bNav,
            FPlatformMemory::GetStats().UsedPhysical / (1024. * 1024.), RoutePrepareFrame ? RouteVisitFrame - RoutePrepareFrame : 0,
            RoutePrepareSeconds);
        RouteDestination.Reset();
        RouteVisitFrame = 0;
        RoutePrepareFrame = 0;
        ++PerformanceTrial;
        return false;
#else
        Test->AddError(TEXT("Route capture requires CSV profiling"));
        return Finish();
#endif
    }

    uint64 PerformanceCaptureStart = 0;
    uint64 ShadowCaptureStart = 0;
    int32 PerformanceTrial = 0;
    FVector PerformancePosition = FVector::ZeroVector;
    TArray<FVector> WalkWaypoints;
    FVector WalkLastPosition = FVector::ZeroVector;
    double WalkDistance = 0., WalkLargestStep = 0.;
    double FirstEffectRequest = 0.;
    TArray<TSoftObjectPtr<UNiagaraSystem>> ProbeEffects;
    int32 WalkWaypoint = 0;
    TSharedPtr<FICDestinationStreaming> RouteDestination;
    FString RouteStatus;
    TArray<FVector> RouteSites;
    int32 RouteVisitFrame = 0;
    int32 RoutePrepareFrame = 0;
    double RoutePrepareAt = 0., RoutePrepareSeconds = 0.;
    bool bRouteReadyBeforeVisit = false;

    void Next(int32 Value){Stage=Value;StageAt=FPlatformTime::Seconds();if(bFirstQuestOnly)return;IFileManager::Get().MakeDirectory(*Output,true);FFileHelper::SaveStringToFile(FString::Printf(TEXT("Stage=%d\nElapsed=%.1f\n"),Stage,StageAt-Started),*(Output/TEXT("Progress.txt")));}
    bool Finish(){RouteDestination.Reset();if(!bFirstQuestOnly){IFileManager::Get().MakeDirectory(*Output,true);FFileHelper::SaveStringToFile(Test->HasAnyErrors()?TEXT("FAILED\n"):TEXT("PASSED\n"),*(Output/TEXT("Result.txt")));}return true;}
    FAutomationTestBase* Test;int32 Stage=0,WarpIndex=0,SavedGold=0;double Started,StageAt=0;FVector Start,SavedPosition;bool bCapturedTitle=false;
    bool bFirstQuestOnly = false;
    bool bStarterRanchOnly = false;
    FName ScoutRewardItem;
    int32 ExpectedScoutRewardCount=0;
    bool bBagOnly = false;
    bool bSessionOnly = false;
    bool bMinimapOnly = false;
    bool bHungerOnly = false;
    bool bHungerFemale = false;
    double HungerStartedAt = -1.0;
    FVector HungerStartLocation = FVector::ZeroVector;
    int32 HungerMovingFrames = 0;
    TArray<FGameFrame> HungerFrames;
    int32 WorkReviewIndex=0;
    double WorkReviewStarted=-1.;
    int32 WorkReviewInitialCount=0;
    int32 WorkReviewRequiredCount=0;
    FName WorkReviewExpected;
    FQuat WorkReviewRotation=FQuat::Identity;
    FString WorkReviewSamples;
    TArray<FGameFrame> WorkReviewFrames;
    TWeakObjectPtr<UClass> WorkReviewToolClass;
    TWeakObjectPtr<AActor> WorkReviewCamera;
    TWeakObjectPtr<AICLifeActor> WorkReviewNode;
    double UnstuckCoverAt = 0.0;
    bool bCapturedUnstuckCover = false;
    bool bOpenedFirstDialogue = false;
    bool bFinishedFirstDialogue = false;
    bool bOpenedOrdinaryDialogue = false;
    bool bMouthMoved = false;
    bool bExpressionMoved = false;
    TWeakObjectPtr<AICNPCBase> FirstSpeaker;
    TWeakObjectPtr<AICEnemyBase> MonsterHUDPreviewEnemy;
    TWeakObjectPtr<AICLifeObjectActor> SleepPreviewBed;
    TWeakObjectPtr<UICSleepChoiceWidget> SleepPreviewPicker;
    TWeakObjectPtr<UICGatherProgressWidget> LifePreviewGauge;
    TWeakObjectPtr<AActor> SleepEntryView;
    FTransform SleepEntryTransform;
    FRotator SleepEntryRotation;
    double SleepEntryMinute = 0.;
};
}
// 타이틀부터 월드 파티션 맵의 플레이까지 실제 게임 흐름으로 검증하는 에디터 자동 테스트입니다.
// 지역 이동과 저장을 검증할 때 실제 플레이어 저장을 대신 테스트용 조건을 사용합니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICWorldPartitionStartupCheck,"IC.WorldPartition.TitleToR01",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICWorldPartitionStartupCheck::RunTest(const FString&)
{
    if(GEditor->PlayWorld){AddError(TEXT("An existing play session must not be interrupted."));return false;}
    if(!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_Title"),false,true))return false;
    const FVector2D WindowSize = FParse::Param(FCommandLine::Get(), TEXT("ICWPVSMReview"))
        ? FVector2D(1707,1067) : FVector2D(1280,720);
    auto Window=SNew(SWindow).ClientSize(WindowSize).UseOSWindowBorder(false).CreateTitleBar(false);
    FSlateApplication::Get().AddWindow(Window);
    FRequestPlaySessionParams Params;Params.CustomPIEWindow=Window;Params.bAllowOnlineSubsystem=false;
    if (FParse::Param(FCommandLine::Get(), TEXT("ICWPMinimapOnly"))||FParse::Param(FCommandLine::Get(), TEXT("ICWPBagOnly"))||
        FParse::Param(FCommandLine::Get(), TEXT("ICWPStoragePreview"))||FParse::Param(FCommandLine::Get(), TEXT("ICWPMonsterHUDPreview"))||
        FParse::Param(FCommandLine::Get(), TEXT("ICWPSleepPreview"))||FParse::Param(FCommandLine::Get(), TEXT("ICWPTravelMenuPreview"))||
        FParse::Param(FCommandLine::Get(), TEXT("ICWPLifeUIPreview"))||FParse::Param(FCommandLine::Get(), TEXT("ICWPWorkGripReview")))
        GEditor->RequestPlaySession(Params);
    else
        ADD_LATENT_AUTOMATION_COMMAND(FStartPIEForAutomationCommand(Params));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<ICWPCheck::FRun>(this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFirstQuestPIECheck, "IC.WorldPartition.FirstQuestDialogue", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICFirstQuestPIECheck::RunTest(const FString&)
{
    if (GEditor->PlayWorld) { AddError(TEXT("An existing play session must not be interrupted.")); return false; }
    if (!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_Title"), false, true)) return false;
    auto Window = SNew(SWindow).ClientSize(FVector2D(1280, 720)).UseOSWindowBorder(false).CreateTitleBar(false);
    FSlateApplication::Get().AddWindow(Window);
    FRequestPlaySessionParams Params;
    Params.CustomPIEWindow = Window;
    Params.bAllowOnlineSubsystem = false;
    GEditor->RequestPlaySession(Params);
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<ICWPCheck::FRun>(this, true));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
