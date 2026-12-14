// 오픈월드 플레이에서 UI·캐릭터 외형·생활 연출이 이어지는지 확인합니다.
// 실제 에셋과 월드의 오브젝트를 읽어 화면에 필요한 표현이 맞는지 검사합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "World/Anchors/ICWorldAnchor.h"
#include "World/Warp/ICPartyWarpComponent.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "UI/Life/ICPlayerHouseWidget.h"
#include "UI/Life/ICLifeWidgets.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "InputKeyEventArgs.h"
#include "AI/ICAIController.h"
#include "Time/ICTimeSubsystem.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "UI/Map/ICMapWidget.h"
#include "UI/Map/ICAtlasMapView.h"
#include "UI/Map/ICMapTextureImage.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "UI/Settings/ICSettingsWidget.h"
#include "UI/Settings/ICUnstuckWidget.h"
#include "Engine/LocalPlayer.h"
#include "Engine/DataTable.h"
#include "AssetCompilingManager.h"
#include "UObject/Package.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "World/Warp/ICWarpStone.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Camera/CameraActor.h"
#include "Data/Rows/Settings/ICCouponRow.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/WidgetComponent.h"
#include "UI/Gameplay/ICCombatFeedbackWidget.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "Data/Rows/World/ICAnchorRow.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SOverlay.h"
#include "Styling/CoreStyle.h"
#include "RenderingThread.h"
#include "RHI.h"
#include "Quest/ICQuestSubsystem.h"
#include "Life/World/ICPlayerHouse.h"
#include "UI/Dialogue/ICNPCVillagePaymentWidget.h"
#include "Character/Animation/ICCharacterAnimationProfile.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/StaticMesh.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "NPC/Character/ICNPCBase.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "SmartObjectSubsystem.h"
#include "SmartObjectComponent.h"
#include "SmartObjectDefinition.h"
#include "Debug/ICBlueprintMaintenanceLibrary.h"
#include "Components/StateTreeAIComponent.h"
#include "NPC/World/ICNPCStorageProductionSubsystem.h"
#include "Save/ICSaveGame.h"
#include "Save/ICSaveSubsystem.h"
#include "Kismet/GameplayStatics.h"

namespace
{
bool CaptureAdventureHUD(UICGameplayWidget* HUD,const TCHAR* Filename)
{
    if(GUsingNullRHI)return true;
    FWidgetRenderer Renderer(true);
    auto Surface=SNew(SBorder).Padding(0).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.035f,.055f,.075f))[HUD->TakeWidget()];
    auto* Target=Renderer.DrawWidget(Surface,FVector2D(1920,1080));if(!Target)return false;
    Renderer.DrawWidget(Target,Surface,FVector2D(1920,1080),.1f);FlushRenderingCommands();
    TArray<FColor> Pixels;FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);
    if(!Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags))return false;
    TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(1920,1080,Pixels,PNG);
    const FString Directory=FPaths::ProjectSavedDir()/TEXT("RequestedHUDWarps/Preview");IFileManager::Get().MakeDirectory(*Directory,true);
    return FFileHelper::SaveArrayToFile(PNG,*(Directory/Filename));
}

struct FOpenWorldUIFixture
{
    UGameInstance* GI=NewObject<UGameInstance>(GEngine);
    UWorld* World=nullptr;
    AICPlayerController* PC=nullptr;
    AICPlayerCharacter* Player=nullptr;
    UICWorldStateSubsystem* State=nullptr;
    UICDefinitionSubsystem* Definitions=nullptr;
    explicit FOpenWorldUIFixture(bool bWithGameMode = false)
    {
        GI->InitializeStandalone();World=GI->GetWorld();
        auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);
        Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);
        if (bWithGameMode) World->SetGameMode(FURL());
        World->InitializeActorsForPlay(FURL(),false);
        PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
        Player=World->SpawnActor<AICPlayerCharacter>();Player->EnableCombat(true,true);PC->Possess(Player);
        State=GI->GetSubsystem<UICWorldStateSubsystem>();Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();
        FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("워프검증");Initial.Gold=2000;Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
        FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;Initial.Characters.Add(P.CharacterId,P);
        State->RestoreState(Initial);Player->InitializeState(P.CharacterId);Player->Inventory->BindWorldState(State);
        PC->bCreated=true;PC->Menu=TEXT("");
    }
    UICGameplayWidget* HUD()
    {
        auto* Class=LoadClass<UICGameplayWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_GameHUD.WBP_GameHUD_C"));
        PC->Screen=Class?CreateWidget<UICGameplayWidget>(PC,Class):nullptr;return PC->Screen;
    }
    ~FOpenWorldUIFixture()
    {
        if(PC->Screen){PC->Screen->ReleaseSlateResources(true);PC->Screen=nullptr;}
        Player->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICHUDVisibilityKeyCheck, "IC.UI.HUD.VisibilityKey",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICHUDVisibilityKeyCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    auto* HUD = F.HUD();
    auto* UI = F.PC->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>();
    if (!TestNotNull(TEXT("Gameplay HUD"), HUD) || !TestNotNull(TEXT("UI manager"), UI)) return false;
    if (!TestNotNull(TEXT("The authored aiming reticle is mounted"), HUD->AimReticle.Get())) return false;
    auto* Aim = HUD->AimReticle.Get();
    TestTrue(TEXT("The aiming reticle uses the crosshair design"), Aim->GetClass()->GetName().StartsWith(TEXT("WBP_IC_Crosshair")));
    if (const auto* Crosshair = Cast<UUserWidget>(Aim))
    {
        const auto* Bars = Cast<UCanvasPanel>(Crosshair->GetRootWidget());
        if (!TestNotNull(TEXT("The reticle has an authored center layout"), Bars)) return false;
        int32 LavenderBars = 0;
        const FLinearColor Lavender = FLinearColor::FromSRGBColor(FColor(241, 221, 255));
        for (const auto* Child : Bars->GetAllChildren())
            if (const auto* Border = Cast<UBorder>(Child); Border && Border->GetBrushColor().Equals(Lavender))
                ++LavenderBars;
        TestEqual(TEXT("All four reticle lines use the pastel color"), LavenderBars, 4);
    }
    if (auto* Slot = Cast<UCanvasPanelSlot>(Aim->Slot))
        TestTrue(TEXT("The reticle is anchored to screen center"),
            Slot->GetAnchors().Minimum.Equals({.5f, .5f}) && Slot->GetAnchors().Maximum.Equals({.5f, .5f}));
    else AddError(TEXT("The reticle is missing its centered HUD canvas slot"));
    F.PC->SetCombatState(true);
    HUD->NativeTick(FGeometry(), 0.f);
    TestEqual(TEXT("Combat shows the center crosshair"), Aim->GetVisibility(), ESlateVisibility::HitTestInvisible);
    F.PC->Menu = TEXT("Pause");
    HUD->NativeTick(FGeometry(), 0.f);
    TestEqual(TEXT("A menu hides the crosshair"), Aim->GetVisibility(), ESlateVisibility::Collapsed);
    F.PC->Menu.Reset();
    F.PC->SetCombatState(false);
    HUD->NativeTick(FGeometry(), 0.f);
    auto Inventory = F.State->GetInventorySnapshot();
    auto& Equipped = Inventory.Equipment[0];
    Equipped.ItemID = TEXT("EQP_WPN_BOW_001");
    Equipped.InstanceID = FGuid::NewGuid();
    Equipped.Count = 1;
    Inventory.bWeaponSheathed = false;
    TestTrue(TEXT("An unsheathed bow can be restored for the test"), F.State->CommitInventoryState(Inventory));
    TestEqual(TEXT("The bow is the active weapon"), F.Player->Inventory->GetEquippedWeaponFamily(), EICWeaponFamily::Bow);
    HUD->NativeTick(FGeometry(), 0.f);
    TestEqual(TEXT("Leaving combat hides the reticle even with an unsheathed bow"), Aim->GetVisibility(), ESlateVisibility::Collapsed);
    UI->SetHUD(HUD);
    auto* Layer = HUD->GetParent();
    if (!TestNotNull(TEXT("HUD is mounted in its layer"), Layer)) return false;
    const auto* Vitals = HUD->GetWidgetFromName(TEXT("HUD_PlayerStatus"));
    if (!TestNotNull(TEXT("The HUD has the player status card"), Vitals)) return false;
    const auto IsStatusHidden = [Vitals, HUD]()
    {
        for (const UWidget* Part=Vitals; Part && Part!=HUD; Part=Part->GetParent())
            if (Part->GetVisibility()==ESlateVisibility::Collapsed || Part->GetRenderOpacity()<=0.f) return true;
        return false;
    };
    auto Key = [&F](EInputEvent Event) {
        return F.PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::Z, Event, 0));
    };
    TestTrue(TEXT("HUD starts visible"), UI->IsHUDVisible());
    TestTrue(TEXT("Z hides HUD"), Key(IE_Pressed));
    TestFalse(TEXT("Player preference becomes hidden"), UI->IsHUDVisible());
    TestTrue(TEXT("Player status is hidden while the boss bar layer remains available"), IsStatusHidden());
    Key(IE_Repeat);
    TestFalse(TEXT("Holding Z does not toggle repeatedly"), UI->IsHUDVisible());
    F.PC->Menu = TEXT("Pause");
    UI->SetMenuContext(F.PC, HUD, true);
    TestTrue(TEXT("Menu remains visible while HUD is hidden"), Layer->GetVisibility() != ESlateVisibility::Collapsed);
    Key(IE_Pressed);
    TestFalse(TEXT("Z does not toggle while a menu is open"), UI->IsHUDVisible());
    F.PC->Menu.Empty();
    UI->SetMenuContext(F.PC, nullptr, false);
    TestTrue(TEXT("Player status stays hidden after closing the menu"), IsStatusHidden());
    TestTrue(TEXT("Z restores HUD"), Key(IE_Pressed));
    TestTrue(TEXT("Player preference becomes visible"), UI->IsHUDVisible());
    TestEqual(TEXT("HUD layer is restored"), Layer->GetVisibility(), ESlateVisibility::SelfHitTestInvisible);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPhotoCameraCheck, "IC.OpenWorld.PhotoCamera",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICPhotoCameraCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F(true);
    if (!TestNotNull(TEXT("Photo fixture has an authoritative game mode"), F.World->GetAuthGameMode())) return false;
    if (!TestNotNull(TEXT("The local photo player has a player state"), F.PC->PlayerState.Get())) return false;
    F.World->BeginPlay();
    F.PC->bCreated = true;
    F.PC->Menu.Empty();
    F.PC->SetViewTarget(F.Player);
    const FVector PlayerPosition = F.Player->GetActorLocation();
    auto Key = [&F](FKey Input, EInputEvent Event = IE_Pressed) {
        F.PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), Input, Event, 0));
    };
    Key(EKeys::L);
    auto* Camera = Cast<ACameraActor>(F.PC->GetViewTarget());
    if (!TestNotNull(TEXT("L switches to the free camera"), Camera)) return false;
    TestTrue(TEXT("Opening photo mode pauses the world"), F.PC->IsPaused());
    const FVector Before = Camera->GetActorLocation();
    const double YawBefore = Camera->GetActorRotation().Yaw;
    Key(EKeys::W);
    Key(EKeys::D);
    Key(EKeys::E);
    FPlatformProcess::Sleep(.025f);
    F.PC->PlayerTick(0.f);
    Key(EKeys::W, IE_Released);
    Key(EKeys::D, IE_Released);
    Key(EKeys::E, IE_Released);
    const FVector Shift = Camera->GetActorLocation() - Before;
    TestTrue(TEXT("W raises the camera and D moves it right"), Shift.Z > 1.f && Shift.SizeSquared2D() > 1.f);
    TestTrue(TEXT("E rotates the camera while the world is paused"), !FMath::IsNearlyEqual(Camera->GetActorRotation().Yaw, YawBefore));
    TestTrue(TEXT("The player stays at the original position"), F.Player->GetActorLocation().Equals(PlayerPosition));
    Key(EKeys::Escape);
    TestTrue(TEXT("Escape resumes play and restores the original camera"), !F.PC->IsPaused() && F.PC->GetViewTarget() == F.Player);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICVillageLoanCheck, "IC.OpenWorld.VillageLoan",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICVillageLoanCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    F.GI->GetSubsystem<UICSaveSubsystem>()->SetAutoSaveSuspended(true);
    auto* Quests = F.GI->GetSubsystem<UICQuestSubsystem>();
    Quests->RefreshAvailableQuests();
    TestEqual(TEXT("New saves start with a ten thousand gold balance"),
        UICQuestSubsystem::GetVillageLoanBalance(F.State->ExportState()), 10000);
    TestFalse(TEXT("House debt does not inject a retired campaign's story gate"),
        UICQuestSubsystem::IsVillageLoanBlockingStory(F.State->ExportState()));
    F.PC->SetGold(11000);
    TestFalse(TEXT("A repayment must contain whole installments"), Quests->PayVillageLoan(*F.PC, 1500));
    TestFalse(TEXT("A repayment cannot exceed the outstanding balance"), Quests->PayVillageLoan(*F.PC, 11000));
    auto* PaymentClass = LoadClass<UICNPCVillagePaymentWidget>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCVillagePayment.WBP_IC_NPCVillagePayment_C"));
    if (!TestNotNull(TEXT("The village payment WBP compiles"), PaymentClass)) return false;
    const auto OpenPayment = [&](bool bLoan, int32 Tier)
    {
        auto* Widget = CreateWidget<UICNPCVillagePaymentWidget>(F.PC, PaymentClass);
        Widget->Configure(bLoan, Tier);
        return Widget;
    };
    const auto Click = [](UUserWidget* Widget, FName Name)
    {
        CastChecked<UButton>(Widget->GetWidgetFromName(Name))->OnClicked.Broadcast();
    };
    auto* Payment = OpenPayment(true, 1);
    Click(Payment, TEXT("PaymentMore"));
    Click(Payment, TEXT("PaymentCancel"));
    Click(Payment, TEXT("PaymentSubmit"));
    TestEqual(TEXT("Cancelling repayment preserves gold"), F.State->ExportState().Gold, 11000);
    Payment = OpenPayment(true, 1);
    Click(Payment, TEXT("PaymentMore"));
    Click(Payment, TEXT("PaymentMore"));
    Click(Payment, TEXT("PaymentMore"));
    Click(Payment, TEXT("PaymentLess"));
    Click(Payment, TEXT("PaymentSubmit"));
    Click(Payment, TEXT("PaymentSubmit"));
    TestEqual(TEXT("Three installments save seven thousand gold in debt"),
        UICQuestSubsystem::GetVillageLoanBalance(F.State->ExportState()), 7000);
    TestEqual(TEXT("Submitting a selected amount charges once"), F.State->ExportState().Gold, 8000);
    for (int32 Index = 0; Index < 7; ++Index)
        if (!TestTrue(TEXT("An installment pays exactly one thousand gold"), Quests->PayVillageLoan(*F.PC))) return false;
    TestEqual(TEXT("The balance is zero after ten installments"),
        UICQuestSubsystem::GetVillageLoanBalance(F.State->ExportState()), 0);
    TestEqual(TEXT("Ten thousand gold was deducted"), F.State->ExportState().Gold, 1000);
    TestFalse(TEXT("An already paid loan cannot charge another installment"), Quests->PayVillageLoan(*F.PC));
    if (!TestNotNull(TEXT("A village house is available"), F.World->SpawnActor<AICPlayerHouse>())) return false;
    const int32 ExpansionGold = AICPlayerHouse::PlotExpansionGold;
    F.PC->SetGold(2 * ExpansionGold);
    Payment = OpenPayment(false, 1);
    Click(Payment, TEXT("PaymentCancel"));
    TestEqual(TEXT("Cancelling expansion leaves the current tier"), F.State->ExportState().PlayerHouse.PlotTier, 1);
    auto* EarlierPayment = OpenPayment(false, 1);
    Payment = OpenPayment(false, 1);
    Click(Payment, TEXT("PaymentSubmit"));
    TestEqual(TEXT("The first confirmation opens the second plot tier"), F.State->ExportState().PlayerHouse.PlotTier, 2);
    Click(EarlierPayment, TEXT("PaymentSubmit"));
    TestEqual(TEXT("An old confirmation cannot buy a different expansion"), F.State->ExportState().Gold, ExpansionGold);
    Payment = OpenPayment(false, 2);
    Click(Payment, TEXT("PaymentSubmit"));
    TestEqual(TEXT("The second confirmation opens the final plot tier"), F.State->ExportState().PlayerHouse.PlotTier, 3);
    TestEqual(TEXT("Each requested expansion uses the configured price"), F.State->ExportState().Gold, 0);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCouponExpiryCheck, "IC.UI.CouponExpiry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICCouponExpiryCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    auto* Type = LoadClass<UICSettingsWidget>(nullptr, TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_Settings.WBP_IC_Settings_C"));
    auto* Widget = Type ? CreateWidget<UICSettingsWidget>(F.PC, Type) : nullptr;
    auto* Field = Widget ? Cast<UEditableTextBox>(Widget->GetWidgetFromName(TEXT("Edit_Coupon"))) : nullptr;
    auto* Button = Widget ? Cast<UButton>(Widget->GetWidgetFromName(TEXT("BTN_Coupon"))) : nullptr;
    auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/Settings/DT_IC_Coupon.DT_IC_Coupon"));
    auto* Row = Table ? Table->FindRow<FICCouponRow>(TEXT("Welcome"), TEXT("Coupon expiry test"), false) : nullptr;
    if (!TestNotNull(TEXT("Coupon input is available"), Field) || !TestNotNull(TEXT("Coupon button is available"), Button)
        || !TestNotNull(TEXT("Coupon data is available"), Row)) return false;
    const int32 InitialGold = F.State->ExportState().Gold;
    TGuardValue<FString> RestoredExpiration(Row->ExpiresAtUtc, TEXT("2000-01-01T00:00:00Z"));
    Field->SetText(FText::FromString(Row->Code));
    Button->OnClicked.Broadcast();
    auto AfterExpired = F.State->ExportState();
    TestEqual(TEXT("An expired coupon does not pay gold"), AfterExpired.Gold, InitialGold);
    TestFalse(TEXT("An expired coupon is not marked redeemed"), AfterExpired.ProgressionStages.Contains(TEXT("Coupon.Welcome")));
    Row->ExpiresAtUtc = TEXT("2099-12-01T00:00:00Z");
    Button->OnClicked.Broadcast();
    auto AfterActive = F.State->ExportState();
    TestTrue(TEXT("A future-dated coupon pays the configured reward once"),
        AfterActive.Gold == InitialGold + Row->Gold && AfterActive.ProgressionStages.Contains(TEXT("Coupon.Welcome")));
    Field->SetText(FText::FromString(Row->Code));
    Button->OnClicked.Broadcast();
    TestEqual(TEXT("An active coupon cannot be claimed twice"), F.State->ExportState().Gold, AfterActive.Gold);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICSharedTavernSeatCheck, "IC.OpenWorld.SharedTavernSeat",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICSharedTavernSeatCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    F.World->BeginPlay();
    F.PC->bCreated = true;
    F.PC->Menu.Empty();
    auto* ChairClass = LoadClass<AICLifeObjectActor>(nullptr, TEXT(
        "/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_Chair.BP_IC_LO_Chair_C"));
    if (!TestNotNull(TEXT("The existing chair Blueprint loads"), ChairClass)) return false;

    const FTransform Placement(FVector(1000, 0, 0));
    auto* Chair = F.World->SpawnActorDeferred<AICLifeObjectActor>(ChairClass, Placement,
        nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!TestNotNull(TEXT("The chair spawns"), Chair)) return false;
    Chair->ObjectID = TEXT("TEST_SHARED_TAVERN_CHAIR");
    Chair->bPlayerCanSit = true;
    Chair->SeatMontages = {
        LoadObject<UAnimMontage>(nullptr, TEXT("/Game/IsekaiClass/Animation/Player/MainMale/LifeAnim/AM_Life_Sit_M.AM_Life_Sit_M")),
        LoadObject<UAnimMontage>(nullptr, TEXT("/Game/IsekaiClass/Animation/Player/MainFemale/LifeAnim/AM_Life_Sit_F.AM_Life_Sit_F"))
    };
    Chair->FinishSpawning(Placement);
    if (auto* SmartObjects = USmartObjectSubsystem::GetCurrent(F.World))
        SmartObjects->DebugInitializeRuntime();
    if (!Chair->HasActorBegunPlay()) Chair->DispatchBeginPlay();
    if (!TestTrue(TEXT("The chair registers a live Smart Object slot"), Chair->IsSmartObjectReady())) return false;

    auto* ResidentClass = LoadClass<AICNPCBase>(nullptr, TEXT("/Game/IsekaiClass/NPC/Blueprints/BP_ICNPCBase.BP_ICNPCBase_C"));
    if (!TestNotNull(TEXT("Load the resident class used by L_NewOpenWorld"), ResidentClass)) return false;
    auto* NPC = F.World->SpawnActor<AICNPCBase>(ResidentClass, FVector(1200, 0, 95), FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("A resident actor initializes"), NPC)) return false;
    F.Player->ApplyPreset(0);
    if (!TestTrue(TEXT("Load a resident definition for the normal conversation entry point"), NPC->InitializeNPC(TEXT("NPC_R01_004")))) return false;
    auto* Runner = NPC->GetController() ? NPC->GetController()->FindComponentByClass<UStateTreeAIComponent>() : nullptr;
    if (!TestTrue(TEXT("The authored NPC schedule runs"), Runner && Runner->IsRunning())) return false;
    NPC->AnimationProfile = F.Player->AnimationProfile;
    NPC->GetMesh()->SetSkeletalMeshAsset(F.Player->GetMesh()->GetSkeletalMeshAsset());
    NPC->GetMesh()->SetAnimInstanceClass(F.Player->GetMesh()->GetAnimClass());
    const auto* Movement = F.Player->GetCharacterMovement();
    for (int32 Preset = 0; Preset < 2; ++Preset)
    {
        F.Player->ApplyPreset(Preset);
        F.Player->SetActorLocation(FVector(1087, 0, 95));
        F.Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        TestTrue(TEXT("Player interacts with the existing Blueprint"), Chair->TryInteract(F.PC));
        TestTrue(TEXT("Player is seated and occupies the chair"), F.Player->LifeActions->IsSeated() && Chair->IsPlayerLocked());
        TestTrue(TEXT("Player stays seated with movement disabled"), Movement->MovementMode == MOVE_None);
        TestFalse(TEXT("An NPC cannot claim a player-occupied chair"), NPC->LifeObjectUser->ClaimHomeFurniture(*Chair));
        F.Player->LifeActions->RequestStandFromSeat();
        for (int32 Frame = 0; Frame < 240 && F.Player->LifeActions->IsSeated(); ++Frame)
        {
            F.Player->GetMesh()->TickAnimation(.05f, false);
            F.Player->GetMesh()->RefreshBoneTransforms();
            F.Player->GetMesh()->ConditionallyDispatchQueuedAnimEvents();
            F.Player->LifeActions->TickComponent(.05f, LEVELTICK_All, nullptr);
        }
        TestFalse(TEXT("Standing releases the chair"), Chair->IsPlayerLocked());
        TestTrue(TEXT("Standing restores movement"), Movement->MovementMode == MOVE_Walking);
    }
    if (TestTrue(TEXT("NPC claims a freed chair"), NPC->LifeObjectUser->ClaimHomeFurniture(*Chair)))
    {
        TestTrue(TEXT("NPC occupies the chair"), NPC->LifeObjectUser->BeginUse() && Chair->IsOccupiedByAnyNPC());
        TestTrue(TEXT("NPC plays the seating animation"), NPC->LifeObjectUser->PlayPresentation());
        if (const auto* Anim = NPC->GetMesh()->GetAnimInstance())
            TestTrue(TEXT("The seat montage is actually playing on the resident"), Anim->GetCurrentActiveMontage()
                && Anim->GetCurrentActiveMontage() == Chair->ResolveSeatMontage(*NPC));
        else
            AddError(TEXT("The resident has no animation instance"));
        TestFalse(TEXT("Player cannot sit on an NPC-occupied chair"), F.Player->LifeActions->BeginSeat(*Chair));
        F.Player->SetActorLocation(NPC->GetActorLocation() + FVector(100, 0, 0));
        const auto Claim = NPC->LifeObjectUser->GetClaimHandle();
        if (TestTrue(TEXT("A player can talk to the seated resident"), NPC->TryInteract(F.PC)))
        {
            TestTrue(TEXT("Dialogue pauses the running schedule"), Runner->IsPaused());
            TestTrue(TEXT("The resident keeps the same occupied chair during dialogue"),
                NPC->LifeObjectUser->OwnsClaim(Claim) && Chair->IsOccupiedByAnyNPC());
            TestFalse(TEXT("The player cannot take the chair during dialogue"), F.Player->LifeActions->BeginSeat(*Chair));
            NPC->EndInteraction();
            TestTrue(TEXT("The schedule resumes without restarting"), Runner->IsRunning() && !Runner->IsPaused());
            TestTrue(TEXT("The resident resumes the same activity after dialogue"),
                NPC->LifeObjectUser->OwnsClaim(Claim) && NPC->LifeObjectUser->IsUsing() && !NPC->IsInteracting());
        }
        NPC->LifeObjectUser->ReleaseAll(TEXT("TavernTestDone"));
        TestFalse(TEXT("NPC departure releases the seat"), Chair->IsOccupiedByAnyNPC());
    }
    NPC->ReleaseForLoad();
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICResidentSlotReplacementCheck, "IC.NPC.LifeObject.RegisteredDefinitionReplacement",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICResidentSlotReplacementCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    F.World->BeginPlay();
    auto* Template=LoadObject<USmartObjectDefinition>(nullptr,TEXT("/Game/IsekaiClass/NPC/LifeObject/Definitions/SOD_Single.SOD_Single"));
    if(!TestNotNull(TEXT("Load the production Smart Object definition"),Template))return false;
    auto* Definition=DuplicateObject<USmartObjectDefinition>(Template,GetTransientPackage());
    const FVector Offset(210,-70,0);
    Definition->GetMutableSlot(0).Offset=FVector3f(Offset);
    auto* FurnitureClass=LoadClass<AICLifeObjectActor>(nullptr,TEXT("/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_Bed01.BP_IC_LO_Bed01_C"));
    if(!TestNotNull(TEXT("Load the same furnishing class used by the map"),FurnitureClass))return false;
    const FTransform Placement(FVector(2000,3000,90));
    auto* Object=F.World->SpawnActorDeferred<AICLifeObjectActor>(FurnitureClass,Placement,
        nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if(!TestNotNull(TEXT("The furnishing spawns"),Object))return false;
    Object->ObjectID=TEXT("TEST_RESIDENT_SLOT");
    Object->FinishSpawning(Placement);
    TestTrue(TEXT("Set the original definition"),UICBlueprintMaintenanceLibrary::SetLifeObjectDefinition(Object,Template));
    auto* SO=USmartObjectSubsystem::GetCurrent(F.World);
    if(!TestNotNull(TEXT("Smart Object simulation exists"),SO))return false;
    SO->RegisterSmartObject(Object->SmartObject.Get());SO->DebugInitializeRuntime();
    if(!TestTrue(TEXT("Exercise a bound component, not an unregistered asset"),Object->SmartObject->IsBoundToSimulation()))return false;
    TestTrue(TEXT("Registered definition replacement succeeds"),UICBlueprintMaintenanceLibrary::SetLifeObjectDefinition(Object,Definition));
    TestTrue(TEXT("The assigned definition really changed"),Object->SmartObject->GetDefinition()==Definition);
    FTransform Slot;
    TestTrue(TEXT("Replacement has a registered runtime slot"),Object->GetSlotTransform(0,Slot));
    TestTrue(TEXT("The runtime slot uses the resident's approach offset"),Slot.GetLocation().Equals(Object->SmartObject->GetComponentTransform().TransformPosition(Offset),.1));
    TestTrue(TEXT("Repeated assignment is safe"),UICBlueprintMaintenanceLibrary::SetLifeObjectDefinition(Object,Definition));
    TestFalse(TEXT("Missing definition is rejected"),UICBlueprintMaintenanceLibrary::SetLifeObjectDefinition(Object,nullptr));
    auto* Resident=F.World->SpawnActor<AICNPCBase>();
    if(!TestNotNull(TEXT("A resident can use the replaced runtime slot"),Resident))return false;
    auto* User=Resident->GetLifeObjectUser();
    auto* Capsule=Resident->GetCapsuleComponent();
    for(bool PreviouslyIgnored : {true,false})
    {
        Capsule->IgnoreActorWhenMoving(Object,PreviouslyIgnored);
        TestTrue(TEXT("Resident reserves the replaced bed"),User->ClaimHomeFurniture(*Object));
        TestTrue(TEXT("Resident occupies the replaced bed"),User->BeginUse());
        TestTrue(TEXT("Furniture is ignored during use"),Capsule->GetMoveIgnoreActors().Contains(Object));
        User->ReleaseAll(TEXT("DefinitionReplacementCheck"));
        TestEqual(TEXT("Leaving restores the prior collision policy"),Capsule->GetMoveIgnoreActors().Contains(Object),PreviouslyIgnored);
        TestFalse(TEXT("Leaving releases the bed"),Object->IsOccupiedByAnyNPC());
    }
    Resident->ReleaseForLoad();
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNPCStockClockCheck, "IC.NPC.Storage.DailyProduction",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICNPCStockClockCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    auto* Time = F.GI->GetSubsystem<UICTimeSubsystem>();
    auto* Production = F.GI->GetSubsystem<UICNPCStorageProductionSubsystem>();
    const FName ContainerID(TEXT("CNT_NPC_R01_001_CHEST"));
    const FName ItemID(TEXT("ITM_R01_PLANT_03"));
    const auto CountStock = [&]()
    {
        const auto Inventory = F.State->GetInventorySnapshot();
        int32 Count = 0;
        if (const auto* Box = Inventory.Storage.Find(ContainerID))
            for (const auto& Item : Box->Slots)
                if (Item.ItemID == ItemID) Count += Item.Count;
        return Count;
    };

    auto Clock = Time->GetClock();
    Clock.GameMinute = 719.0;
    Time->RestoreClock(Clock);
    Production->SettleCurrentMinute();
    TestEqual(TEXT("Stock does not appear before its DT minute"), CountStock(), 0);
    Time->JumpGameMinutes(1.0);
    TestEqual(TEXT("Stock arrives at noon without a resident or chest actor"), CountStock(), 1);
    Production->SettleCurrentMinute();
    TestEqual(TEXT("Opening the chest again in the same minute keeps one delivery"), CountStock(), 1);

    auto* Save = NewObject<UICSaveGame>();
    Save->Clock = Time->GetClock();
    Save->WorldState = F.State->ExportState();
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Save the timed production"), UGameplayStatics::SaveGameToMemory(Save, Bytes))) return false;
    const auto* Reloaded = Cast<UICSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Read the stock ledger back"), Reloaded)) return false;
    TestTrue(TEXT("Load the inventory and settled time together"), F.State->RestoreState(Reloaded->WorldState));
    Production->SettleCurrentMinute();
    TestEqual(TEXT("The same delivery cannot replay after loading"), CountStock(), 1);
    Time->JumpGameMinutes(20.0 * 1440.0);
    TestEqual(TEXT("Long time skips respect the DT stock limit"), CountStock(), 4);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICResidentAnchorRestoreCheck, "IC.NPC.Spawn.RestoredHomeAfterRetiredAnchor",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICResidentAnchorRestoreCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    auto* Spawns = F.World->GetSubsystem<UICSpawnSubsystem>();
    const FName ID(TEXT("NPC_R01_004"));
    Spawns->OnWorldBeginPlay(*F.World);
    if (!TestTrue(TEXT("Create the restored resident state"), F.State->EnsureCharacter(ID, EICCharacterKind::Recruitable))) return false;
    auto* Home = F.World->SpawnActor<AICWorldAnchor>();
    Home->AnchorID = TEXT("ANC_R01_004_HOME");
    Home->SetActorLocation(FVector(3000, 0, 150));
    TestTrue(TEXT("Register the resident's actual home"), Spawns->RegisterAnchor(Home));

    auto Resident = F.State->GetSnapshot(ID);
    Resident.CurrentAnchorID = TEXT("ANC_R01_004_WORK");
    Resident.Affinity = 217;
    TestTrue(TEXT("Keep a valid unloaded destination"), F.State->SetCharacterState(Resident));
    Spawns->RefreshSpawns();
    TestNull(TEXT("A valid unloaded destination must not spawn at home"), Spawns->FindCharacter(ID));
    TestEqual(TEXT("Do not rewrite a valid unloaded anchor"), F.State->GetStoredCharacter(ID)->CurrentAnchorID, Resident.CurrentAnchorID);

    Resident.CurrentAnchorID = TEXT("ANC_R01_LINE_R01_004");
    TestTrue(TEXT("Restore a save from the removed lineup"), F.State->SetCharacterState(Resident));
    Spawns->RefreshSpawns();
    TestNotNull(TEXT("A resident with a deleted anchor can spawn again"), Spawns->FindCharacter(ID));
    TestEqual(TEXT("Deleted staging anchor returns to the configured home"), F.State->GetStoredCharacter(ID)->CurrentAnchorID, Home->AnchorID);
    TestEqual(TEXT("Restoration preserves earned affinity"), F.State->GetStoredCharacter(ID)->Affinity, 217);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICOpenWorldGuideCheck,"IC.OpenWorld.StartupWithoutControlGuide",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICOpenWorldGuideCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    auto LegacyProgress = F.State->ExportState();
    LegacyProgress.Flags.Add(TEXT("TUT_CONTROLS_PENDING"), true);
    F.State->ApplyWorldProgress(LegacyProgress);
    auto* HUD = F.HUD();
    if (!TestNotNull(TEXT("The gameplay HUD loads with older world progress"), HUD)) return false;
    TestNull(TEXT("An older pending flag cannot restore the guide"), HUD->GetWidgetFromName(TEXT("HUD_ControlGuide")));
    F.PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::Escape, IE_Pressed, 1.f));
    TestEqual(TEXT("Existing saves can open the gameplay menu immediately"), F.PC->Menu, FString(TEXT("Pause")));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICOpenWorldWarpCheck,"IC.OpenWorld.WarpUnlockAndCharge",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICOpenWorldWarpCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;auto* Warp=F.Player->PartyWarp.Get();const FName Home=TEXT("WRP_OW_01_HOME"),Inn=TEXT("WRP_OW_02_INN");FString Reason;
    TestTrue(TEXT("Home is unlocked without visiting"),Warp->IsWarpUnlocked(Home));TestFalse(TEXT("Inn starts locked"),Warp->IsWarpUnlocked(Inn));
    const auto Before=F.Player->GetActorLocation();TestFalse(TEXT("Locked destination rejects travel"),Warp->WarpParty(Inn,500,Reason));
    TestEqual(TEXT("Rejected travel does not charge gold"),F.State->ExportState().Gold,2000);TestEqual(TEXT("Rejected travel does not move player"),F.Player->GetActorLocation(),Before);
    TestFalse(TEXT("Home still requires its loaded destination anchor"),Warp->CanWarp(Home,500,Reason));
    auto* Anchor=F.World->SpawnActor<AICWorldAnchor>();Anchor->AnchorID=TEXT("ANC_WRP_OW_ARRIVAL_01_HOME");Anchor->SetActorLocation(FVector(500,100,200));
    TestTrue(TEXT("Arrival anchor registers against authored DT"),F.World->GetSubsystem<UICSpawnSubsystem>()->RegisterAnchor(Anchor));
    TestTrue(TEXT("Home travel succeeds once its anchor is ready"),Warp->WarpParty(Home,500,Reason));
    TestTrue(TEXT("Player arrives at the anchor rather than at stone origin"),F.Player->GetActorLocation().Equals(Anchor->GetActorLocation(),1.f));
    TestEqual(TEXT("Successful travel charges once"),F.State->ExportState().Gold,1500);
    TestFalse(TEXT("Remote activation is rejected"),Warp->UnlockWarp(Inn,F.Player->GetActorLocation()+FVector(1000,0,0),Reason));
    TestTrue(TEXT("Nearby stone interaction unlocks the inn"),Warp->UnlockWarp(Inn,F.Player->GetActorLocation(),Reason));
    TestTrue(TEXT("Inn unlock persists in world progress"),F.State->ExportState().UnlockedWarps.Contains(Inn));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICUnstuckSettingsCheck, "IC.OpenWorld.UnstuckFromSettings", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICUnstuckSettingsCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    if (!TestTrue(TEXT("Isolate the recovery autosave"), F.PC->GetSaves()->ConfigureServices(F.State, F.PC->GetTime(),
        TEXT("IC_Test_Unstuck_") + FGuid::NewGuid().ToString(EGuidFormats::Digits)))) return false;
    F.PC->SetMenu(TEXT("Settings"));
    auto* Settings = F.PC->SettingsScreen.Get();
    if (!TestNotNull(TEXT("Settings mounts from the gameplay menu"), Settings)) return false;
    auto SettingsSurface = Settings->TakeWidget();
    auto* Button = Cast<UButton>(Settings->GetWidgetFromName(TEXT("BTN_Unstuck")));
    if (!TestNotNull(TEXT("The authored settings widget has an unstuck button"), Button)) return false;
    TestTrue(TEXT("The button is available in a game"), Button->GetParent()->IsVisible());

    auto* Anchor = F.World->SpawnActor<AICWorldAnchor>();
    Anchor->AnchorID = TEXT("ANC_WRP_OW_ARRIVAL_01_HOME");
    Anchor->SetActorLocation(FVector(2000, 500, 100));
    auto* Spawns = F.World->GetSubsystem<UICSpawnSubsystem>();
    TestTrue(TEXT("Home arrival registers its authored anchor ID"), Spawns->RegisterAnchor(Anchor));
    const FVector PositionBefore = F.Player->GetActorLocation();
    FString Reason;
    TestFalse(TEXT("Recovery rejects a home anchor over unloaded ground"), F.Player->PartyWarp->RecoverToHome(Reason));
    TestEqual(TEXT("Rejected recovery preserves the original position"), F.Player->GetActorLocation(), PositionBefore);

    auto* Ground = F.World->SpawnActor<AActor>();
    auto* Floor = NewObject<UBoxComponent>(Ground);
    Ground->SetRootComponent(Floor);
    Ground->AddInstanceComponent(Floor);
    Floor->SetBoxExtent(FVector(500, 500, 20));
    Floor->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Floor->SetCollisionObjectType(ECC_WorldStatic);
    Floor->SetCollisionResponseToAllChannels(ECR_Block);
    Floor->RegisterComponent();
    Ground->SetActorLocation(FVector(2000, 500, -20));

    Button->OnClicked.Broadcast();
    auto* Countdown = Settings->UnstuckScreen.Get();
    if (!TestNotNull(TEXT("The settings button opens the authored countdown WBP"), Countdown)) return false;
    TestTrue(TEXT("The WBP is mounted as a modal"), Countdown->GetParent() != nullptr);
    TestEqual(TEXT("The countdown begins at ten seconds"), Countdown->ShownSeconds, 10);
    Button->OnClicked.Broadcast();
    TestEqual(TEXT("Repeated activation keeps one countdown"), Settings->UnstuckScreen.Get(), Countdown);
    Countdown->UpdateCountdown(0.f);
    TestEqual(TEXT("The countdown cannot warp before its deadline"), F.Player->GetActorLocation(), PositionBefore);
    Countdown->NativeOnPreviewKeyDown(FGeometry(), FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0));
    TestNull(TEXT("Escape dismisses the countdown"), Countdown->GetParent());
    TestEqual(TEXT("Escape returns to settings"), F.PC->Menu, FString(TEXT("Settings")));
    Countdown->UpdateCountdown(0.f);
    TestEqual(TEXT("Cancel leaves the player in place"), F.Player->GetActorLocation(), PositionBefore);

    Button->OnClicked.Broadcast();
    Countdown = Settings->UnstuckScreen.Get();
    if (!TestNotNull(TEXT("Recovery can be restarted after canceling"), Countdown)) return false;
    Countdown->Deadline = .01;
    Countdown->UpdateCountdown(0.f);
    auto* Loading = Cast<UBorder>(Countdown->GetWidgetFromName(TEXT("UnstuckLoading")));
    TestTrue(TEXT("Expiry opens the loading cover"), Loading && Loading->GetVisibility() == ESlateVisibility::Visible);
    TestTrue(TEXT("The loading cover contains the shared watercolor screen"), Loading && Loading->GetContent());
    TestEqual(TEXT("The player stays in place until the loading cover is painted"), F.Player->GetActorLocation(), PositionBefore);
    Countdown->LoadingStartedAt -= 1.0;
    Countdown->LoadingShownFrame = GFrameCounter - 2;
    Countdown->UpdateCountdown(0.f);
    TestTrue(TEXT("Expiry moves the player to the village home anchor"),
        FVector2D(F.Player->GetActorLocation()).Equals(FVector2D(Anchor->GetActorLocation()), 1.f));
    TestNull(TEXT("The cover closes after recovery"), Countdown->GetParent());
    TestTrue(TEXT("Expiry returns to gameplay"), F.PC->Menu.IsEmpty());
    TestEqual(TEXT("Recovery preserves gold"), F.State->ExportState().Gold, 2000);
    TestEqual(TEXT("Recovery records the new position"), F.State->ExportState().PlayerPosition, F.Player->GetActorLocation());
    Spawns->UnregisterAnchor(Anchor);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICSleepTimeChoiceCheck, "IC.OpenWorld.SleepTimeChoice",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICSleepTimeChoiceCheck::RunTest(const FString&)
{
    const auto Overlay = SNew(SOverlay);
    FOpenWorldUIFixture F;
    F.World->GetGameViewport()->SetViewportOverlayWidget(nullptr, Overlay);
    auto* Saves = F.PC->GetSaves();
    auto* Time = F.PC->GetTime();
    TestTrue(TEXT("Isolate the sleep autosave"), Saves->ConfigureServices(F.State, Time,
        TEXT("IC_Test_Sleep_") + FGuid::NewGuid().ToString(EGuidFormats::Digits)));
    Saves->AutoSaveHealthThreshold = 1.f;
    auto* Bed = F.World->SpawnActor<AActor>();
    Bed->SetActorLocation(F.Player->GetActorLocation());
    auto* Life = F.Player->LifeActions.Get();
    const auto GetPicker = [&]() -> UICSleepChoiceWidget*
    {
        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(F.World, Widgets, UICSleepChoiceWidget::StaticClass(), false);
        for (auto* Screen : Widgets)
            if (Screen->GetParent()) return CastChecked<UICSleepChoiceWidget>(Screen);
        return nullptr;
    };
    const auto InitialClock = Time->GetClock();
    if (!TestTrue(TEXT("The bed opens the duration picker"), Life->BeginSleep(Bed))) return false;
    auto* Picker = GetPicker();
    if (!TestNotNull(TEXT("A real SleepChoice Widget Blueprint is mounted"), Picker)) return false;
    for (const auto* Name : {TEXT("BTN_Sleep4"), TEXT("BTN_Sleep6"), TEXT("BTN_Sleep8")})
        TestNotNull(TEXT("The picker offers a duration button"), Picker->GetWidgetFromName(Name));
    auto* Cancel = Cast<UButton>(Picker->GetWidgetFromName(TEXT("BTN_SleepCancel")));
    if (!TestNotNull(TEXT("The picker offers cancel"), Cancel)) return false;
    Cancel->OnClicked.Broadcast();
    TestFalse(TEXT("Canceling does not start sleep"), Life->IsSleeping());
    TestEqual(TEXT("Canceling does not move game time"), Time->GetClock().GameMinute, InitialClock.GameMinute);

    auto* Ability = F.Player->GetICAbilitySystem();
    const auto Vitals = Ability->Capture();
    Ability->SetVitals(Vitals.MaxHP, Vitals.MaxMP, Vitals.MaxSP);
    F.PC->SetViewTarget(F.Player);
    const auto Origin = F.Player->GetActorTransform();
    const auto ViewRotation = F.PC->GetControlRotation();
    for (const int32 Minutes : {240, 360, 480})
    {
        const auto Before = Time->GetClock();
        if (!TestTrue(TEXT("The bed can be used at full SP"), Life->BeginSleep(Bed))) return false;
        Picker = GetPicker();
        if (!Picker) return false;
        auto* Choice = Cast<UButton>(Picker->GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Sleep%d"), Minutes / 60))));
        if (!TestNotNull(TEXT("The selected sleep duration is available"), Choice)) return false;
        Choice->OnClicked.Broadcast();
        TestFalse(TEXT("Choosing a duration cannot skip confirmation"), Life->IsSleeping());
        auto* Confirmation = Cast<UUserWidget>(Picker->GetWidgetFromName(TEXT("SleepConfirmation")));
        if (!TestNotNull(TEXT("A real confirmation WBP is mounted"), Confirmation)) return false;
        if (Minutes == 480)
        {
            const auto* Question = Cast<UTextBlock>(Confirmation->GetWidgetFromName(TEXT("TXT_SleepQuestion")));
            TestTrue(TEXT("Eight-hour confirmation resolves the selected duration"), Question && Question->GetText().ToString().Contains(TEXT("8시간")));
            auto* Back = CastChecked<UButton>(Confirmation->GetWidgetFromName(TEXT("BTN_SleepBack")));
            Back->OnClicked.Broadcast();
            TestFalse(TEXT("Cancel confirmation returns to the duration picker"), Life->IsSleeping());
            TestEqual(TEXT("Cancel confirmation keeps the clock"), Time->GetClock().GameMinute, Before.GameMinute);
            Choice->OnClicked.Broadcast();
        }
        CastChecked<UButton>(Confirmation->GetWidgetFromName(TEXT("BTN_SleepConfirm")))->OnClicked.Broadcast();
        TestTrue(TEXT("Confirming a duration starts the loading transition"), Life->IsSleeping());
        for (int32 I = 0; I < 200 && Life->IsSleeping(); ++I)
        {
            Life->TickComponent(.1f, LEVELTICK_All, nullptr);
            TestTrue(TEXT("Sleep leaves the character at the point of interaction"), F.Player->GetActorTransform().Equals(Origin));
            TestEqual(TEXT("Sleep retains the original camera target"), F.PC->GetViewTarget(), static_cast<AActor*>(F.Player));
            TestEqual(TEXT("Sleep retains the original camera direction"), F.PC->GetControlRotation(), ViewRotation);
        }
        TestFalse(TEXT("The sleep presentation finishes"), Life->IsSleeping());
        TestEqual(TEXT("Sleep skips the selected duration at full SP"), Time->GetClock().GameMinute, Before.GameMinute + Minutes);
        TestEqual(TEXT("Skipping game time does not add play time"), Time->GetClock().PlaySecond, Before.PlaySecond);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICOpenWorldSlopeCheck,"IC.OpenWorld.CompanionArrivalOnSlope",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICOpenWorldSlopeCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    auto* Ground=F.World->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Ground);
    Ground->SetRootComponent(Box);Ground->AddInstanceComponent(Box);Box->SetBoxExtent(FVector(3000,3000,20));
    Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);Box->SetCollisionResponseToAllChannels(ECR_Block);Box->RegisterComponent();
    Ground->SetActorLocationAndRotation(FVector(0,0,-25),FRotator(24,0,13));F.Player->SetActorLocation(FVector(0,0,100));
    FTransform Placement;
    TestTrue(TEXT("Walkable sloped ground can receive a companion"),F.World->GetSubsystem<UICSpawnSubsystem>()->FindSafePartyPlacement(TEXT("NPC_R01_001"),Placement));
    FCollisionQueryParams Query;Query.AddIgnoredActor(F.Player);
    TestFalse(TEXT("Arrival capsule clears the slope rather than penetrating it"),F.World->OverlapBlockingTestByChannel(Placement.GetLocation(),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(42,90),Query));
    return !HasAnyErrors();
}

namespace ICMonsterHUDChecks
{
void CheckStatusWashes(FAutomationTestBase& Test, UUserWidget& Host, FName Name, bool bHasEffects)
{
    auto* Effects = Cast<UICCharacterStatusWidget>(Host.GetWidgetFromName(Name));
    if (!Test.TestNotNull(TEXT("Monster uses the shared status row Blueprint"), Effects)) return;
    auto* Row = Cast<UPanelWidget>(Effects->GetWidgetFromName(TEXT("StatusEffects")));
    if (!Test.TestNotNull(TEXT("Status row holds live effect badges"), Row)) return;
    TArray<FName> Washes;
    for (auto* Child : Row->GetAllChildren())
    {
        auto* Badge = Cast<UUserWidget>(Child);
        if (Badge && Badge->GetVisibility() != ESlateVisibility::Collapsed)
            if (auto* Frame = Cast<UBorder>(Badge->GetWidgetFromName(TEXT("Frame"))))
                Washes.Add(FName(*GetNameSafe(Frame->Background.GetResourceObject())));
    }
    Test.TestEqual(TEXT("Only active monster effects are displayed"), Washes.Num(), bHasEffects ? 2 : 0);
    if (Washes.Num() == 2)
    {
        Test.TestEqual(TEXT("Buff uses the approved green watercolor"), Washes[0], FName(TEXT("T_IC_HUD_StatusBuffWash")));
        Test.TestEqual(TEXT("Debuff uses the approved black watercolor"), Washes[1], FName(TEXT("T_IC_HUD_StatusDebuffWash")));
    }
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICOpenWorldBossCheck,"IC.OpenWorld.BossHUDAndAttackAudio",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICOpenWorldBossCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;auto* HUD=F.HUD();if(!TestNotNull(TEXT("HUD loads"),HUD))return false;
    TestNotNull(TEXT("Long boss health bar is authored"),HUD->GetWidgetFromName(TEXT("BAR_BossHP")));
    TArray<FName> Monsters;F.Definitions->GetDefinitionIDs(EICDefinitionType::Monster,Monsters);FName BossID;
    for(FName ID:Monsters){FICDefinitionResult R;const auto* Row=F.Definitions->Find<FICMonsterRow>(ID,R);if(Row&&Row->Kind==EICMonsterKind::RegionalBoss){BossID=ID;break;}}
    if(!TestFalse(TEXT("A regional boss exists in the authored DT"),BossID.IsNone()))return false;
    auto* Boss=F.World->SpawnActor<AICEnemyBase>();Boss->SetActorLocation(F.Player->GetActorLocation()+FVector(300,0,0));FICSpawnSlotDefinition Slot;Slot.MonsterID=BossID;
    if(TestTrue(TEXT("Regional boss initializes from the existing DT"),Boss->InitializeEnemy(TEXT("PRESENTATION_BOSS"),Slot,Boss->GetActorTransform())))
    {
        F.PC->NotifyPlayerHitEnemy(Boss);HUD->RefreshTargetInfo();TestEqual(TEXT("Boss target resolves to the regional boss"),F.PC->GetHUDBossTarget(),Boss);
        TestEqual(TEXT("Boss panel appears while fighting"),HUD->GetWidgetFromName(TEXT("HUD_BossBar"))->GetVisibility(),ESlateVisibility::HitTestInvisible);
        Boss->GetICAbilitySystem()->ChangeResource(TEXT("HP"),-10);HUD->RefreshTargetInfo();
        TestTrue(TEXT("Boss bar follows actual HP loss"),CastChecked<UProgressBar>(HUD->GetWidgetFromName(TEXT("BAR_BossHP")))->GetPercent()<1.f);
        const auto* BossName = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("TXT_BossName")));
        const auto* BossAmount = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("TXT_BossHP")));
        TestTrue(TEXT("Boss HUD presents the name and numeric health"), BossName && !BossName->GetText().IsEmpty() && BossAmount && BossAmount->GetText().ToString().Contains(TEXT(" / ")));
        auto* ASC = Boss->GetICAbilitySystem();
        TestTrue(TEXT("Boss can receive a shield buff"), ASC->ApplyStatus(TEXT("STE_ATLAS_36"), ASC));
        TestTrue(TEXT("Boss can receive a burn debuff"), ASC->ApplyStatus(TEXT("STE_ATLAS_29"), F.Player->GetICAbilitySystem()));
        HUD->RefreshTargetInfo();
        ICMonsterHUDChecks::CheckStatusWashes(*this, *HUD, TEXT("BossStatusEffects"), true);
        for (const auto& Effect : ASC->Capture().Combat.Effects) ASC->RemoveStatus(Effect.InstanceID);
        HUD->RefreshTargetInfo();
        ICMonsterHUDChecks::CheckStatusWashes(*this, *HUD, TEXT("BossStatusEffects"), false);
        TestTrue(TEXT("Boss HP HUD renders for visual review"),CaptureAdventureHUD(HUD,TEXT("BossHP.png")));
        Boss->BeginReturn();HUD->RefreshTargetInfo();TestEqual(TEXT("Returning boss hides the fight bar"),HUD->GetWidgetFromName(TEXT("HUD_BossBar"))->GetVisibility(),ESlateVisibility::Collapsed);
    }
    TArray<FName> Classes;F.Definitions->GetDefinitionIDs(EICDefinitionType::Class,Classes);int32 AudioStages=0;
    for(FName ID:Classes){FICDefinitionResult R;if(const auto* Row=F.Definitions->Find<FICClassRow>(ID,R))for(const auto& Stage:Row->NormalAttackStages){TestNotNull(TEXT("Basic attack stage has a real sound asset"),Stage.AttackSound.LoadSynchronous());++AudioStages;}}
    TestTrue(TEXT("All four weapon families have three audible attack stages"),AudioStages>=12);
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICMonsterEngagementBarCheck,"IC.OpenWorld.MonsterHealthOnHitOrChase",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICMonsterEngagementBarCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;auto* Settings=UICGameUserSettings::Get();const bool Before=Settings->bEnemyHealthBars;Settings->bEnemyHealthBars=true;
    auto* Time=F.GI->GetSubsystem<UICTimeSubsystem>();Time->SetRunning(true);Time->SetMenuPaused(false);
    TArray<FName> IDs;F.Definitions->GetDefinitionIDs(EICDefinitionType::Monster,IDs);bool Normal=false,Boss=false;
    for(FName ID:IDs)
    {
        FICDefinitionResult R;const auto* Row=F.Definitions->Find<FICMonsterRow>(ID,R);if(!Row)continue;
        const bool IsBoss=Row->Kind!=EICMonsterKind::Normal;if(IsBoss?Boss:Normal)continue;
        if(IsBoss)Boss=true;else Normal=true;
        auto* Enemy=F.World->SpawnActor<AICEnemyBase>();FICSpawnSlotDefinition Slot;Slot.MonsterID=ID;
        if(!TestTrue(TEXT("Monster initializes"),Enemy->InitializeEnemy(FName(*FString::Printf(TEXT("HEALTH_%s"),*ID.ToString())),Slot,Enemy->GetActorTransform())))continue;
        auto* AI=CastChecked<AICAIController>(Enemy->GetController());AI->StopExecution();
        Enemy->Tick(0);TestFalse(TEXT("Idle normal/boss monster has no overhead bar"),Enemy->HealthBar->IsVisible());
        auto* Widget=Cast<UICMonsterHealthWidget>(Enemy->HealthBar->GetUserWidgetObject());
        if(Widget)TestEqual(TEXT("The underlying widget also starts hidden"),Widget->GetVisibility(),ESlateVisibility::Collapsed);
        AI->SetMonsterBehaviorTarget(F.Player);Enemy->Tick(0);
        TestEqual(TEXT("Only ordinary enemies show an overhead bar when chasing"),Enemy->HealthBar->IsVisible(),!IsBoss);
        if (!IsBoss && TestNotNull(TEXT("Ordinary enemy loads the overhead WBP"), Widget))
        {
            const auto* Name = Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("TXT_MonsterName")));
            TestTrue(TEXT("Overhead name resolves the monster definition"), Name && !Name->GetText().IsEmpty());
            auto* ASC = Enemy->GetICAbilitySystem();
            TestTrue(TEXT("Ordinary enemy can receive a shield buff"), ASC->ApplyStatus(TEXT("STE_ATLAS_36"), ASC));
            TestTrue(TEXT("Ordinary enemy can receive a slow debuff"), ASC->ApplyStatus(TEXT("STE_ATLAS_30"), F.Player->GetICAbilitySystem()));
            Enemy->Tick(0);
            ICMonsterHUDChecks::CheckStatusWashes(*this, *Widget, TEXT("MonsterStatusEffects"), true);
            for (const auto& Effect : ASC->Capture().Combat.Effects) ASC->RemoveStatus(Effect.InstanceID);
            Enemy->Tick(0);
            ICMonsterHUDChecks::CheckStatusWashes(*this, *Widget, TEXT("MonsterStatusEffects"), false);
        }
        if(Widget)TestEqual(TEXT("Collapsed widget wakes when the chase starts"),Widget->GetVisibility(),ESlateVisibility::HitTestInvisible);
        AI->SetMonsterBehaviorTarget(nullptr);Enemy->Tick(0);TestFalse(TEXT("Unhit monster hides after losing its chase target"),Enemy->HealthBar->IsVisible());
        FICAttackCapture Hit;Hit.Magnitude=1;Enemy->GetICAbilitySystem()->ApplyDamage(Hit,F.Player->GetICAbilitySystem(),false,false,false,false);Enemy->Tick(0);
        TestEqual(TEXT("An actual incoming hit only reveals an ordinary overhead bar"),Enemy->HealthBar->IsVisible(),!IsBoss);
        AI->SetMonsterBehaviorTarget(nullptr);
        Time->AdvanceClock(8.1,false);Enemy->Tick(0);TestFalse(TEXT("Hit-only display expires outside combat"),Enemy->HealthBar->IsVisible());
        AI->SetMonsterBehaviorTarget(F.Player);Enemy->BeginReturn();Enemy->Tick(0);TestFalse(TEXT("Returning hides even a formerly engaged bar"),Enemy->HealthBar->IsVisible());
        Enemy->Destroy();
    }
    TestTrue(TEXT("Normal and boss rules are both covered"),Normal&&Boss);Settings->bEnemyHealthBars=Before;return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICWarpRequestCheck,"IC.OpenWorld.WarpRequestGating",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICWarpRequestCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;const FName Home=TEXT("WRP_OW_01_HOME"),Inn=TEXT("WRP_OW_02_INN");
    auto* Anchor=F.World->SpawnActor<AICWorldAnchor>();Anchor->AnchorID=TEXT("ANC_WRP_OW_ARRIVAL_01_HOME");Anchor->SetActorLocation(FVector(500,100,200));F.World->GetSubsystem<UICSpawnSubsystem>()->RegisterAnchor(Anchor);
    auto* Stone=F.World->SpawnActor<AICWarpStone>();Stone->WarpID=Home;Stone->InteractionText=FText::FromString(TEXT("집"));
    auto* LockedStone=F.World->SpawnActor<AICWarpStone>();LockedStone->WarpID=Inn;
    auto* Class=LoadClass<UICMapWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_Map.WBP_IC_Map_C"));
    if(!TestNotNull(TEXT("Warp list BP loads"),Class))return false;
    auto* Map=CreateWidget<UICMapWidget>(F.PC,Class);
    auto* Host=NewObject<UCanvasPanel>(F.PC);Host->AddChild(Map);F.PC->Menu=TEXT("Map");
    TestNull(TEXT("Warp selection contains no map image"),Map->GetWidgetFromName(TEXT("IMG_Map")));
    TestNotNull(TEXT("Vertical destination list exists"),Map->GetWidgetFromName(TEXT("WarpDestinations")));
    auto* Loading=Map->GetWidgetFromName(TEXT("MapLoading"));TestNotNull(TEXT("Travel loading cover exists"),Loading);
    const auto Position=F.Player->GetActorLocation();
    TestFalse(TEXT("Unknown destinations are rejected"),Map->RequestTravel(TEXT("WRP_UNKNOWN")));
    TestFalse(TEXT("A placed but locked stone cannot start travel"),Map->RequestTravel(Inn));
    F.PC->Menu.Empty();TestFalse(TEXT("Closed map rejects travel"),Map->RequestTravel(Home));F.PC->Menu=TEXT("Map");
    F.PC->bInCombat=true;TestFalse(TEXT("Combat rejects travel"),Map->RequestTravel(Home));F.PC->bInCombat=false;
    Map->bMinimap=true;TestFalse(TEXT("The minimap cannot directly start travel"),Map->RequestTravel(Home));Map->bMinimap=false;
    TestTrue(TEXT("An unlocked destination opens the confirmation popup"),Map->RequestTravel(Home));
    TestTrue(TEXT("Confirmation is open"),Map->IsConfirmingTravel());TestFalse(TEXT("Selecting does not begin travel"),Map->IsTraveling());
    auto* Question=Cast<UTextBlock>(Map->GetWidgetFromName(TEXT("TXT_WarpQuestion")));
    TestTrue(TEXT("Question names the selected destination"),Question&&Question->GetText().ToString().Contains(TEXT("집으로 이동하겠습니까?")));
    TestEqual(TEXT("Opening the popup does not charge"),F.State->ExportState().Gold,2000);TestEqual(TEXT("Opening the popup does not move the player"),F.Player->GetActorLocation(),Position);
    auto* Confirm=Cast<UButton>(Map->GetWidgetFromName(TEXT("BTN_WarpConfirm")));auto* Cancel=Cast<UButton>(Map->GetWidgetFromName(TEXT("BTN_WarpCancel")));
    if(!TestNotNull(TEXT("Confirm button exists"),Confirm)||!TestNotNull(TEXT("Cancel button exists"),Cancel))return false;
    Cancel->OnClicked.Broadcast();TestFalse(TEXT("Cancel closes the popup"),Map->IsConfirmingTravel());TestFalse(TEXT("Cancel does not travel"),Map->IsTraveling());
    TestEqual(TEXT("Cancel does not charge"),F.State->ExportState().Gold,2000);TestEqual(TEXT("Cancel leaves the player in place"),F.Player->GetActorLocation(),Position);
    Map->RequestTravel(Home);Map->NativeOnPreviewKeyDown(FGeometry(),FKeyEvent(EKeys::Escape,FModifierKeysState(),0,false,0,0));
    TestFalse(TEXT("Escape cancels the popup"),Map->IsConfirmingTravel());TestEqual(TEXT("Escape keeps the destination list open"),F.PC->Menu,FString(TEXT("Map")));
    Map->RequestTravel(Home);Map->NativeOnPreviewKeyDown(FGeometry(),FKeyEvent(EKeys::Right,FModifierKeysState(),0,false,0,0));Map->NativeOnPreviewKeyDown(FGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0));
    TestFalse(TEXT("Keyboard can choose Cancel"),Map->IsConfirmingTravel());TestFalse(TEXT("Keyboard cancel does not travel"),Map->IsTraveling());
    TestTrue(TEXT("Test player balance changes through the economy API"),F.State->SetPlayerGold(100));
    TestTrue(TEXT("The question opens before the player's state changes"),Map->RequestTravel(Home));
    F.PC->bInCombat=true;
    Confirm->OnClicked.Broadcast();
    F.PC->bInCombat=false;
    TestFalse(TEXT("Combat beginning during confirmation prevents travel"),Map->IsTraveling());TestTrue(TEXT("Failed confirmation keeps the popup open"),Map->IsConfirmingTravel());
    auto* Error=Cast<UTextBlock>(Map->GetWidgetFromName(TEXT("TXT_WarpConfirmError")));TestTrue(TEXT("The popup explains the failed request"),Error&&!Error->GetText().IsEmpty());
    TestEqual(TEXT("Failed confirmation does not charge"),F.State->ExportState().Gold,100);Cancel->OnClicked.Broadcast();
    TestTrue(TEXT("Test player can afford the confirmed trip"),F.State->SetPlayerGold(2000));
    Map->RequestTravel(Home);Confirm->OnClicked.Broadcast();
    TestTrue(TEXT("Confirm starts travel"),Map->IsTraveling());TestFalse(TEXT("Confirm closes the popup"),Map->IsConfirmingTravel());TestTrue(TEXT("Travel blocks gameplay through the event state"),F.PC->bInEvent);
    if(Loading)TestEqual(TEXT("Loading cover appears before movement"),Loading->GetVisibility(),ESlateVisibility::Visible);
    TestEqual(TEXT("Request does not charge before arrival"),F.State->ExportState().Gold,2000);TestEqual(TEXT("Request does not teleport before the loading delay"),F.Player->GetActorLocation(),Position);
    TestFalse(TEXT("Repeated requests cannot start a second trip"),Map->RequestTravel(Home));
    Confirm->OnClicked.Broadcast();TestEqual(TEXT("A duplicate confirmation does not charge again"),F.State->ExportState().Gold,2000);
    Map->RemoveFromParent();Map->ReleaseSlateResources(true);F.PC->bInEvent=false;F.PC->Menu.Empty();return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPlacedOpenWorldWarpCheck,"IC.OpenWorld.PlacedWarpDestinations",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPlacedOpenWorldWarpCheck::RunTest(const FString&)
{
    auto* World=GEditor?GEditor->GetEditorWorldContext().World():nullptr;
    if(!World||World->GetName()!=TEXT("L_OpenWorld")){AddInfo(TEXT("Open L_OpenWorld to validate the placed warp destinations."));return true;}
    FOpenWorldUIFixture F;
    struct FDestination{const TCHAR* Code;FVector2D XY;};
    const FDestination Destinations[]={{TEXT("01_HOME"),{-53740,629630}},{TEXT("02_INN"),{-55695,608350}},
        {TEXT("03_BRIDGE"),{-60715,561595}},{TEXT("04_RUINS"),{-52830,505280}}};
    for(const auto& Destination:Destinations)
    {
        const FName ID(*(FString(TEXT("WRP_OW_"))+Destination.Code));AICWarpStone* Stone=nullptr;int32 Count=0;
        for(TActorIterator<AICWarpStone> It(World);It;++It)if(It->WarpID==ID){Stone=*It;++Count;}
        TestEqual(FString::Printf(TEXT("%s has exactly one placed stone"),*ID.ToString()),Count,1);
        if(!Stone)continue;
        TestTrue(TEXT("Stone uses the newly requested negative-X coordinates"),FVector2D(Stone->GetActorLocation()).Equals(Destination.XY,.1f));
        FICDefinitionResult Result;const auto* Warp=F.Definitions->Find<FICWarpRow>(ID,Result);
        if(!TestNotNull(TEXT("Placed stone has a runtime warp definition"),Warp))continue;
        TestEqual(TEXT("Only the house is unlocked by default"),Warp->bUnlockedByDefault,FString(Destination.Code)==TEXT("01_HOME"));
        AICWorldAnchor* Arrival=nullptr;for(TActorIterator<AICWorldAnchor> It(World);It;++It)if(It->AnchorID==Warp->ArrivalAnchorID)Arrival=*It;
        if(!TestNotNull(TEXT("Destination arrival anchor is loaded in the actual map"),Arrival))continue;
        const auto* Row=F.Definitions->Find<FICAnchorRow>(Warp->ArrivalAnchorID,Result);
        if(TestNotNull(TEXT("Arrival has a matching anchor DT row"),Row))
            TestTrue(TEXT("Saved anchor position matches its DT"),Arrival->GetActorLocation().Equals(Row->WorldTransform.GetLocation(),.1f));
        FCollisionQueryParams Query;Query.AddIgnoredActor(Stone);
        TestFalse(TEXT("Actual arrival has player capsule clearance"),World->OverlapBlockingTestByChannel(Arrival->GetActorLocation(),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(42,96),Query));
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICOpenWorldDefinitionsCheck,"IC.OpenWorld.RuntimeDefinitions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICOpenWorldDefinitionsCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    for(int32 I=1;I<=11;++I)
    {
        const FName ID(*FString::Printf(TEXT("NPC_R01_%03d"),I));FICDefinitionResult R;
        const auto* NPC=F.Definitions->Find<FICNPCRow>(ID,R);if(!TestNotNull(TEXT("Numbered NPC keeps its persistent definition"),NPC))continue;
        const auto Name=FText::FromStringTable(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"),NPC->NameKey);
        TestEqual(TEXT("NPC display number matches its ID"),Name.ToString(),FString::Printf(TEXT("NPC %d"),I));
        TestTrue(TEXT("NPC mesh BP number matches its ID"),NPC->ActorClass.ToString().Contains(FString::Printf(TEXT("BP_NPC_R01_%03d"),I)));
    }
    TArray<FName> Warps;F.Definitions->GetDefinitionIDs(EICDefinitionType::Warp,Warps);TestEqual(TEXT("Runtime has exactly the four open-world destinations"),Warps.Num(),4);
    TArray<FName> Monsters;F.Definitions->GetDefinitionIDs(EICDefinitionType::Monster,Monsters);TestEqual(TEXT("Runtime has ten normal monsters and one regional boss"),Monsters.Num(),11);
    FICDefinitionResult R;TestNotNull(TEXT("Runtime spawn group has a production ID"),F.Definitions->Find<FICSpawnerRow>(TEXT("SPN_R01_001"),R));
    TestNull(TEXT("Obsolete combat dummy is outside the runtime catalog"),F.Definitions->Find<FICMonsterRow>(TEXT("MON_COMBAT_TEST_001"),R));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICMinimapWheelCheck,"IC.UI.Map.MinimapWheelZoom",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICMinimapWheelCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    auto* HUD=F.HUD();
    if(!TestNotNull(TEXT("Actual HUD loads"),HUD))return false;
    auto Surface=HUD->TakeWidget();
    auto* Map=Cast<UICMapWidget>(HUD->GetWidgetFromName(TEXT("HUD_Minimap")));
    if(!TestNotNull(TEXT("Actual HUD minimap exists"),Map))return false;
    auto* Wash = HUD->GetWidgetFromName(TEXT("HUD_MapWatercolorFrame"));
    const auto* MapSlot = Cast<UCanvasPanelSlot>(Map->Slot);
    const auto* WashSlot = Wash ? Cast<UCanvasPanelSlot>(Wash->Slot) : nullptr;
    TestTrue(TEXT("The navigation symbols render above the watercolor wash"),
        MapSlot && WashSlot && MapSlot->GetZOrder() > WashSlot->GetZOrder());
    Map->NativeConstruct();
    TestTrue(TEXT("Minimap input processor registers"),Map->MinimapWheelInput.IsValid());
    const auto Input=Map->MinimapWheelInput;
    Map->NativeConstruct();
    TestTrue(TEXT("Reconstructing does not duplicate input registration"),Input==Map->MinimapWheelInput);
    Map->MapMinimumZoom=1.;Map->MapMaximumZoom=8.;Map->MinimapZoom=4.f;
    const FVector PlayerPosition=F.Player->GetActorLocation();
    auto* RegionPortal = F.World->SpawnActor<AICWarpStone>(PlayerPosition + FVector(9000, 9000, 0), FRotator::ZeroRotator);
    auto* OtherRegionPortal = F.World->SpawnActor<AICWarpStone>(PlayerPosition + FVector(400, 0, 0), FRotator::ZeroRotator);
    auto* LegacyPortal = F.World->SpawnActor<AICWarpStone>(PlayerPosition + FVector(-16000, 0, 0), FRotator::ZeroRotator);
    if (!RegionPortal || !OtherRegionPortal || !LegacyPortal) return false;
    RegionPortal->AtlasRegionID = TEXT("R01");
    OtherRegionPortal->AtlasRegionID = TEXT("R08");
    LegacyPortal->WarpID = TEXT("WRP_OW_02_INN");
    Map->DefaultMapRegion = TEXT("R01");
    Map->RefreshPortals();
    F.PC->SetControlRotation(FRotator::ZeroRotator);
    const auto Wheel=[](float Delta,bool Alt)
    {
        return FPointerEvent(0,FVector2D(100,100),FVector2D(100,100),TSet<FKey>{},EKeys::Invalid,Delta,
            FModifierKeysState(false,false,false,false,Alt,false,false,false,false));
    };
    TestFalse(TEXT("Ordinary wheel stays available for camera and interaction"),Map->HandleMinimapWheel(Wheel(1,false)));
    TestEqual(TEXT("Ordinary wheel leaves zoom unchanged"),Map->MinimapZoom,4.f);
    TestTrue(TEXT("Alt wheel up is consumed"),Map->HandleMinimapWheel(Wheel(1,true)));
    TestEqual(TEXT("One notch enlarges by 25 percent"),Map->MinimapZoom,5.f);
    if(auto* Image=Cast<UICMapTextureImage>(Map->GetWidgetFromName(TEXT("IMG_Map"))))
    {
        const auto& View = Image->GetMinimapView();
        if (TestTrue(TEXT("HUD uses the circular renderer"), View.IsSet()))
        {
            TestEqual(TEXT("Background updates immediately"), View->WidthCm, 13000.);
            TestTrue(TEXT("Player remains centred after zoom"), View->CenterUV.Equals(Map->WorldToMapUV(PlayerPosition), 1.e-6));
            const double Diagonal = FMath::Sqrt(.5);
            TestTrue(TEXT("The star shows the closest local portal beyond the zoom window"),
                View->PortalDirection && View->PortalDirection->Equals({Diagonal, -Diagonal}, 1.e-6));
            F.PC->SetControlRotation(FRotator(40, 90, 0));
            F.Player->SetActorRotation(FRotator::ZeroRotator);
            Map->RefreshMinimap();
            TestTrue(TEXT("East moves to the top as the camera turns east"), View->ProjectOffset({0, 1000}).Equals({0, -1000. / 13000.}, 1.e-6));
            TestTrue(TEXT("Player arrow still faces north relative to the rotating map"), View->PlayerAngle && FMath::IsNearlyEqual(*View->PlayerAngle, -90.));
            TestTrue(TEXT("Rotated markers and aerial texture stay aligned"),
                View->SampleUV(View->ProjectOffset({-600, 2000})).Equals(Map->WorldToMapUV(PlayerPosition + FVector(-600, 2000, 0)), 1.e-6));
            TestTrue(TEXT("The portal star rotates with the camera"),
                View->PortalDirection && View->PortalDirection->Equals({-Diagonal, -Diagonal}, 1.e-6));
            TestTrue(TEXT("North moves to the left when east is up"), View->ProjectOffset({View->WidthCm, 0}).Equals({-1, 0}, 1.e-6));

            const auto CloserLegacy = Map->FindNearestPortalOffset(FVector2D(PlayerPosition - FVector(6000, 0, 0)), TEXT("R01"));
            TestTrue(TEXT("A nearer legacy portal in the same region can become the target"),
                CloserLegacy && CloserLegacy->Equals({-10000, 0}, 1.e-6));
            RegionPortal->Destroy();
            LegacyPortal->SetActorHiddenInGame(true);
            Map->RefreshMinimap();
            TestFalse(TEXT("The portal star is hidden when no visible portal is in the current region"),
                View->PortalDirection.IsSet());
        }
    }
    else AddError(TEXT("Actual minimap image is missing"));
    TestTrue(TEXT("Alt wheel down is consumed"),Map->HandleMinimapWheel(Wheel(-1,true)));
    TestEqual(TEXT("Opposite notch restores zoom"),Map->MinimapZoom,4.f);
    Map->HandleMinimapWheel(Wheel(100,true));TestEqual(TEXT("Zoom stops at maximum"),Map->MinimapZoom,8.f);
    TestTrue(TEXT("Wheel at limit remains consumed to prevent camera movement"),Map->HandleMinimapWheel(Wheel(1,true)));
    Map->HandleMinimapWheel(Wheel(-100,true));TestEqual(TEXT("Zoom stops at minimum"),Map->MinimapZoom,1.f);
    Map->HandleMinimapWheel(Wheel(.5f,true));TestTrue(TEXT("Fractional wheel input is supported"),FMath::IsNearlyEqual(Map->MinimapZoom,FMath::Sqrt(1.25f)));
    const float Before=Map->MinimapZoom;
    F.PC->Menu=TEXT("Map");TestFalse(TEXT("Warp menu does not zoom minimap"),Map->HandleMinimapWheel(Wheel(1,true)));F.PC->Menu.Empty();
    F.PC->bInDialogue=true;TestFalse(TEXT("Dialogue does not zoom minimap"),Map->HandleMinimapWheel(Wheel(1,true)));F.PC->bInDialogue=false;
    Map->SetVisibility(ESlateVisibility::Collapsed);TestFalse(TEXT("Hidden minimap does not consume input"),Map->HandleMinimapWheel(Wheel(1,true)));Map->SetVisibility(ESlateVisibility::HitTestInvisible);
    Map->bMinimap=false;TestFalse(TEXT("Warp list does not zoom"),Map->HandleMinimapWheel(Wheel(1,true)));Map->bMinimap=true;
    TestEqual(TEXT("Blocked inputs leave zoom unchanged"),Map->MinimapZoom,Before);
    TestFalse(TEXT("No focused captured game viewport leaves editor wheel untouched"),Input->HandleMouseWheelOrGestureEvent(FSlateApplication::Get(),Wheel(1,true),nullptr));
    Map->NativeDestruct();TestFalse(TEXT("Closing HUD unregisters input processor"),Map->MinimapWheelInput.IsValid());
    return !HasAnyErrors();
}

namespace
{
void AddTradeFixtureTable(UICDefinitionCatalog& Catalog, EICDefinitionType Type, UDataTable* Rows)
{
    auto& Binding = Catalog.Tables.AddDefaulted_GetRef();
    Binding.Type = Type;
    Binding.Table = Rows;
    Binding.RowStruct = Rows->RowStruct;
}

bool CaptureCargoFit(UWorld& World, AICPlayerCharacter& Player, const FString& Filename, bool bFront = false)
{
    if (GUsingNullRHI) return true;
    auto* Camera = World.SpawnActor<ASceneCapture2D>();
    auto* Capture = Camera->GetCaptureComponent2D();
    auto* Target = NewObject<UTextureRenderTarget2D>(Camera);
    Target->ClearColor = FLinearColor(.13f, .16f, .19f);
    Target->InitCustomFormat(960, 720, PF_B8G8R8A8, false);
    Target->UpdateResourceImmediate(true);
    Capture->TextureTarget = Target;
    Capture->bCaptureEveryFrame = Capture->bCaptureOnMovement = false;
    Capture->CaptureSource = SCS_FinalColorLDR;
    Capture->ProjectionType = ECameraProjectionMode::Orthographic;
    Capture->OrthoWidth = 252;
    Capture->PostProcessSettings.bOverride_AutoExposureBias = true;
    Capture->PostProcessSettings.AutoExposureBias = 0;
    const FVector At = Player.GetActorLocation() + FVector(0, 0, 13);
    const FVector View = Player.GetActorRotation().RotateVector(FVector(bFront ? 275 : -275, 162, 50));
    Camera->SetActorLocationAndRotation(At + View, (-View).Rotation());
    World.SendAllEndOfFrameUpdates();
    for (int32 I = 0; I < 4; ++I)
    {
        Capture->CaptureScene();
        FlushRenderingCommands();
    }
    TArray<FColor> Pixels;
    const bool bRead = Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
    TArray64<uint8> Bytes;
    if (bRead) FImageUtils::PNGCompressImageArray(960, 720, Pixels, Bytes);
    const FString Folder = FPaths::ProjectDir() / TEXT("Saved/TradeDelivery/Fit");
    IFileManager::Get().MakeDirectory(*Folder, true);
    Camera->Destroy();
    return bRead && FFileHelper::SaveArrayToFile(Bytes, *(Folder / Filename));
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICTradeDeliveryFitCheck,"IC.OpenWorld.TradeDeliveryFit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICTradeDeliveryFitCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    F.Player->DispatchBeginPlay();
    F.Player->ApplyPreset(0);

    auto* QuestService = F.GI->GetSubsystem<UICQuestSubsystem>();
    auto* FixtureDefinitions = NewObject<UICDefinitionSubsystem>(F.GI);
    auto* Catalog = NewObject<UICDefinitionCatalog>(F.GI);
    auto* QuestRows = NewObject<UDataTable>(Catalog);
    QuestRows->RowStruct = FICQuestRow::StaticStruct();
    auto* RewardRows = NewObject<UDataTable>(Catalog);
    RewardRows->RowStruct = FICRewardRow::StaticStruct();
    AddTradeFixtureTable(*Catalog, EICDefinitionType::Quest, QuestRows);
    AddTradeFixtureTable(*Catalog, EICDefinitionType::Reward, RewardRows);

    FICRewardRow Reward;
    Reward.ID = TEXT("RWD_TRADE_TEST");
    Reward.Gold = 75;
    RewardRows->AddRow(Reward.ID, Reward);
    FICQuestRow Trade;
    Trade.ID = TEXT("QST_TRADE_TEST");
    Trade.OfferNPCID = TEXT("NPC_R01_101");
    Trade.TurnInNPCID = TEXT("NPC_R01_003");
    Trade.RewardID = Reward.ID;
    Trade.bRepeatable = true;
    Trade.TradeCargo = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(
        TEXT("/Game/IsekaiClass/Items/Meshy/TradeDelivery/SM_ClothJige.SM_ClothJige")));
    auto& Handoff = Trade.ObjectiveGroups.AddDefaulted_GetRef().Objectives.AddDefaulted_GetRef();
    Handoff.ObjectiveID = TEXT("Handoff");
    Handoff.Type = EICQuestObjectiveType::DeliverCargo;
    Handoff.Target.Type = EICDefinitionType::NPC;
    Handoff.Target.ID = Trade.TurnInNPCID;
    QuestRows->AddRow(Trade.ID, Trade);
    FICQuestRow Normal;
    Normal.ID = TEXT("QST_PREVIOUS_TEST");
    QuestRows->AddRow(Normal.ID, Normal);
    FixtureDefinitions->ConfigureCatalog(Catalog);
    QuestService->ConfigureServices(FixtureDefinitions, F.State, F.GI->GetSubsystem<UICTimeSubsystem>());

    TestTrue(TEXT("Existing quest starts before accepting cargo"), QuestService->AcceptQuest(Normal.ID));
    TestTrue(TEXT("Fixture selects the normal quest rather than the auto-started tutorial"), QuestService->StartQuest(Normal.ID));
    auto State = F.State->ExportState();
    State.Quests.FindChecked(Normal.ID).Objectives.Add(TEXT("PreviousProgress"), 2);
    TestTrue(TEXT("Previous quest snapshot is valid"), F.State->RestoreState(State));
    TestFalse(TEXT("Cannot take cargo remotely"), QuestService->AcceptQuest(Trade.ID));
    TestFalse(TEXT("A different NPC cannot hand out the cargo"), QuestService->AcceptQuestFromNPC(Trade.ID, Trade.TurnInNPCID));
    TestTrue(TEXT("Pickup from offer NPC equips the pack"), QuestService->AcceptQuestFromNPC(Trade.ID, Trade.OfferNPCID));
    TestFalse(TEXT("Other quests cannot release the travel lock"), QuestService->StartQuest(Normal.ID));
    TestEqual(TEXT("Accepted cargo route is active"), QuestService->GetActiveTradeQuest(), Trade.ID);
    TestFalse(TEXT("Pack mount has no physical collision"), F.Player->TradePack->IsCollisionEnabled());
    if (!TestNotNull(TEXT("Meshy pack is attached"), F.Player->TradePack->GetStaticMesh().Get())) return false;

    FString Reason;
    TestFalse(TEXT("Warp execution refuses cargo before any cost or movement"),
        F.Player->PartyWarp->WarpParty(TEXT("WRP_OW_01_HOME"), 50, Reason));
    TestFalse(TEXT("Recovery cannot shortcut a delivery"), F.Player->PartyWarp->RecoverToHome(Reason));
    TestFalse(TEXT("Different NPC cannot take the cargo"), QuestService->TurnInQuest(Trade.ID, Trade.OfferNPCID));
    TestEqual(TEXT("Failed action grants no reward and spends no travel fee"), F.State->ExportState().Gold, 2000);
    auto CarryingSave = F.State->ExportState();
    TestTrue(TEXT("A carry-in-progress save loads"), F.State->RestoreState(CarryingSave));
    TestEqual(TEXT("Loaded save keeps delivery active"), QuestService->GetActiveTradeQuest(), Trade.ID);
    TestFalse(TEXT("A restored active delivery shows its cargo"), F.Player->TradePack->bHiddenInGame);

    if (!GUsingNullRHI)
    {
        for (const auto Direction : {FRotator(-35, 110, 0), FRotator(-42, -35, 0), FRotator(-60, 175, 0)})
        {
            auto* Light = F.World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, Direction);
            Light->GetComponent()->SetMobility(EComponentMobility::Movable);
            Light->GetComponent()->SetIntensity(1.7f);
            Light->GetComponent()->SetCastShadows(false);
        }
    }
    for (int32 Preset = 0; Preset < 2; ++Preset)
    {
        F.Player->ApplyPreset(Preset);
        auto* Body = F.Player->GetMesh();
        auto* Pack = F.Player->TradePack.Get();
        if (!TestTrue(TEXT("Both VRoid presets have a valid attachment bone"), Pack->GetAttachParent() == Body
            && Body->GetBoneIndex(Pack->GetAttachSocketName()) != INDEX_NONE)) return false;
        const FTransform Mount = Pack->GetRelativeTransform();
        const auto* Profile = F.Player->AnimationProfile.Get();
        if (!TestNotNull(TEXT("Actual player motion profile loads"), Profile)) return false;
        const auto& Unarmed = Profile->Unarmed;
        UAnimSequence* Walk = nullptr;
        UAnimSequence* Run = Unarmed.Sprint;
        float LowestSpeed = BIG_NUMBER;
        float HighestSpeed = 0;
        UAnimSequence* Fastest = nullptr;
        if (Unarmed.Locomotion)
            for (const auto& Sample : Unarmed.Locomotion->GetBlendSamples())
            {
                const float Speed = Sample.SampleValue.Size();
                if (Speed > .01f && Sample.Animation)
                {
                    if (Speed < LowestSpeed) { LowestSpeed = Speed; Walk = Sample.Animation; }
                    if (Speed > HighestSpeed) { HighestSpeed = Speed; Fastest = Sample.Animation; }
                }
            }
        UAnimSequence* Motions[] = {Walk, Run ? Run : Fastest, Unarmed.JumpStart ? Unarmed.JumpStart : Unarmed.Jump};
        const TCHAR* Labels[] = {TEXT("Walk"), TEXT("Run"), TEXT("Jump")};
        FAssetCompilingManager::Get().FinishAllCompilation();
        for (int32 Motion = 0; Motion < UE_ARRAY_COUNT(Motions); ++Motion)
        {
            auto* Clip = Motions[Motion];
            if (!TestNotNull(FString::Printf(TEXT("Player preset %d %s animation"), Preset, Labels[Motion]), Clip)) continue;
            Body->PlayAnimation(Clip, false);
            for (int32 Frame = 1; Frame <= 18; ++Frame)
            {
                F.Player->SetActorLocation(FVector(Frame * 30, 0, Motion == 2 ? 45 : 0));
                Body->SetPosition((Frame / 19.f) * Clip->GetPlayLength(), false);
                Body->TickAnimation(0.f, false);
                Body->RefreshBoneTransforms();
                Body->UpdateChildTransforms();
                const FTransform Bone = Body->GetSocketTransform(Pack->GetAttachSocketName());
                TestTrue(TEXT("Pack stays fixed to the chest through motion samples"),
                    Pack->GetComponentTransform().GetRelativeTransform(Bone).Equals(Mount, .025));
                if (Frame == 10)
                {
                    TestTrue(TEXT("Render actual motion pose"), CaptureCargoFit(*F.World, *F.Player,
                        FString::Printf(TEXT("%s_%s.png"), Preset ? TEXT("Female") : TEXT("Male"), Labels[Motion])));
                    if (Motion == 0)
                        TestTrue(TEXT("Render the pack from the front"), CaptureCargoFit(*F.World, *F.Player,
                            Preset ? TEXT("Female_Front.png") : TEXT("Male_Front.png"), true));
                }
            }
        }
    }
    TestTrue(TEXT("Receiving NPC can complete the delivery"), QuestService->TurnInQuest(Trade.ID, Trade.TurnInNPCID));
    TestFalse(TEXT("A repeat click never pays twice"), QuestService->TurnInQuest(Trade.ID, Trade.TurnInNPCID));
    TestEqual(TEXT("Delivery releases cargo lock"), QuestService->GetActiveTradeQuest(), NAME_None);
    TestTrue(TEXT("Delivery clears the visible pack"), F.Player->TradePack->bHiddenInGame);
    const auto Delivered = F.State->ExportState();
    TestEqual(TEXT("Reward is paid exactly once"), Delivered.Gold, 2075);
    TestEqual(TEXT("Paused quest retains its progress"), Delivered.Quests.FindChecked(Normal.ID).Objectives.FindRef(TEXT("PreviousProgress")), 2);
    TestTrue(TEXT("Paused quest resumes after delivery"), Delivered.Quests.FindChecked(Normal.ID).bStarted);
    TestTrue(TEXT("A repeatable delivery can be started again"), QuestService->AcceptQuestFromNPC(Trade.ID, Trade.OfferNPCID));
    TestTrue(TEXT("Abandoning clears the cargo"), QuestService->AbandonQuest(Trade.ID));
    TestEqual(TEXT("Abandoning does not grant another reward"), F.State->ExportState().Gold, 2075);
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICEditableGameScreensCheck,"IC.UI.EditableGameScreens",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICEditableGameScreensCheck::RunTest(const FString&)
{
    FOpenWorldUIFixture F;
    auto* Atlas=UICAtlasMapView::Create(F.PC);
    if(TestNotNull(TEXT("Atlas runtime loads the WBP"),Atlas))
    {
        auto Snapshot=F.State->ExportState();
        Snapshot.UnlockedWarps.Add(TEXT("WRP_ATLAS_R01"));
        TestTrue(TEXT("Prepare a discovered region"),F.State->RestoreState(Snapshot));
        Atlas->Configure();
        auto* Back=Cast<UButton>(Atlas->GetWidgetFromName(TEXT("AtlasBackButton")));
        const auto* Map=Cast<UICAtlasMapCanvas>(Atlas->GetWidgetFromName(TEXT("AtlasMapCanvas")));
        TestTrue(TEXT("The authored atlas canvas has both map textures"),Map&&Map->Terrain&&Map->DiscoveryMask);
        if(TestNotNull(TEXT("The WBP supplies the back button"),Back))
        {
            Atlas->HandleNavigation(EKeys::Right);
            Atlas->HandleNavigation(EKeys::Enter);
            TestEqual(TEXT("The atlas zooms into the discovered region"),Atlas->SelectedRegion(),FName(TEXT("R01")));
            TestEqual(TEXT("The WBP back button appears when zoomed"),Back->GetVisibility(),ESlateVisibility::Visible);
            Back->OnClicked.Broadcast();
            TestEqual(TEXT("The WBP back button returns to the full map"),Atlas->SelectedRegion(),NAME_None);
            TestEqual(TEXT("The back button hides on the full map"),Back->GetVisibility(),ESlateVisibility::Collapsed);
        }
        if(!GUsingNullRHI)
        {
            FWidgetRenderer Renderer(true,true);
            const FVector2D Size(640,360);
            const auto Slate=Atlas->TakeWidget();
            auto* Target=Renderer.DrawWidget(Slate,Size);
            if(TestNotNull(TEXT("Atlas renders into a target"),Target))
            {
                Renderer.DrawWidget(Target,Slate,Size,.1f);
                FlushRenderingCommands();
                TArray<FColor> Pixels;
                TestTrue(TEXT("The authored canvas actually draws the map"),
                    Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels)&&
                    Pixels.ContainsByPredicate([](FColor Pixel){return Pixel.R>20&&Pixel.G>20;}));
            }
        }
    }

    auto* HouseClass=LoadClass<UICPlayerHouseWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerHouse.WBP_IC_PlayerHouse_C"));
    auto* House=HouseClass?CreateWidget<UICPlayerHouseWidget>(F.PC,HouseClass):nullptr;
    if(TestNotNull(TEXT("Construction opening uses its saved WBP"),House))
    {
        House->Configure(nullptr);
        const auto* First=Cast<UTextBlock>(House->GetWidgetFromName(TEXT("HouseCatalogCaption0")));
        const auto* Page=Cast<UTextBlock>(House->GetWidgetFromName(TEXT("HouseCatalogPageLabel")));
        auto* Next=Cast<UButton>(House->GetWidgetFromName(TEXT("HouseCatalogNext")));
        TestTrue(TEXT("Catalog cards display real construction entries"),First&&!First->GetText().IsEmpty());
        if(TestTrue(TEXT("Catalog contains more than one page"),Page&&Next&&Next->GetIsEnabled()))
        {
            const FText Before=Page->GetText();
            Next->OnClicked.Broadcast();
            TestFalse(TEXT("Catalog paging is bound to the authored button"),Page->GetText().EqualTo(Before));
        }
        auto* Lights=Cast<UButton>(House->GetWidgetFromName(TEXT("HouseCategory2")));
        const auto* LightMounts=House->GetWidgetFromName(TEXT("HouseLightMountRow"));
        if(TestTrue(TEXT("Lighting category controls are present"),Lights&&LightMounts))
        {
            Lights->OnClicked.Broadcast();
            TestEqual(TEXT("Lighting filters are shown by the authored category button"),
                LightMounts->GetVisibility(),ESlateVisibility::Visible);
        }
    }

    auto* HUD=F.HUD();
    auto* Menu=HUD?Cast<UICGameMenuWidget>(HUD->GetWidgetFromName(TEXT("GameMenu"))):nullptr;
    if(TestNotNull(TEXT("Game menu is available"),Menu))
    {
        TestTrue(TEXT("Mastery can be opened"),Menu->SelectTab(TEXT("Mastery")));
        const auto* Rows=Cast<UVerticalBox>(Menu->GetWidgetFromName(TEXT("MasteryList")));
        const auto* Row=Rows?Cast<UUserWidget>(Rows->GetChildAt(0)):nullptr;
        TestTrue(TEXT("Mastery uses an authored row populated from the table"),
            Row&&Row->GetClass()->GetName()==TEXT("WBP_IC_MasteryRow_C")&&Row->GetWidgetFromName(TEXT("MasteryProgress")));
    }
    return !HasAnyErrors();
}
#endif
