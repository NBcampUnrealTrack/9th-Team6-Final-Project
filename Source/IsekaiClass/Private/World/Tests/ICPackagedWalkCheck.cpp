// 개발용 패키지에서만 실행하는 보행 비교 테스트입니다. 일반 실행, 에디터, 배포 빌드는 건드리지 않습니다.
#if !WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Async/Async.h"
#include "Data/Rows/Combat/ICSkillRows.h"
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
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "World/ICNavigationSurface.h"
#include "Components/StaticMeshComponent.h"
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


namespace ICPackedWalk
{
static FString Output;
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


class FRun final : public IAutomationLatentCommand
{
    FAutomationTestBase* Test;
    double Started=FPlatformTime::Seconds(),StageAt=Started;
    int32 Stage=0;
    int32 ViewFrame=0;
    bool bCapturedTitle=false;
    void Next(int32 Step){Stage=Step;StageAt=FPlatformTime::Seconds();}
    bool Finish(){return true;}
public:
    explicit FRun(FAutomationTestBase* InTest):Test(InTest){}
    bool Update() override
    {
        double Now=FPlatformTime::Seconds();
        if(Now-Started>900){Test->AddError(FString::Printf(TEXT("Timed out at %d"),Stage));return true;}
        UWorld* World=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld():nullptr;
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
                if(!bCapturedTitle){Test->TestTrue(TEXT("Capture actual title window"),CaptureGameWindow(World,TEXT("01_Title.png")));bCapturedTitle=true;return false;}
                Test->TestNull(TEXT("L_Title starts with menu and no pawn"),PC->GetPawn());
                Test->TestTrue(TEXT("Isolate test saves"),PC->GetSaves()->ConfigureServices(PC->GetWorldState(),PC->GetTime(),TEXT("IC_Test_WP_")+FGuid::NewGuid().ToString(EGuidFormats::Digits)));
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
            if(Flow->Phase==EICGameFlowPhase::Playing&&PC->bCreated&&PC->Menu.IsEmpty())
            {
                auto* Avatar = Cast<AICPlayerCharacter>(PC->GetPawn());
                if (!Avatar || !Avatar->GetICAbilitySystem()) return false;
                const auto Stats = Avatar->GetICAbilitySystem()->Capture();
                UE_LOG(LogTemp, Display, TEXT("NewGameHP %.1f/%.1f"), Stats.HP, Stats.MaxHP);
                Test->TestTrue(TEXT("New game starts at full health"), Stats.HP > 0 && Stats.HP == Stats.MaxHP);
                Next(3);
            }
            return false;
        }
        auto* Player=Cast<AICPlayerCharacter>(PC->GetPawn());if(!Player)return false;
        auto* Partition=World->GetSubsystem<UWorldPartitionSubsystem>();

        if(FParse::Param(FCommandLine::Get(),TEXT("ICRouteQA")))
        {
            PC->GetSaves()->SetAutoSaveSuspended(true);
            if(Stage==3 && FParse::Param(FCommandLine::Get(),TEXT("ICBattleQA"))){Next(5);return false;}
            const bool FocusLife = FParse::Param(FCommandLine::Get(), TEXT("ICLifeRouteQA"));
            // 주민이 목적지까지 이동할 시간을 보장하는 별도 회귀 검사. 일반 17지역 순회는 그대로 둔다.
            if (FocusLife && Now>=NextLifeSample)
            {
                NextLifeSample=Now+.2;
                for (TActorIterator<AICNPCBase> It(World);It;++It)
                {
                    const auto* User=It->FindComponentByClass<UICLifeObjectUserComponent>();
                    if (!User || !User->IsUsing() || !User->GetClaimedObject()) continue;
                    const FString ID=User->GetClaimedObject()->GetDebugID().ToString();
                    const FName NPC=User->GetUserID();
                    const bool Match=((NPC==TEXT("NPC_R01_005") || NPC==TEXT("NPC_R01_006")) &&
                        (ID.StartsWith(TEXT("LO_DuoSit_")) || ID.StartsWith(TEXT("LO_Chair_")))) ||
                        ((NPC==TEXT("NPC_R09_201") || NPC==TEXT("NPC_R09_206")) && ID.StartsWith(TEXT("LO_R09_SUNBED_"))) ||
                        (NPC==TEXT("NPC_R12_202") && ID==TEXT("LO_STORY_NPC_R12_202_WORK"));
                    if (Match && !LifeStarted.Contains(NPC))
                    {
                        LifeStarted.Add(NPC);
                        UE_LOG(LogTemp,Display,TEXT("LifeVerified NPC=%s Slot=%s"),*NPC.ToString(),*ID);
                    }
                }
            }
            const FName Region(*FString::Printf(TEXT("R%02d"), FocusLife ? (RegionIndex==1 ? 9 : RegionIndex==2 ? 12 : 1) : RegionIndex%17+1));
            if(Stage==3)
            {
                if(Now-StageAt<(FocusLife && RegionIndex==1 ? 12.0 : 2.0) || !Partition || !Partition->IsAllStreamingCompleted()) return false;
                AICWarpStone* Stone=nullptr;
                for(TActorIterator<AICWarpStone> It(World);It;++It)if(It->AtlasRegionID==Region){Stone=*It;break;}
                if(!Test->TestNotNull(TEXT("Warp metadata"),Stone))return Finish();
                const FName ID=Stone->GetEffectiveWarpID();
                auto State=PC->GetWorldState()->ExportState();
                State.UnlockedWarps.Add(ID);State.DiscoveredRegionIDs.Add(Region);
                if(!PC->GetWorldState()->ApplyWorldProgress(State)){Test->AddError(TEXT("unlock"));return Finish();}
                FString Reason;
                double WarpBeginSeconds=FPlatformTime::Seconds();
                const bool Ok=Player->PartyWarp->WarpParty(ID,0,Reason);
                UE_LOG(LogTemp,Display,TEXT("RouteWarp %s ok=%d request=%.2f %s"),*Region.ToString(),Ok,(FPlatformTime::Seconds()-WarpBeginSeconds)*1000.,*Reason);
                if(!Test->TestTrue(TEXT("warp"),Ok))return Finish();
                Next(4);return false;
            }
            if(Stage==4)
            {
                if(Now-StageAt<(FocusLife ? 21.0 : 2.0) || !Partition->IsAllStreamingCompleted())return false;
                FVector Pos=Player->GetActorLocation();
                FHitResult Hit;
                FCollisionQueryParams Q;Q.AddIgnoredActor(Player);
                bool Ground=World->LineTraceSingleByChannel(Hit,Pos,Pos-FVector(0,0,500),ECC_Visibility,Q);
                FNavLocation Projected;
                auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
                const bool Ready=Nav && Nav->ProjectPointToNavigation(Pos,Projected,FVector(500,500,500));
                UE_LOG(LogTemp,Display,TEXT("RouteNav %s Ready=%d"),*Region.ToString(),Ready);
                // 워프 직후 사망할 경우, 플레이어와 가까웠던 배치 몬스터를 전투 로그와 대조합니다.
                for(TActorIterator<AICEnemyBase> It(World);It;++It)
                {
                    const double Distance=FVector::Distance(Pos,It->GetActorLocation());
                    if(Distance<2000.)
                        UE_LOG(LogTemp,Display,TEXT("RouteEnemy %s %s %s distance=%.1f"),*Region.ToString(),
                            *It->MonsterID.ToString(),*It->PlacementGuid.ToString(EGuidFormats::Digits),Distance);
                }
                int32 Visible=0;
                for(TActorIterator<AExponentialHeightFog> It(World);It;++It)Visible+=It->GetComponent()->IsVisible()?1:0;
                for(TActorIterator<AActor> It(World);It;++It)
                {
                    if(It->GetFName()!=TEXT("StaticMeshActor_7961"))continue;
                    auto* Surface=It->FindComponentByClass<UICNavigationSurface>();
                    auto* Original=It->FindComponentByClass<UStaticMeshComponent>();
                    UE_LOG(LogTemp,Display,TEXT("RouteSurface %s triangles=%d registered=%d navigation=%d originalNav=%d originalCollision=%d"),
                        *Region.ToString(),Surface?Surface->Faces.Num()/3:0,Surface&&Surface->IsRegistered(),Surface&&Surface->IsNavigationRelevant(),
                        Original&&Original->CanEverAffectNavigation(),Original&&Original->IsCollisionEnabled());
                }
                UE_LOG(LogTemp,Display,TEXT("RouteResult %s Ground=%d Fog=%d Alive=%d %s"),*Region.ToString(),Ground,Visible,!PC->IsDead(),*Pos.ToString());
                Test->TestTrue(TEXT("ground, single fog, alive"),Ground&&Visible==1&&!PC->IsDead());
                FScreenshotRequest::RequestScreenshot(Output/(Region.ToString()+TEXT(".png")),false,false);
                if (FocusLife && RegionIndex==3)
                    Test->TestEqual(TEXT("All five residents start using the expected furniture"),LifeStarted.Num(),5);
                if(++RegionIndex<=(FocusLife?3:17))Next(3);else Next(5);
                return false;
            }
            if(Stage==5)
            {
                if(Now-StageAt<2.)return false;
                if (!bLoadout)
                {
                    bLoadout=true;
                    auto* Inv=PC->GetInventory();
                    FName Item(TEXT("EQP_WPN_SWORD_001"));
                    Inv->AddItem(Item,1,false);
                    auto Bag=Inv->GetSnapshot().Bag;
                    int32 Slot=Bag.Slots.IndexOfByPredicate([Item](const auto& S){return S.ItemID==Item;});
                    const bool Equipped=Slot!=INDEX_NONE && Inv->Equip(Slot);
                    UE_LOG(LogTemp,Display,TEXT("RouteLoadout slot=%d equipped=%d"),Slot,Equipped);
                    if(Inv->IsWeaponSheathed())Player->RequestCycleWeapon();
                    Next(5);return false;
                }
                if(Player->IsSwitchingWeapon() && Now-StageAt<5.)return false;
                UE_LOG(LogTemp,Display,TEXT("TestDraw sheathed=%d family=%d"),PC->GetInventory()->IsWeaponSheathed(),int32(PC->GetInventory()->GetEquippedWeaponFamily()));
                AICEnemyBase* Enemy=nullptr;
                double Best=1e12;
                for(TActorIterator<AICEnemyBase> It(World);It;++It)
                {
                    if(!It->HasInitializedEnemy()||It->IsReturning()||!It->GetICAbilitySystem()||It->GetICAbilitySystem()->Capture().HP<=0)continue;
                    double Dist=It->GetDistanceTo(Player);
                    if(Dist<Best){Best=Dist;Enemy=*It;}
                }
                if(!Test->TestNotNull(TEXT("live enemy"),Enemy))return Finish();
                TargetEnemy=Enemy;
                Player->SetActorLocation(Enemy->GetActorLocation()+FVector(-120,0,20),false,nullptr,ETeleportType::TeleportPhysics);
                Player->SetActorRotation(FRotator::ZeroRotator);
                BeforeHP=Enemy->GetICAbilitySystem()->Capture().HP;
                Next(6);return false;
            }
            if(Stage==6)
            {
                if(!TargetEnemy.IsValid()){Test->AddError(TEXT("enemy unavailable"));return Finish();}
                const double HP=TargetEnemy->GetICAbilitySystem()->Capture().HP;
                const FVector Delta=TargetEnemy->GetActorLocation()-Player->GetActorLocation();
                const FRotator Facing(0.,Delta.Rotation().Yaw,0.);
                Player->SetActorRotation(Facing);
                PC->SetControlRotation(FRotator(-12.,Facing.Yaw,0.));
                if(Delta.Size2D()>150.)Player->AddMovementInput(Delta.GetSafeNormal2D(),1.);
                if(HP<BeforeHP || Now-StageAt>15. || PC->IsDead())
                {
                    UE_LOG(LogTemp,Display,TEXT("BattleHit before=%.1f after=%.1f"),BeforeHP,HP);
                    Test->TestTrue(TEXT("attack damage"),HP>=0 && HP<BeforeHP && Accepted>0);
                    FScreenshotRequest::RequestScreenshot(Output/TEXT("Battle.png"),false,false);
                    Next(8);return false;
                }
                if(Now>=NextAttack)
                {
                    const auto Result=Player->GetICAbilitySystem()->RequestAction(TEXT("Attack"),NAME_None,TargetEnemy.Get());
                    if(Result.bSuccess) ++Accepted;
                    UE_LOG(LogTemp,Display,TEXT("BattleAttack %s ok=%d hp=%.1f dist=%.1f dz=%.1f range=%.1f %s"),*TargetEnemy->MonsterID.ToString(),Result.bSuccess,HP,Delta.Size(),Delta.Z,Player->GetICAbilitySystem()->GetNormalAttackRangeCm(),*Result.Reason);
                    NextAttack=Now+.45;
                }
                return false;
            }
            return Now-StageAt>1.;
        }
        return CaptureWalkPerformance(*World,*PC,*Player,Now,Partition);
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
            for(TActorIterator<AExponentialHeightFog> It(&World);It;++It)
                UE_LOG(LogTemp,Display,TEXT("AuditFog %s visible=%d density=%.4f"),*It->GetName(),It->GetComponent()->IsVisible(),It->GetComponent()->FogDensity);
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
            // CSV 수집 종료 후에만 검사해서 동기 로딩이 보행 시간에 섞이지 않게 합니다.
            TArray<FString> RuntimeAssets;
            GConfig->GetArray(TEXT("IC.RuntimeAssets"), TEXT("Package"), RuntimeAssets, GGameIni);
            Test->TestFalse(TEXT("Runtime asset list is empty"), RuntimeAssets.IsEmpty());
            for (const FString& Path : RuntimeAssets)
            {
                UPackage* Package = LoadPackage(nullptr, *Path, LOAD_None);
                // 쿠킹된 블루프린트에는 편집용 객체 대신 실행 클래스(_C)가 남습니다.
                const FString ShortName = FPackageName::GetShortName(Path);
                const bool bLoaded = Package && (ShortName.StartsWith(TEXT("BP_"))
                    ? FindObject<UClass>(Package, *(ShortName + TEXT("_C"))) != nullptr
                    : FindObject<UObject>(Package, *ShortName) != nullptr);
                UE_LOG(LogTemp, Display, TEXT("RuntimeAsset %s loaded=%d"), *Path, bLoaded);
                Test->TestTrue(Path, bLoaded);
            }
            if (auto* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.InstanceCulling.OcclusionCull")))
                UE_LOG(LogTemp, Display, TEXT("MeasuredInstanceCulling=%d"), CVar->GetInt());
            // 독립 실행 창에서 Slate만 읽으면 HUD 아래가 검게 나옵니다.
            // 측정이 끝난 뒤 3D 뷰포트에서 직접 한 프레임을 저장합니다.
            FScreenshotRequest::RequestScreenshot(Output / TEXT("Viewport.png"), false, false);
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

    int32 Accepted=0;
    double NextAttack=0.;
    bool bLoadout=false;
    int32 RegionIndex=1;
    TSet<FName> LifeStarted;
    double NextLifeSample=0;
    TWeakObjectPtr<AICEnemyBase> TargetEnemy;
    double BeforeHP=0;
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

};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPackedWalk,"IC.Package.Walk",EAutomationTestFlags::ClientContext|EAutomationTestFlags::EngineFilter)
bool FICPackedWalk::RunTest(const FString&)
{
    if(!FParse::Value(FCommandLine::Get(),TEXT("-ICWPStartupOutput="),ICPackedWalk::Output))return false;
    ADD_LATENT_AUTOMATION_COMMAND(ICPackedWalk::FRun(this));
    return true;
}
#endif
