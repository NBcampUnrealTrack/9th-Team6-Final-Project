// 채집의 작업 시간, 중단 조건, 보상과 자원 재생을 관리합니다.
// 작업을 시작한 즉시 보상하는 대신 성공적으로 끝났을 때 산출물과 재생 상태를 기록합니다.

#include "Life/Production/ICGatheringSubsystem.h"
#include "Life/Production/ICAtlasAchievementLibrary.h"
#include "Life/Production/ICBuiltInTools.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Life/Production/ICLifeSkillBonuses.h"
#include "Life/World/ICLifeActor.h"
#include "Life/World/ICRanchAnimal.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Gameplay/ICGatherProgressWidget.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Life/World/ICFishingLine.h"
#include "Data/Rows/Life/ICFishRow.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Components/TextBlock.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "UI/Framework/ICText.h"
#include "Audio/ICBGMSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace
{
const FKey FishingKeys[] = {EKeys::W, EKeys::D, EKeys::S, EKeys::A};

bool IsInCombatForGathering(const AICPlayerController& Player, const AICPlayerCharacter* Character)
{
    const auto* AbilitySystem = Character ? Character->GetICAbilitySystem() : nullptr;
    return Player.bInCombat || (AbilitySystem && AbilitySystem->HasRecentCombat());
}
}

void UICGatheringSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Collection.InitializeDependency<UICDefinitionSubsystem>();
    Collection.InitializeDependency<UICTimeSubsystem>();
    auto* State = Collection.InitializeDependency<UICWorldStateSubsystem>();
    State->OnWorldRestored.AddUniqueDynamic(this, &ThisClass::CancelGather);
    State->OnCombatDamageReceived.AddUniqueDynamic(this, &ThisClass::OnDamaged);
    // Preload once so pressing F does not synchronously load the WBP.
    ProgressWidgetClass = LoadClass<UICGatherProgressWidget>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_GatherProgress.WBP_IC_GatherProgress_C"));
    const FString Folder = TEXT("/Game/IsekaiClass/Audio/SampleAudio/Strategy_Game_Sound_Pack/wav/Strategy_Game/");
    const auto LoadWorkSound = [&Folder](const TCHAR* Name)
    {
        return LoadObject<USoundBase>(nullptr, *(Folder + Name + TEXT(".") + Name));
    };
    WorkSounds.Add(EICLifeActivity::Mining, LoadWorkSound(TEXT("Ore_Harvest-002")));
    WorkSounds.Add(EICLifeActivity::Woodcutting, LoadWorkSound(TEXT("Axe_Hit_Tree-002")));
    WorkSounds.Add(EICLifeActivity::Gathering, LoadWorkSound(TEXT("Leaf_Break_Rip-002")));
}

void UICGatheringSubsystem::Deinitialize()
{
    CancelGather();
    if (auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>())
    {
        State->OnWorldRestored.RemoveDynamic(this, &ThisClass::CancelGather);
        State->OnCombatDamageReceived.RemoveDynamic(this, &ThisClass::OnDamaged);
    }
    ProgressWidgetClass = nullptr;
    Super::Deinitialize();
}

bool UICGatheringSubsystem::StartGather(AICLifeActor* Resource, AICPlayerController* Player)
{return Resource&&Resource->LifeType!=EICDefinitionType::FishingPoint&&StartAction(Resource,Player,NAME_None);}
bool UICGatheringSubsystem::StartRanchHarvest(AICRanchAnimal* Animal,AICPlayerController* Player)
{
    if(IsGathering() || !IsValid(Animal) || !IsValid(Player) || !Player->CanHandleGameplayInput()
        || Animal->GetWorld()!=Player->GetWorld() || Animal->IsHidden() || Animal->IsSlaughtering()) return false;
    auto* Character=Cast<AICPlayerCharacter>(Player->GetPawn());
    if(!Character || !Character->LifeActions || IsInCombatForGathering(*Player,Character)
        || FVector::DistSquared(Character->GetActorLocation(),Animal->GetActorLocation())>FMath::Square(300.f)) return false;
    auto* GI=GetGameInstance();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    auto* Clock=GI->GetSubsystem<UICTimeSubsystem>();FICDefinitionResult Result;
    const auto* Row=GI->GetSubsystem<UICDefinitionSubsystem>()->Find<FICRanchingRow>(Animal->DefinitionID,Result);
    if(!Row || !Clock->IsRunning() || !State->FlushParticipants())return false;
    auto Preview=State->ExportState();const auto* Vitals=Preview.Characters.Find(UICWorldStateSubsystem::PlayerId());
    double Cost=Row->SPCost,WorkDuration=Row->HarvestSeconds;
    GI->GetSubsystem<UICLifeMasterySubsystem>()->ConsumeActionBonus(Preview,TEXT("ranch"),Clock->GetClock().PlaySecond,Cost,WorkDuration);
    if(!Vitals)return false;
    if(Vitals->SP<Cost){Player->ShowHungerBubble();Player->ShowLocalized(ICText::Get(TEXT("AtlasLifeNeedSP")));return false;}
    const FName HarvestKey(*(TEXT("Ranch.")+Animal->PointKey().ToString()));
    if(Preview.ResourceReadyAtGameMinute.FindRef(HarvestKey)>Clock->GetClock().GameMinute)return false;
    CancelGather();
    if(!Character->LifeActions->BeginWork(EICLifeActivity::Gathering,nullptr,Animal))return false;
    ActiveAnimal=Animal;Controller=Player;GatheringPawn=Character;
    GatheringDefinition=Animal->DefinitionID;GatheringPoint=Animal->PointKey();
    Duration=FMath::Max(.1f,Row->HarvestSeconds);StartedAt=Clock->GetClock().PlaySecond;
    StartLocation=Character->GetActorLocation();
    ProgressWidget = ProgressWidgetClass ? CreateWidget<UICGatherProgressWidget>(Player, ProgressWidgetClass) : nullptr;
    if(ProgressWidget){ProgressWidget->SetGatherProgress(ICText::Get(TEXT("RanchHarvestProgress")),0);ProgressWidget->SetVisibility(ESlateVisibility::HitTestInvisible);ProgressWidget->AddToPlayerScreen(20);}
    return true;
}
bool UICGatheringSubsystem::StartPlant(AICLifeActor* Plot,AICPlayerController* Player,FName CropID)
{
    if(!IsValid(Plot)||!IsValid(Player)||CropID.IsNone())return false;
    FText Failure;
    if(!Plot->CanPlantCrop(Player,CropID,Failure)){Player->ShowLocalized(Failure);return false;}
    return StartAction(Plot,Player,CropID);
}
bool UICGatheringSubsystem::StartFishing(AICLifeActor* Zone,AICPlayerController* Player,FVector Landing)
{return Zone&&Zone->LifeType==EICDefinitionType::FishingPoint&&StartAction(Zone,Player,NAME_None,&Landing);}
bool UICGatheringSubsystem::StartAction(AICLifeActor* Resource,AICPlayerController* Player,FName CropID,const FVector* FishingLanding)
{
    if(!IsGathering())CancelGather();
    if (IsGathering() || !IsValid(Resource) || !IsValid(Player) || !Player->CanHandleGameplayInput()
        || Resource->GetWorld() != Player->GetWorld()) return false;
    auto* Character=Cast<AICPlayerCharacter>(Player->GetPawn());
    if (Resource->LifeType == EICDefinitionType::Resource && IsInCombatForGathering(*Player, Character))
    {
        Player->ShowLocalized(NSLOCTEXT("ICGather", "CombatBlocked", "전투 중에는 채집하거나 채광할 수 없습니다."));
        return false;
    }
    if(FishingLanding)
    {
        const auto* ASC=Character?Character->GetICAbilitySystem():nullptr;
        // Enforce this at the action boundary, including Blueprint/direct callers.
        if(!ASC||!ASC->CanAcceptInteractionInput()||IsInCombatForGathering(*Player, Character)
            ||Character->IsSwitchingWeapon()||Player->bInDialogue||Player->bInEvent)
        {
            Player->ShowLocalized(NSLOCTEXT("ICFishing","BusyCast","전투 또는 다른 행동 중에는 낚시할 수 없습니다."));
            return false;
        }
        if(!Character||!Character->LifeActions||!Resource->ContainsFishingLanding(*FishingLanding)
            ||FVector::DistSquared(*FishingLanding,Character->GetActorLocation())>FMath::Square(Character->LifeActions->FishingCastRangeCm))return false;
    }
    else if(FVector::DistSquared(Resource->GetActorLocation(),Player->GetPawn()->GetActorLocation())>FMath::Square(300.f))return false;
    auto* GI = GetGameInstance();
    auto* Definitions = GI->GetSubsystem<UICDefinitionSubsystem>();
    auto* Clock = GI->GetSubsystem<UICTimeSubsystem>();
    FICDefinitionResult Result;
    if(!Clock->IsRunning())return false;
    FName ProductionID;EICLifeActivity Activity=EICLifeActivity::Gathering;
    if(Resource->LifeType==EICDefinitionType::Resource)
    {const auto* Row=Definitions->Find<FICResourceRow>(Resource->DefinitionID,Result);if(!Row||Row->Yields.IsEmpty()||!Resource->IsResourceAvailable())return false;ProductionID=Row->ProductionID;Activity=Row->Activity;}
    else if(Resource->LifeType==EICDefinitionType::Crop)
    {
        const auto* Row=Definitions->Find<FICCropRow>(CropID.IsNone()?Resource->DefinitionID:CropID,Result);if(!Row)return false;
        if(CropID.IsNone()){if(!Resource->IsHarvestable())return false;ProductionID=Row->HarvestProductionID;Activity=EICLifeActivity::Harvesting;}
        else
        {
            const auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
            if(!Resource->bPlantingPlot||State->HasCropAt(Resource->PointKey())||Player->GetInventory()->CountItem(Row->SeedItemID)<1)return false;
            ProductionID=Row->PlantingProductionID;Activity=EICLifeActivity::Planting;
        }
    }
    else if(Resource->LifeType==EICDefinitionType::FishingPoint)
    {
        const auto* Row=Definitions->Find<FICFishingPointRow>(Resource->DefinitionID,Result);if(!Row||Row->FishSelections.IsEmpty())return false;
        const double Minute = Clock->GetClock().GameMinute;
        if (!Row->IsOpen(Minute) || !Row->FishSelections.ContainsByPredicate(
            [Minute](const FICFishingSelectionEntry& Entry) { return Entry.ActiveWeight(Minute) > 0; }))
        {
            Player->ShowLocalized(NSLOCTEXT("ICFishing","ClosedFishingPoint","지금은 이곳에서 물고기가 활동하지 않는 시간입니다."));
            return false;
        }
        // The rod is an always-available action prop, not a bag item.
        ProductionID=Row->ProductionID;Activity=EICLifeActivity::Fishing;
        DirectionsTotal = FMath::Clamp(Row->DirectionCount,0,12);
        DirectionSeconds = FMath::Max(.5f,Row->DirectionSeconds);
    }
    else return false;
    const auto* Production=ProductionID.IsNone()?nullptr:Definitions->Find<FICProductionRow>(ProductionID,Result);
    if(Production)for(const auto& Tool:Production->Tools)if(!ICBuiltInTools::IsTool(Tool.ItemID)&&Player->GetInventory()->CountItem(Tool.ItemID)<Tool.Count)return false;
    Duration = Production && FMath::IsFinite(Production->DurationPlaySeconds) && Production->DurationPlaySeconds > 0
        ? Production->DurationPlaySeconds : Activity==EICLifeActivity::Fishing?20.:Activity==EICLifeActivity::Planting?2.:5.;
    if(Production&&Activity!=EICLifeActivity::Fishing)
    {
        auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();if(!State->FlushParticipants())return false;
        auto Preview=State->ExportState();double Cost=Production->SPCost,WorkDuration=Duration;
        const FName Track=Activity==EICLifeActivity::Mining?TEXT("mine"):Activity==EICLifeActivity::Woodcutting?TEXT("wood"):(Activity==EICLifeActivity::Planting||Activity==EICLifeActivity::Harvesting)?TEXT("farm"):TEXT("gather");
        GI->GetSubsystem<UICLifeMasterySubsystem>()->ConsumeActionBonus(Preview,Track,Clock->GetClock().PlaySecond,Cost,WorkDuration);
        Duration=WorkDuration*FICLifeSkillBonuses::Resolve(Preview,Definitions,Clock->GetClock().PlaySecond).WorkDuration(Track);
        const auto* Vitals=Preview.Characters.Find(UICWorldStateSubsystem::PlayerId());
        if(!Vitals)return false;
        if(Vitals->SP<Cost){Player->ShowHungerBubble();Player->ShowLocalized(ICText::Get(TEXT("AtlasLifeNeedSP")));return false;}
    }
    TOptional<FICFishingCatch> Selected;
    if(Activity==EICLifeActivity::Fishing)
    {
        FICFishingCatch Catch;if(!Resource->SelectFishingCatch(*Player,Catch))return false;
        Selected=Catch;
        if(const auto* Fish=Definitions->Find<FICFishRow>(Catch.FishID,Result))
        {
            const auto Snapshot=GI->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
            const auto* Vitals=Snapshot.Characters.Find(UICWorldStateSubsystem::PlayerId());
            if(!Vitals)return false;
            if(Vitals->SP<Fish->CatchSPCost){Player->ShowHungerBubble();Player->ShowLocalized(ICText::Get(TEXT("AtlasFishingNeedSP")));return false;}
            Duration=FMath::Max(.1,Fish->CatchPlaySeconds);
        }
    }
    if(Character&&Character->LifeActions&&!Character->LifeActions->BeginWork(Activity,Production,Resource))return false;
    if(FishingLanding)
    {
        Character->SetActorRotation((*FishingLanding-Character->GetActorLocation()).GetSafeNormal2D().Rotation());
        if(!Character->LifeActions->AttachFishingLine(Resource,*FishingLanding)){Character->LifeActions->EndWork();return false;}
    }
    PendingCrop=CropID;
    SelectedFishingCatch=Selected;bPerfectFishing=DirectionsTotal>0;
    ActiveResource = Resource; Controller = Player; GatheringPawn = Player->GetPawn();
    GatheringDefinition = Resource->DefinitionID; GatheringPoint = Resource->PointKey();
    StartLocation = GatheringPawn->GetActorLocation(); StartedAt = Clock->GetClock().PlaySecond;
    if (Resource->LifeType == EICDefinitionType::Resource)
    {
        ActiveWorkSound = WorkSounds.FindRef(Activity);
        WorkSoundInterval = Activity == EICLifeActivity::Gathering ? 0. : 1.05;
        NextWorkSoundAt = StartedAt + (WorkSoundInterval > 0. ? FMath::Min(.46, Duration * .5) : Duration);
    }
    bAwaitingFishingLanding = FishingLanding != nullptr;
    if (DirectionsTotal > 0)
    {
        bSavedMouseCursor = Player->bShowMouseCursor;
        Player->bShowMouseCursor = true;
    }
    if (auto* GatheringCharacter = Cast<ACharacter>(GatheringPawn.Get())) GatheringCharacter->GetCharacterMovement()->StopMovementImmediately();
    ProgressWidget = ProgressWidgetClass ? CreateWidget<UICGatherProgressWidget>(Player, ProgressWidgetClass) : nullptr;
    if (ProgressWidget)
    {
        if(Activity==EICLifeActivity::Fishing)
        {
            ProgressWidget->SetFishingProgress(ICText::Get(bAwaitingFishingLanding ? TEXT("FishingCasting") : TEXT("FishingWaiting")), 0.f);
            if(auto* Hint=Cast<UTextBlock>(ProgressWidget->GetWidgetFromName(TEXT("TXT_GatherCancel"))))
                Hint->SetText(ICText::Get(Player->IsUsingGamepad() ? TEXT("FishingCancelPad") : TEXT("FishingCancelKeyboard")));
        }
        else ProgressWidget->SetGatherProgress(Resource->GetInteractionText(), 0.f);
        ProgressWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
        ProgressWidget->AddToPlayerScreen(20);
    }
    return true;
}

void UICGatheringSubsystem::CancelGather()
{
    if(SelectedFishingCatch.IsSet()&&!SelectedFishingCatch->FishID.IsNone())
    {
        auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
        if(State&&!State->ExportState().CompletedTransactionIDs.Contains(SelectedFishingCatch->Receipt))
        {auto E=UICAtlasAchievementLibrary::Make(SelectedFishingCatch->Receipt,TEXT("fish_caught"),SelectedFishingCatch->FishID,NAME_None,0,0,SelectedFishingCatch->SelectedAtGameMinute);E.bSuccess=false;UICAtlasAchievementLibrary::ReportEvent(this,E);}
    }
    if (DirectionsTotal > 0 && Controller.IsValid()) Controller->bShowMouseCursor = bSavedMouseCursor;
    DirectionsRemaining = DirectionsTotal = 0;
    DirectionIndex = INDEX_NONE;
    bAwaitingFishingLanding = false;
    PendingFishingCatch.Reset();
    ActiveWorkSound = nullptr;
    SelectedFishingCatch.Reset();bPerfectFishing=false;
    const bool KeepRod=ActiveResource.IsValid() && ActiveResource->LifeType==EICDefinitionType::FishingPoint;
    if(auto* Player=Cast<AICPlayerCharacter>(GatheringPawn.Get());Player&&Player->LifeActions)Player->LifeActions->EndWork(KeepRod);
    if (ProgressWidget) ProgressWidget->RemoveFromParent();
    ProgressWidget = nullptr; ActiveResource.Reset(); ActiveAnimal.Reset(); Controller.Reset(); GatheringPawn.Reset();PendingCrop=NAME_None;
}

float UICGatheringSubsystem::GetProgress() const
{
    if (!IsGathering() || bAwaitingFishingLanding) return 0;
    const double Now=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond;
    if (PendingFishingCatch) return FMath::Clamp((Now-ReelStartedAt)/ReelDuration,0.,1.);
    const double Elapsed = Now - StartedAt;
    return static_cast<float>(FMath::Clamp(Elapsed / Duration, 0., 1.));
}

// 플레이 중인 작업의 시간과 중단 조건을 확인합니다.
// 아직 끝나지 않았으면 진행만 갱신하고, 완료됐을 때에만 보상과 자원의 재사용 상태를 처리합니다.
void UICGatheringSubsystem::Tick(float DeltaTime)
{
    if(ActiveAnimal.IsValid())
    {
        auto* Animal=ActiveAnimal.Get();auto* Player=Controller.Get();auto* Character=Cast<AICPlayerCharacter>(GatheringPawn.Get());
        if(!Player || !Character || !Player->CanHandleGameplayInput() || Player->GetPawn()!=Character
            || Animal->GetWorld()!=GetWorld() || Animal->IsHidden() || Animal->IsSlaughtering()
            || Animal->DefinitionID!=GatheringDefinition || Animal->PointKey()!=GatheringPoint
            || IsInCombatForGathering(*Player,Character) || !Character->LifeActions || !Character->LifeActions->IsWorking()
            || FVector::DistSquared(StartLocation,Character->GetActorLocation())>FMath::Square(15.f)
            || FVector::DistSquared(Animal->GetActorLocation(),Character->GetActorLocation())>FMath::Square(300.f))
        {CancelGather();return;}
        const float Progress=GetProgress();
        if(ProgressWidget)ProgressWidget->SetGatherProgress(ICText::Get(TEXT("RanchHarvestProgress")),Progress);
        if(Progress>=1.f){CancelGather();Animal->CompleteHarvest(Player);}
        return;
    }
    if (!Controller.IsValid() || !ActiveResource.IsValid() || !GatheringPawn.IsValid()
        || !Controller->CanHandleGameplayInput() || Controller->GetPawn() != GatheringPawn.Get()
        || ActiveResource->GetWorld() != GetWorld() || ActiveResource->DefinitionID != GatheringDefinition
        || ActiveResource->PointKey() != GatheringPoint
        || FVector::DistSquared(StartLocation, GatheringPawn->GetActorLocation()) > FMath::Square(15.f)
        || (ActiveResource->LifeType!=EICDefinitionType::FishingPoint&&FVector::DistSquared(ActiveResource->GetActorLocation(), GatheringPawn->GetActorLocation()) > FMath::Square(300.f)))
    { CancelGather(); return; }
    const auto* Character=Cast<AICPlayerCharacter>(GatheringPawn.Get());
    if (ActiveResource->LifeType == EICDefinitionType::Resource && IsInCombatForGathering(*Controller.Get(), Character))
    {
        CancelGather();
        return;
    }
    const bool bFishing=ActiveResource->LifeType==EICDefinitionType::FishingPoint;
    if(bFishing)
    {
        const auto* ASC=Character?Character->GetICAbilitySystem():nullptr;
        if(!ASC||!ASC->CanAcceptInteractionInput()||IsInCombatForGathering(*Controller.Get(), Character)
            ||Controller->bInDialogue||Controller->bInEvent
            ||!Character->LifeActions||!Character->LifeActions->IsWorking())
        {CancelGather();return;}
        auto* Line=Character->LifeActions->GetFishingLine();
        if(!IsValid(Line)){CancelGather();return;}
        if (PendingFishingCatch)
        {
            const float Progress=GetProgress();
            Line->SetReelProgress(Progress);
            if (ProgressWidget)
                ProgressWidget->SetFishingProgress(ICText::Get(TEXT("FishingReeling")),Progress);
            if (Progress>=1.f) CompleteFishingReel();
            return;
        }
        if (bAwaitingFishingLanding)
        {
            const double Now=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond;
            if (!Line->AdvanceCast(Now-StartedAt)) { CancelGather(); return; }
            if (!Line->HasLanded()) return;
            StartedAt+=Line->GetLandedAt();
            bAwaitingFishingLanding=false;
        }
        else if (!Line->HasValidLanding()) { CancelGather(); return; }
    }
    if (DirectionsTotal > 0)
    {
        const double Now = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond;
        if (DirectionIndex == INDEX_NONE && GetProgress() >= 1.f)
        {
            DirectionsRemaining = DirectionsTotal;
            NextFishingDirection(Now);
        }
        if (DirectionIndex != INDEX_NONE)
        {
            if (Now >= DirectionEndsAt)
            {
                Controller->ShowLocalized(NSLOCTEXT("ICFishing","LateDirection","물고기가 줄을 놓쳤습니다."));
                CancelGather();
                return;
            }
            if (ProgressWidget)
                ProgressWidget->SetFishingDirection(DirectionIndex, DirectionsTotal-DirectionsRemaining+1, DirectionsTotal,
                    FMath::Clamp((DirectionEndsAt-Now)/DirectionSeconds,0.,1.), Controller->IsUsingGamepad());
            return;
        }
        if (ProgressWidget)
            ProgressWidget->SetFishingProgress(ICText::Get(TEXT("FishingWaiting")),GetProgress());
        return;
    }
    const float Progress = GetProgress();
    if (ActiveWorkSound && WorkSoundInterval > 0. && Progress < 1.f)
    {
        const double Now = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond;
        if (Now >= NextWorkSoundAt)
        {
            if (UICBGMSubsystem::CanPlayEffects(GetWorld()))
                UGameplayStatics::PlaySoundAtLocation(ActiveResource.Get(), ActiveWorkSound, ActiveResource->GetActorLocation(), .82f);
            NextWorkSoundAt = Now + WorkSoundInterval;
        }
    }
    if (ProgressWidget)
    {
        if (bFishing) ProgressWidget->SetFishingProgress(ICText::Get(TEXT("FishingWaiting")), Progress);
        else ProgressWidget->SetGatherProgress(ActiveResource->GetInteractionText(), Progress);
    }
    if (Progress < 1) return;
    if (bFishing) BeginFishingReel();
    else FinishActiveAction();
}

void UICGatheringSubsystem::BeginFishingReel()
{
    if (PendingFishingCatch) return;
    auto* Resource=ActiveResource.Get();
    auto* Player=Controller.Get();
    auto* Character=Cast<AICPlayerCharacter>(GatheringPawn.Get());
    FICFishingCatch Catch=SelectedFishingCatch.Get(FICFishingCatch());
    if (!Resource || !Player || !Character || !Character->LifeActions || !Catch.Receipt.IsValid())
    {
        CancelGather();
        return;
    }
    FICDefinitionResult Result;
    const auto* Definitions=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    const auto* Fish=Catch.FishID.IsNone()?nullptr:Definitions->Find<FICFishRow>(Catch.FishID,Result);
    ReelDuration=Character->LifeActions->BeginFishingReel(Fish);
    if (ReelDuration<=0.f)
    {
        CancelGather();
        return;
    }
    Catch.bPerfect=bPerfectFishing;PendingFishingCatch=Catch;
    DirectionIndex=INDEX_NONE;
    ReelStartedAt=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond;
}

void UICGatheringSubsystem::CompleteFishingReel()
{
    auto* Resource=ActiveResource.Get();
    auto* Player=Controller.Get();
    const FICFishingCatch Catch=PendingFishingCatch.GetValue();
    CancelGather();
    FText Failure;
    if (Resource && Player && !Resource->GrantFishingCatch(Catch,Failure) && !Failure.IsEmpty())
        Player->ShowLocalized(Failure);
}

void UICGatheringSubsystem::FinishActiveAction()
{
    auto* Resource = ActiveResource.Get(); auto* Player = Controller.Get();const FName Crop=PendingCrop;
    auto* CompletionSound = WorkSoundInterval == 0. ? ActiveWorkSound.Get() : nullptr;
    CancelGather(); // Clear first: completion events cannot commit the same action twice.
    if (!Resource || !Player) return;
    FText Failure;
    if (Resource->CompletePlayerAction(Player, Crop, Failure))
    {
        if (CompletionSound && UICBGMSubsystem::CanPlayEffects(GetWorld()))
            UGameplayStatics::PlaySoundAtLocation(Resource, CompletionSound, Resource->GetActorLocation(), .8f);
    }
    else if (!Failure.IsEmpty())
    {
        if (Failure.EqualTo(ICText::Get(TEXT("AtlasLifeNeedSP"))) || Failure.EqualTo(ICText::Get(TEXT("AtlasFishingNeedSP"))))
            Player->ShowHungerBubble();
        Player->ShowLocalized(Failure);
    }
}

void UICGatheringSubsystem::NextFishingDirection(double Now)
{
    DirectionIndex = FMath::RandRange(0,UE_ARRAY_COUNT(FishingKeys)-1);
    DirectionEndsAt = Now + DirectionSeconds;
}

bool UICGatheringSubsystem::HandleFishingKey(const FKey& Key,bool Pressed)
{
    if (!IsGathering() || DirectionsTotal <= 0) return false;
    const FKey DirectionsOnPad[] = {EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_DPad_Down,EKeys::Gamepad_DPad_Left};
    for (int32 Index=0;Index<UE_ARRAY_COUNT(FishingKeys);++Index)
    {
        if (Key != FishingKeys[Index] && Key != DirectionsOnPad[Index]) continue;
        if (Pressed && DirectionIndex != INDEX_NONE)
        {
            if (DirectionIndex != Index)
            {
                if (Controller.IsValid())
                    Controller->ShowLocalized(NSLOCTEXT("ICFishing","WrongDirection","반대쪽으로 줄이 풀렸습니다."));
                CancelGather();
            }
            else
            {
                const double Now=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond;
                bPerfectFishing&=(DirectionEndsAt-Now)>=DirectionSeconds*.5;
                if(--DirectionsRemaining==0)BeginFishingReel();else NextFishingDirection(Now);
            }
        }
        return true;
    }
    return false;
}

void UICGatheringSubsystem::OnDamaged(AActor* Victim, float Amount)
{ if (Amount > 0 && Victim == GatheringPawn.Get()) CancelGather(); }

bool UICGatheringSubsystem::IsTickable() const
{ return !IsTemplate() && (IsGathering() || ProgressWidget != nullptr); }

TStatId UICGatheringSubsystem::GetStatId() const
{ RETURN_QUICK_DECLARE_CYCLE_STAT(UICGatheringSubsystem, STATGROUP_Tickables); }
