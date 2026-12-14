// 낚싯대 장착, 캐스팅과 회수 중 상호작용을 검증합니다.
// 플레이어 입력과 실제 수역을 연결해 낚시 시작·종료 및 예외 상황을 검사합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Widgets/SOverlay.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "NPC/Character/ICNPCBase.h"
#include "Life/World/ICLifeActor.h"
#include "Life/World/ICFishingLine.h"
#include "Life/World/ICFishingWaterArea.h"
#include "Life/Production/ICGatheringSubsystem.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Life/ICFishRow.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "InputMappingContext.h"
#include "Inventory/Actors/ICChestPresentationComponent.h"
#include "NPC/World/ICNPCContainerActor.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "UI/Dialogue/ICNPCDialogueWidget.h"
#include "UI/Framework/ICInputPresentation.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/ICGameplayTags.h"

namespace ICFishingChecks
{
struct FSession
{
    UGameInstance* GI=NewObject<UGameInstance>(GEngine);UWorld* World;
    AICPlayerController* PC;AICPlayerCharacter* Pawn;UICTimeSubsystem* Clock;UICGatheringSubsystem* Gather;
    FSession()
    {
        GI->InitializeStandalone();World=GI->GetWorld();auto& Context=*GEngine->GetWorldContextFromWorld(World);
        auto* Viewport=NewObject<UGameViewportClient>(GEngine);Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);
        PRAGMA_DISABLE_DEPRECATION_WARNINGS
        Viewport->SetViewportOverlayWidget(nullptr,SNew(SOverlay));
        PRAGMA_ENABLE_DEPRECATION_WARNINGS
        World->InitializeActorsForPlay(FURL(),false);
        PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
        Pawn=World->SpawnActor<AICPlayerCharacter>();Pawn->EnableCombat(true,true);PC->Possess(Pawn);PC->bCreated=true;PC->Menu.Empty();
        FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("낚시 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
        FICCharacterState PlayerState;PlayerState.CharacterId=UICWorldStateSubsystem::PlayerId();PlayerState.Kind=EICCharacterKind::Player;
        Initial.Characters.Add(PlayerState.CharacterId,PlayerState);
        auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();State->RestoreState(Initial);Pawn->InitializeState(PlayerState.CharacterId);Pawn->Inventory->BindWorldState(State);
        Clock=GI->GetSubsystem<UICTimeSubsystem>();Clock->SetRunning(true);Clock->SetMenuPaused(false);Gather=GI->GetSubsystem<UICGatheringSubsystem>();
        Pawn->Camera->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    }
    ~FSession(){Gather->CancelGather();Pawn->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);}
    int32 FishCount() const{int32 N=0;for(int32 I=1;I<=10;++I)N+=Pawn->Inventory->CountItem(FName(*FString::Printf(TEXT("ITM_R01_FISH_%02d"),I)));return N;}
    void Step(double Seconds){Clock->AdvanceClock(Seconds,false);Gather->Tick(Seconds);}
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFishingLandingCheck,"IC.Life.Fishing.AimedLineAndTwentySecondCatch",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICFishingLandingCheck::RunTest(const FString&)
{
    ICFishingChecks::FSession F;FICDefinitionResult R;
    const auto* Point=F.GI->GetSubsystem<UICDefinitionSubsystem>()->Find<FICFishingPointRow>(TEXT("FPT_R01_RANDOM_001"),R);
    if(!TestNotNull(TEXT("Random fishing DT exists"),Point))return false;
    auto* Zone=F.World->SpawnActor<AICLifeActor>(Point->PointActorClass.LoadSynchronous(),FVector(600,0,60),FRotator::ZeroRotator);
    FVector Landing,Normal;Zone->GetFishingSurface(Landing,Normal);
    const FVector CameraPosition(-250,0,280);F.Pawn->Camera->SetWorldLocationAndRotation(CameraPosition,(Landing-CameraPosition).Rotation());
    F.PC->SetControlRotation(FRotator::ZeroRotator);
    FVector Resolved;TestEqual(TEXT("Screen center ray finds water surface"),F.Pawn->LifeActions->ResolveFishingCast(Resolved),Zone);
    TestTrue(TEXT("Resolved float lies inside the zone"),Zone->ContainsFishingLanding(Resolved));
    TestFalse(TEXT("Direct actor interaction cannot bypass aiming"),Zone->TryInteract(F.PC));TestFalse(TEXT("Generic gather cannot bypass aimed fishing"),F.Gather->StartGather(Zone,F.PC));
    TestFalse(TEXT("A float outside the water cannot start fishing"),F.Gather->StartFishing(Zone,F.PC,Landing+FVector(2000,0,0)));
    auto* IMC=LoadObject<UInputMappingContext>(nullptr,TEXT("/Game/IsekaiClass/Input/Contexts/IMC_Gameplay.IMC_Gameplay"));bool HasInteract = false;
    if (IMC) for (const auto& Mapping : IMC->GetMappings())
        if (Mapping.Action && Mapping.Action->GetName() == TEXT("IA_Interact")) HasInteract |= Mapping.Key == EKeys::F;
    TestTrue(TEXT("Fishing uses the authored F interaction"), HasInteract);
    F.PC->HandleInputCommand(EICInputCommand::Fishing,0);
    TestFalse(TEXT("Retired fishing command cannot cast"), F.Gather->IsGathering());
    F.PC->HandleInputCommand(EICInputCommand::Interact,0);
    if(!TestTrue(TEXT("F starts a long cast farther than F interaction distance"),F.Gather->IsGathering()))return false;
    auto* Line=F.Pawn->LifeActions->GetFishingLine();
    if (!TestTrue(TEXT("Rod and float are valid during the cast"),Line&&Line->HasValidLanding())) return false;
    F.Step(.1);
    TestFalse(TEXT("The float starts above the water"),Line->HasLanded());
    TestEqual(TEXT("Bite progress is zero during the cast"),F.Gather->GetProgress(),0.f);
    F.Step(5.);
    if (!TestTrue(TEXT("The float reaches the water"),F.Gather->IsGathering()&&Line->HasLanded())) return false;
    F.Step(19.9+Line->GetLandedAt()-5.1);
    TestEqual(TEXT("No reward before twenty seconds on the water"),F.FishCount(),0);
    TestTrue(TEXT("Fishing remains active"),F.Gather->IsGathering());
    F.Step(.11);
    if (!TestTrue(TEXT("The completed wait starts reeling"),Line->IsReeling())) return false;
    auto* Hooked=Line->HookedFishMesh.Get();
    if (!TestTrue(TEXT("The fish appears on the line"),Hooked&&Hooked->GetSkeletalMeshAsset())) return false;
    auto* Species=Hooked->GetSkeletalMeshAsset();
    Line->Tick(0.f);
    const FVector Water=Line->FloatMesh->GetComponentLocation();
    F.Step(.6);
    Line->Tick(0.f);
    TestTrue(TEXT("The float lifts the fish out of the water"),Line->FloatMesh->GetComponentLocation().Z>Water.Z+45.);
    TestEqual(TEXT("Reeling has to finish before the item is granted"),F.FishCount(),0);
    F.Step(1.2);
    TestEqual(TEXT("One fish is awarded after reeling"),F.FishCount(),1);
    bool bMatchingReward=false;
    for (const auto& Entry : Point->FishSelections)
    {
        const auto* Fish=F.GI->GetSubsystem<UICDefinitionSubsystem>()->Find<FICFishRow>(Entry.FishID,R);
        if (Fish && Fish->SkeletalMesh.LoadSynchronous()==Species && F.Pawn->Inventory->CountItem(Fish->ItemID)>0)
            bMatchingReward=true;
    }
    TestTrue(TEXT("The rewarded fish matches the hooked species"),bMatchingReward);
    TestFalse(TEXT("Gauge closes on completion"),F.Gather->IsGathering());
    TestNull(TEXT("Rod line is removed on completion"),F.Pawn->LifeActions->GetFishingLine());
    F.PC->HandleInputCommand(EICInputCommand::Interact,0);TestTrue(TEXT("No cooldown: F immediately starts next cast"),F.Gather->IsGathering());
    F.Step(5);F.PC->HandleInputCommand(EICInputCommand::Interact,0);F.Step(25);
    TestFalse(TEXT("Second F cancels rather than restarting"),F.Gather->IsGathering());TestEqual(TEXT("Canceled cast grants no fish"),F.FishCount(),1);
    F.PC->HandleInputCommand(EICInputCommand::Interact,0);Zone->SetActorLocation(Zone->GetActorLocation()+FVector(2000,0,0));F.Step(20);
    TestEqual(TEXT("A float that loses its zone cannot grant a catch"),F.FishCount(),1);
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFishingStateCheck,"IC.Life.Fishing.StateGatesAndCleanup",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICFishingStateCheck::RunTest(const FString&)
{
    ICFishingChecks::FSession F;FICDefinitionResult R;
    const auto* Definitions=F.GI->GetSubsystem<UICDefinitionSubsystem>();
    const auto* Point=Definitions->Find<FICFishingPointRow>(TEXT("FPT_WATER_R01_A"),R);
    if(!TestNotNull(TEXT("Fishing definition"),Point))return false;
    auto* Zone=F.World->SpawnActor<AICFishingWaterArea>(Point->PointActorClass.LoadSynchronous(),FVector(600,0,60),FRotator::ZeroRotator);
    if(!TestNotNull(TEXT("Fishing zone"),Zone))return false;
    Zone->DefinitionID=Point->ID;
    auto& Patch=Zone->Patches.AddDefaulted_GetRef();
    Patch.Outline={{450,-150},{750,-150},{750,150},{450,150}};
    Patch.SurfaceHeight=60.;
    Patch.bClipToLandscape=false;
    const auto FishCount=[&]()
    {
        int32 Count=0;
        for(const auto& Selection:Point->FishSelections)
            if(const auto* Fish=Definitions->Find<FICFishRow>(Selection.FishID,R))
                Count+=F.Pawn->Inventory->CountItem(Fish->ItemID);
        return Count;
    };
    FVector Landing,Normal;Zone->GetFishingSurface(Landing,Normal);
    auto* ASC=F.Pawn->GetICAbilitySystem();
    ASC->SetLooseGameplayTagCount(ICTags::Staggered,1);
    TestFalse(TEXT("Direct call cannot bypass stagger"),F.Gather->StartFishing(Zone,F.PC,Landing));
    ASC->SetLooseGameplayTagCount(ICTags::Staggered,0);
    ASC->MarkCombat();
    TestFalse(TEXT("Direct call cannot bypass recent combat"),F.Gather->StartFishing(Zone,F.PC,Landing));
    ASC->ResetExecutionForLoad();
    if(!TestTrue(TEXT("Fishing starts when ready"),F.Gather->StartFishing(Zone,F.PC,Landing)))return false;
    ASC->MarkCombat();F.Step(.1);F.Step(20);
    TestFalse(TEXT("Combat cancels before reward"),F.Gather->IsGathering());
    TestFalse(TEXT("Work state is released"),F.Pawn->LifeActions->IsWorking());
    TestNull(TEXT("Fishing line is removed"),F.Pawn->LifeActions->GetFishingLine());
    TestEqual(TEXT("Interrupted cast gives no reward"),FishCount(),0);
    ASC->ResetExecutionForLoad();
    if(!TestTrue(TEXT("Can restart after cleanup"),F.Gather->StartFishing(Zone,F.PC,Landing)))return false;
    F.GI->GetSubsystem<UICWorldStateSubsystem>()->OnCombatDamageReceived.Broadcast(F.Pawn,1.f);
    TestFalse(TEXT("Damage cancels immediately"),F.Gather->IsGathering());
    TestNull(TEXT("Damage removes line"),F.Pawn->LifeActions->GetFishingLine());
    if(!TestTrue(TEXT("Restart before death check"),F.Gather->StartFishing(Zone,F.PC,Landing)))return false;
    ASC->ChangeResource(TEXT("HP"),-100000);F.Step(20);
    TestFalse(TEXT("Zero HP cancels without waiting for controller death flag"),F.Gather->IsGathering());
    TestEqual(TEXT("Death gives no reward"),FishCount(),0);
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICHiddenFishingRegionsCheck,"IC.Life.Fishing.HiddenAndMultipleRegions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICHiddenFishingRegionsCheck::RunTest(const FString&)
{
    ICFishingChecks::FSession F;
    auto* Zone=F.World->SpawnActor<AICLifeActor>();Zone->LifeType=EICDefinitionType::FishingPoint;Zone->DefinitionID=TEXT("FPT_R01_RANDOM_001");
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    Zone->VisualMesh->SetStaticMesh(Plane);Zone->VisualMesh->SetWorldLocation(FVector(600,-500,60));Zone->VisualMesh->SetWorldScale3D(FVector(3,3,1));
    auto* Extra=NewObject<UStaticMeshComponent>(Zone);Zone->AddInstanceComponent(Extra);Extra->SetStaticMesh(Plane);Extra->SetCollisionEnabled(ECollisionEnabled::NoCollision);Extra->RegisterComponent();Extra->AttachToComponent(Zone->Shape,FAttachmentTransformRules::KeepWorldTransform);Extra->SetWorldLocation(FVector(700,500,60));Extra->SetWorldScale3D(FVector(3,3,1));
    Zone->SetActorHiddenInGame(true);Zone->SetActorEnableCollision(false);
    const FVector Target(700,500,60),Camera(-250,0,280);
    F.Pawn->Camera->SetWorldLocationAndRotation(Camera,(Target-Camera).Rotation());
    FVector Landing;TestEqual(TEXT("Hidden actor's second mesh is a usable fishing region"),F.Pawn->LifeActions->ResolveFishingCast(Landing),Zone);
    TestTrue(TEXT("A float is accepted in the added mesh"),Zone->ContainsFishingLanding(Target));
    TestFalse(TEXT("Space between separated meshes is not a fishing region"),Zone->ContainsFishingLanding(FVector(650,0,60)));
    // A visible surface exactly at the float should not count as an intervening wall.
    auto* Water=F.World->SpawnActor<AActor>();auto* WaterBox=NewObject<UBoxComponent>(Water);Water->AddInstanceComponent(WaterBox);Water->SetRootComponent(WaterBox);WaterBox->SetBoxExtent(FVector(100,100,5));WaterBox->SetCollisionResponseToAllChannels(ECR_Block);WaterBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);WaterBox->RegisterComponent();Water->SetActorLocation(Target-FVector(0,0,5));
    TestEqual(TEXT("The landing surface itself does not block a cast"),F.Pawn->LifeActions->ResolveFishingCast(Landing),Zone);
    Water->SetActorLocation(Target);
    TestEqual(TEXT("A shallow cast tolerates water five centimetres above the zone"),F.Pawn->LifeActions->ResolveFishingCast(Landing),Zone);
    TestTrue(TEXT("The float uses the real water height"),FMath::IsNearlyEqual(Landing.Z,Target.Z+5.f,.1f));
    F.PC->HandleInputCommand(EICInputCommand::Interact,0);TestTrue(TEXT("F starts fishing on the hidden additional region"),F.Gather->IsGathering());
    auto* Line=F.Pawn->LifeActions->GetFishingLine();
    if(TestNotNull(TEXT("Shallow shore cast owns a fishing line"),Line))TestTrue(TEXT("Line float rests on real water"),Line->GetLandingPoint().Equals(Landing,.1f));
    F.Step(25);F.Step(1.8);
    TestEqual(TEXT("Hidden additional region grants the normal catch"),F.FishCount(),1);
    Water->SetActorLocation((Camera+Target)*.5);WaterBox->SetBoxExtent(FVector(80,80,200));
    TestNull(TEXT("A real obstacle before the float still blocks casting"),F.Pawn->LifeActions->ResolveFishingCast(Landing));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFishingWaterAreaCheck, "IC.Life.Fishing.SurveyedWaterAndLava",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICFishingWaterAreaCheck::RunTest(const FString&)
{
    ICFishingChecks::FSession F;
    const FTransform Transform = FTransform::Identity;
    auto* Area = F.World->SpawnActorDeferred<AICFishingWaterArea>(AICFishingWaterArea::StaticClass(), Transform);
    Area->DefinitionID = TEXT("FPT_WATER_R17_A");
    FICFishingWaterPatch Patch;
    Patch.Outline = {{-200,-200}, {200,-200}, {200,200}, {-200,200}};
    Patch.SurfaceHeight = 50;
    Patch.bClipToLandscape = false;
    Area->Patches = {Patch, Patch};
    Area->FinishSpawning(Transform);
    if (!Area->HasActorBegunPlay()) Area->DispatchBeginPlay();

    TestTrue(TEXT("Lava area does not need catch weights to apply damage"), Area->IsActorTickEnabled());
    TestFalse(TEXT("The new area has no active catch table"), Area->HasCatchTable());
    FVector Landing;
    TestTrue(TEXT("Cast crosses the authored surface"), Area->ResolveFishingLanding({0,0,250}, {0,0,-1}, Landing));
    TestEqual(TEXT("Cast lands at the authored height"), Landing.Z, 50.0);
    TestFalse(TEXT("An adjacent dry position is outside the water"), Area->ContainsFishingLanding({201,0,50}));

    auto* Ability = F.Pawn->GetICAbilitySystem();
    const float Before = Ability->Capture().HP;
    const double HalfHeight = F.Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    F.Pawn->SetActorLocation({0,0,HalfHeight+100});
    Area->Tick(0.01f);
    F.Pawn->SetActorLocation({350,0,HalfHeight+45});
    Area->Tick(0.01f);
    TestEqual(TEXT("A player above or beside lava takes no damage"), Ability->Capture().HP, Before);
    F.Pawn->SetActorLocation({0,0,HalfHeight+45});
    Area->Tick(0.01f);
    Area->Tick(0.02f);
    TestEqual(TEXT("Overlapping lava surfaces deal a single 1000 HP per second"), Ability->Capture().HP, Before-30.f);

    FICFishingSelectionEntry NightFish;
    NightFish.Weight = 7;
    NightFish.OpensAtMinute = 1200;
    NightFish.ClosesAtMinute = 240;
    TestEqual(TEXT("Overnight species contributes its weight before midnight"), NightFish.ActiveWeight(1300), 7.0);
    TestEqual(TEXT("Overnight species contributes its weight after midnight"), NightFish.ActiveWeight(120), 7.0);
    TestEqual(TEXT("Overnight species has zero weight outside its hours"), NightFish.ActiveWeight(600), 0.0);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPlacedFishingRegionsCheck,"IC.Life.Fishing.PlacedOpenWorldRegions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPlacedFishingRegionsCheck::RunTest(const FString&)
{
    auto* World=GEditor?GEditor->GetEditorWorldContext().World():nullptr;
    if(!World||World->GetName()!=TEXT("L_OpenWorld")){AddInfo(TEXT("Open L_OpenWorld to validate its placed fishing areas."));return true;}
    TestFalse(TEXT("Current open world supports Actor Foliage painting"),World->IsPartitionedWorld());
    int32 Zones=0,Regions=0;
    for(TActorIterator<AICLifeActor> It(World);It;++It)
    {
        if(It->LifeType!=EICDefinitionType::FishingPoint)continue;++Zones;
        const int32 BeforeRegions=Regions;
        TInlineComponentArray<UStaticMeshComponent*> Meshes;It->GetComponents(Meshes);
        for(auto* Mesh:Meshes)
        {
            if(Mesh==It->Shape||!Mesh->GetStaticMesh())continue;++Regions;
            const auto Bounds=Mesh->GetStaticMesh()->GetBoundingBox();
            FVector Local=Bounds.GetCenter();Local.Z=Bounds.Max.Z;
            const FVector Point=Mesh->GetComponentTransform().TransformPosition(Local);
            const FVector Camera=Point+Mesh->GetUpVector()*450+FVector(-600,-200,0);FVector Landing;
            TestTrue(FString::Printf(TEXT("Placed mesh %s accepts its surface, including hidden actors"),*Mesh->GetName()),It->ContainsFishingLanding(Point));
            TestTrue(FString::Printf(TEXT("Placed mesh %s is reached by aimed casting"),*Mesh->GetName()),It->ResolveFishingLanding(Camera,(Point-Camera).GetSafeNormal(),Landing));
        }
        TestTrue(FString::Printf(TEXT("Fishing actor %s has a usable water region"),*It->GetName()),Regions>BeforeRegions);
    }
    TestTrue(TEXT("Saved open world has a fishing actor"),Zones>0);
    AddInfo(FString::Printf(TEXT("Validated all %d water regions across %d placed fishing actors."),Regions,Zones));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNPCInteractionCameraCheck,"IC.UI.DialogueFaceCamera",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICNPCInteractionCameraCheck::RunTest(const FString&)
{
    ICFishingChecks::FSession F;auto* NPC=F.World->SpawnActor<AICNPCBase>(FVector(250,0,96),FRotator(0,180,0));
    F.PC->SetViewTarget(F.Pawn);const FTransform Before=F.Pawn->GetActorTransform();const FRotator Rotation=F.PC->GetControlRotation();
    F.PC->BeginNPCDialogueCamera(NPC);auto* Camera=Cast<ACameraActor>(F.PC->GetViewTarget());
    TestTrue(TEXT("Player cannot occlude NPC face in the owning view"),F.PC->HiddenActors.Contains(F.Pawn));
    if(TestNotNull(TEXT("NPC interaction uses a dedicated face camera"),Camera))
    {
        TestTrue(TEXT("Camera is close enough to see the face"),FVector::Distance(Camera->GetActorLocation(),NPC->GetActorLocation())<260.f);
        TestTrue(TEXT("Camera is in front of NPC"),FVector::DotProduct(Camera->GetActorLocation()-NPC->GetActorLocation(),NPC->GetActorForwardVector())>0);
        TestEqual(TEXT("Portrait framing FOV"),Camera->GetCameraComponent()->FieldOfView,40.f);
        if(F.PC->PlayerCameraManager)
        {
            TestTrue(TEXT("Camera cache updates immediately even when dialogue has paused world ticks"),F.PC->PlayerCameraManager->GetCameraLocation().Equals(Camera->GetActorLocation(),.1));
            TestEqual(TEXT("Rendered camera FOV updates immediately"),F.PC->PlayerCameraManager->GetFOVAngle(),40.f);
        }
    }
    F.PC->Menu=TEXT("Dialogue");F.PC->SetMenu(TEXT(""));
    TestFalse(TEXT("Player visibility restores after dialogue"),F.PC->HiddenActors.Contains(F.Pawn));
    TestEqual(TEXT("Dialogue close restores previous gameplay view"),F.PC->GetViewTarget(),static_cast<AActor*>(F.Pawn));
    TestTrue(TEXT("Player transform is preserved"),Before.Equals(F.Pawn->GetActorTransform()));TestTrue(TEXT("Look direction is preserved"),Rotation.Equals(F.PC->GetControlRotation()));
    F.PC->BeginNPCDialogueCamera(NPC);F.PC->Menu=TEXT("Dialogue");F.PC->SetMenu(TEXT("Inventory"));
    TestEqual(TEXT("Switching menu also restores camera"),F.PC->GetViewTarget(),static_cast<AActor*>(F.Pawn));
    F.PC->SetMenu(TEXT(""));F.PC->BeginNPCDialogueCamera(NPC);
    F.PC->DialogueScreen=CreateWidget<UICNPCDialogueWidget>(F.PC,LoadClass<UICNPCDialogueWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCDialogue.WBP_IC_NPCDialogue_C")));
    F.PC->Menu=TEXT("Dialogue");F.PC->bInDialogue=true;
    TestFalse(TEXT("Dialogue blocks player gameplay actions without pausing the world"),F.PC->CanHandleGameplayInput());
    TestFalse(TEXT("Dialogue never forwards W to character movement"),F.PC->ForwardDialogueMovementKey(EKeys::W,true));
    TestFalse(TEXT("Dialogue keeps the world running"),F.World->IsPaused());
    const FVector InitialCamera=F.PC->NPCDialogueCamera->GetActorLocation();NPC->SetActorLocation(NPC->GetActorLocation()+FVector(30,0,0));F.PC->UpdateNPCDialogue(.2f);
    TestFalse(TEXT("Live dialogue camera follows NPC instead of freezing a frame"),F.PC->NPCDialogueCamera->GetActorLocation().Equals(InitialCamera,.1));
    F.Pawn->SetActorLocation(NPC->GetActorLocation()+FVector(1000,0,0));F.PC->UpdateNPCDialogue(.2f);
    TestTrue(TEXT("Walking beyond DT distance closes dialogue"),F.PC->Menu.IsEmpty());TestEqual(TEXT("Distance close restores gameplay camera"),F.PC->GetViewTarget(),static_cast<AActor*>(F.Pawn));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFurnitureCollisionCheck,"IC.Life.Furniture.PlayerCollision",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICFurnitureCollisionCheck::RunTest(const FString&)
{
    ICFishingChecks::FSession F;
    auto* BedClass=LoadClass<AICLifeObjectActor>(nullptr,TEXT("/Game/IsekaiClass/NPC/Blueprints/Interaction/BP_IC_NPCBed.BP_IC_NPCBed_C"));
    auto* Bed=BedClass?F.World->SpawnActor<AICLifeObjectActor>(BedClass,FVector(5000,0,200),FRotator::ZeroRotator):nullptr;
    if(TestNotNull(TEXT("NPC bed WBP-independent interaction actor loads"),Bed))
    {
        TestEqual(TEXT("NPC bed blocks the player's capsule channel"),Bed->Shape->GetCollisionResponseToChannel(ECC_Pawn),ECR_Block);
        FHitResult Hit;const FVector Centre=Bed->Shape->Bounds.Origin;
        TestTrue(TEXT("Capsule sweep cannot pass through the NPC bed"),F.World->SweepSingleByChannel(Hit,Centre+FVector(400,0,0),Centre,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,88))&&Hit.GetActor()==Bed);
    }
    for(const auto* Path:{TEXT("/Game/IsekaiClass/Life/Home/Blueprints/BP_IC_PlayerStorage.BP_IC_PlayerStorage_C"),TEXT("/Game/IsekaiClass/NPC/Blueprints/Containers/BP_IC_NPCChest.BP_IC_NPCChest_C")})
    {
        auto* Type=LoadClass<AActor>(nullptr,Path);auto* Chest=Type?F.World->SpawnActor<AActor>(Type,FVector(8000,0,200),FRotator::ZeroRotator):nullptr;
        if(!TestNotNull(TEXT("Storage chest loads"),Chest))continue;
        auto* Hinge=Chest->FindComponentByClass<UICChestPresentationComponent>();if(!TestNotNull(TEXT("Chest owns animated lid"),Hinge))continue;
        auto* Lid=Hinge->Lid.Get();TestTrue(TEXT("Lid collision is enabled"),Lid->GetCollisionEnabled()!=ECollisionEnabled::NoCollision);
        FCollisionQueryParams Query;TInlineComponentArray<UPrimitiveComponent*> Parts;Chest->GetComponents(Parts);
        for(auto* Part:Parts)if(Part!=Lid)Query.AddIgnoredComponent(Part);
        for(int32 Open=0;Open<2;++Open)
        {
            Hinge->SetRelativeRotation(Open?Hinge->OpenRotation:FRotator::ZeroRotator);
            const FVector Centre=Lid->Bounds.Origin;FHitResult Hit;
            TestTrue(Open?TEXT("Open lid blocks player sweeps"):TEXT("Closed lid blocks player sweeps"),F.World->SweepSingleByChannel(Hit,Centre+FVector(0,0,200),Centre,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(8),Query)&&Hit.GetComponent()==Lid);
        }
        Chest->Destroy();
    }
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICResidentChestPickupCheck, "IC.Life.ResidentChest.PickupAndGlow",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICResidentChestPickupCheck::RunTest(const FString&)
{
    ICFishingChecks::FSession F;
    auto* Class = LoadClass<AICNPCContainerActor>(nullptr,
        TEXT("/Game/IsekaiClass/NPC/Blueprints/Containers/BP_IC_NPCChest.BP_IC_NPCChest_C"));
    if (!TestNotNull(TEXT("Load the placed chest class"), Class)) return false;
    auto* Chest = F.World->SpawnActor<AICNPCContainerActor>(Class, FVector(180, 0, 0), FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("Spawn the resident chest"), Chest)) return false;
    const FName Item(TEXT("ITM_R01_SEED_01"));
    Chest->ContainerID = TEXT("CHEST_PICKUP_TEST");
    Chest->OwnerNPCID = TEXT("NPC_R01_004");
    auto* State = F.PC->GetWorldState();
    if (!TestTrue(TEXT("Create the owner state"), State->EnsureCharacter(Chest->OwnerNPCID, EICCharacterKind::Recruitable))) return false;
    TestFalse(TEXT("Low affinity still blocks the chest"), Chest->CanAccessContainer(F.PC));
    TestTrue(TEXT("Set the required affinity"), State->SetAffinity(Chest->OwnerNPCID, 200));
    auto* Inventory = F.Pawn->Inventory.Get();
    auto Stock = State->GetInventorySnapshot();
    TestTrue(TEXT("Seed a real storage entry"), Inventory->AddItemToStorage(Stock, Chest->ContainerID, Item, 3));
    TestTrue(TEXT("Commit the initial stock"), State->CommitInventoryState(Stock));

    F.Pawn->SetActorLocation(FVector(0, 0, 96));
    F.Pawn->Camera->SetWorldLocationAndRotation(FVector(-100, 0, 145), FRotator(-15, 0, 0));
    F.PC->SetControlRotation(FRotator::ZeroRotator);
    F.PC->PlayerTick(.016f);
    const FString InteractHint = FString::Printf(TEXT("[%s]"), *ICInputPresentation::CommandLabel(F.PC, EICInputCommand::Interact).ToString());
    TestTrue(TEXT("Nearby chest gets the mapped interaction prompt"), F.PC->InteractionHint.Contains(InteractHint));
    TestNotNull(TEXT("The highlighted chest gets a surface overlay"), Chest->Shape->GetOverlayMaterial());
    F.PC->HandleInputCommand(EICInputCommand::Interact, 0);
    auto* Hinge = Chest->ChestPresentation.Get();
    Hinge->TickComponent(.1f, LEVELTICK_All, nullptr);
    TestTrue(TEXT("The original lid animates"), Hinge->GetOpenAmount() > 0.f);
    TestEqual(TEXT("Wait for the lid before collecting"), Inventory->CountItem(Item), 0);
    Hinge->TickComponent(.26f, LEVELTICK_All, nullptr);
    TestTrue(TEXT("Loot does not open an inventory menu"), F.PC->Menu.IsEmpty());
    TestEqual(TEXT("The stock goes into the bag"), Inventory->CountItem(Item), 3);
    Hinge->TickComponent(.36f, LEVELTICK_All, nullptr);
    TestEqual(TEXT("The lid closes automatically"), Hinge->GetOpenAmount(), 0.f);
    TestFalse(TEXT("An empty box cannot grant the same stock again"), Chest->CollectStock(F.PC));
    F.Pawn->SetActorLocation(FVector(-500, 0, 96));
    F.PC->PlayerTick(.016f);
    TestTrue(TEXT("The prompt disappears out of reach"), F.PC->InteractionHint.IsEmpty());
    TestNull(TEXT("The glow disappears out of reach"), Chest->Shape->GetOverlayMaterial());
    return !HasAnyErrors();
}
#endif
