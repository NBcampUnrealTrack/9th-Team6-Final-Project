#include "Life/Production/ICGatheringSubsystem.h"
#include "Life/World/ICLifeActor.h"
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

namespace
{
const FKey FishingKeys[] = {EKeys::W, EKeys::D, EKeys::S, EKeys::A};
const TCHAR* FishingDirections[] = {TEXT("↑  W"), TEXT("→  D"), TEXT("↓  S"), TEXT("←  A")};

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
        if(!Row->FishingRodItemID.IsNone()&&Player->GetInventory()->CountItem(Row->FishingRodItemID)<1){Player->ShowLocalized(NSLOCTEXT("ICFishing","NeedRod","낚싯대가 필요합니다."));return false;}
        ProductionID=Row->ProductionID;Activity=EICLifeActivity::Fishing;
        DirectionsTotal = FMath::Clamp(Row->DirectionCount,0,12);
        DirectionSeconds = FMath::Max(.5f,Row->DirectionSeconds);
    }
    else return false;
    const auto* Production=ProductionID.IsNone()?nullptr:Definitions->Find<FICProductionRow>(ProductionID,Result);
    if(Production)for(const auto& Tool:Production->Tools)if(Player->GetInventory()->CountItem(Tool.ItemID)<Tool.Count)return false;
    Duration = Production && FMath::IsFinite(Production->DurationPlaySeconds) && Production->DurationPlaySeconds > 0
        ? Production->DurationPlaySeconds : Activity==EICLifeActivity::Fishing?20.:Activity==EICLifeActivity::Planting?2.:5.;
    if(Character&&Character->LifeActions&&!Character->LifeActions->BeginWork(Activity,Production,Resource))return false;
    if(FishingLanding)
    {
        Character->SetActorRotation((*FishingLanding-Character->GetActorLocation()).GetSafeNormal2D().Rotation());
        if(!Character->LifeActions->AttachFishingLine(Resource,*FishingLanding)){Character->LifeActions->EndWork();return false;}
    }
    PendingCrop=CropID;
    ActiveResource = Resource; Controller = Player; GatheringPawn = Player->GetPawn();
    GatheringDefinition = Resource->DefinitionID; GatheringPoint = Resource->PointKey();
    StartLocation = GatheringPawn->GetActorLocation(); StartedAt = Clock->GetClock().PlaySecond;
    bAwaitingFishingLanding = FishingLanding != nullptr;
    if (DirectionsTotal > 0)
    {
        bSavedMouseCursor = Player->bShowMouseCursor;
        Player->bShowMouseCursor = true;
    }
    if (auto* GatheringCharacter = Cast<ACharacter>(GatheringPawn.Get())) GatheringCharacter->GetCharacterMovement()->StopMovementImmediately();
    UClass* WidgetType = ProgressWidgetClass ? ProgressWidgetClass.Get() : UICGatherProgressWidget::StaticClass();
    ProgressWidget = CreateWidget<UICGatherProgressWidget>(Player, WidgetType);
    if (ProgressWidget)
    {
        ProgressWidget->SetGatherProgress(bAwaitingFishingLanding
            ? FText::FromStringTable(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.ST_IC_UI"),TEXT("FishingCasting"))
            : Resource->GetInteractionText(), 0);
        if(Activity==EICLifeActivity::Fishing)
            if(auto* Hint=Cast<UTextBlock>(ProgressWidget->GetWidgetFromName(TEXT("TXT_GatherCancel"))))
                Hint->SetText(Player->IsUsingGamepad() ? NSLOCTEXT("ICFishing","PadCancel","이동 / X  낚시 취소")
                    : NSLOCTEXT("ICFishing","KeyCancel","이동 / F / ESC  낚시 취소"));
        ProgressWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
        ProgressWidget->AddToViewport(20);
    }
    return true;
}

void UICGatheringSubsystem::CancelGather()
{
    if (DirectionsTotal > 0 && Controller.IsValid()) Controller->bShowMouseCursor = bSavedMouseCursor;
    DirectionsRemaining = DirectionsTotal = 0;
    DirectionIndex = INDEX_NONE;
    bAwaitingFishingLanding = false;
    PendingFishingCatch.Reset();
    if(auto* Player=Cast<AICPlayerCharacter>(GatheringPawn.Get());Player&&Player->LifeActions)Player->LifeActions->EndWork();
    if (ProgressWidget) ProgressWidget->RemoveFromParent();
    ProgressWidget = nullptr; ActiveResource.Reset(); Controller.Reset(); GatheringPawn.Reset();PendingCrop=NAME_None;
}

float UICGatheringSubsystem::GetProgress() const
{
    if (!IsGathering() || bAwaitingFishingLanding) return 0;
    const double Now=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond;
    if (PendingFishingCatch) return FMath::Clamp((Now-ReelStartedAt)/ReelDuration,0.,1.);
    const double Elapsed = Now - StartedAt;
    return static_cast<float>(FMath::Clamp(Elapsed / Duration, 0., 1.));
}

void UICGatheringSubsystem::Tick(float DeltaTime)
{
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
                ProgressWidget->SetGatherProgress(FText::FromStringTable(
                    TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.ST_IC_UI"),TEXT("FishingReeling")),Progress);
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
                ProgressWidget->SetGatherProgress(FText::Format(
                    NSLOCTEXT("ICFishing","DirectionHint","{0}   {1}/{2}"),
                    FText::FromString(FishingDirections[DirectionIndex]),
                    FText::AsNumber(DirectionsTotal-DirectionsRemaining+1),FText::AsNumber(DirectionsTotal)),
                    FMath::Clamp((DirectionEndsAt-Now)/DirectionSeconds,0.,1.));
            return;
        }
        if (ProgressWidget)
            ProgressWidget->SetGatherProgress(NSLOCTEXT("ICFishing","WaitingBite","입질을 기다리는 중"),GetProgress());
        return;
    }
    const float Progress = GetProgress();
    if (ProgressWidget)
        ProgressWidget->SetGatherProgress(bFishing
            ? NSLOCTEXT("ICFishing","WaitingBite","입질을 기다리는 중")
            : ActiveResource->GetInteractionText(), Progress);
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
    FICFishingCatch Catch;
    if (!Resource || !Player || !Character || !Character->LifeActions ||
        !Resource->SelectFishingCatch(*Player,Catch) || !Catch.Receipt.IsValid())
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
    PendingFishingCatch=Catch;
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
    CancelGather(); // Clear first: completion events cannot commit the same action twice.
    FText Failure;
    if (Resource && Player && !Resource->CompletePlayerAction(Player,Crop,Failure) && !Failure.IsEmpty()) Player->ShowLocalized(Failure);
}

void UICGatheringSubsystem::NextFishingDirection(double Now)
{
    DirectionIndex = FMath::RandRange(0,UE_ARRAY_COUNT(FishingKeys)-1);
    DirectionEndsAt = Now + DirectionSeconds;
}

bool UICGatheringSubsystem::HandleFishingKey(const FKey& Key,bool Pressed)
{
    if (!IsGathering() || DirectionsTotal <= 0) return false;
    for (int32 Index=0;Index<UE_ARRAY_COUNT(FishingKeys);++Index)
    {
        if (Key != FishingKeys[Index]) continue;
        if (Pressed && DirectionIndex != INDEX_NONE)
        {
            if (DirectionIndex != Index)
            {
                if (Controller.IsValid())
                    Controller->ShowLocalized(NSLOCTEXT("ICFishing","WrongDirection","반대쪽으로 줄이 풀렸습니다."));
                CancelGather();
            }
            else if (--DirectionsRemaining == 0) BeginFishingReel();
            else NextFishingDirection(GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond);
        }
        return true;
    }
    return false;
}

void UICGatheringSubsystem::OnDamaged(AActor* Victim, float Amount)
{ if (Amount > 0 && Victim == GatheringPawn.Get()) CancelGather(); }

bool UICGatheringSubsystem::IsTickable() const
{ return !IsTemplate() && (ActiveResource.IsValid() || ProgressWidget != nullptr); }

TStatId UICGatheringSubsystem::GetStatId() const
{ RETURN_QUICK_DECLARE_CYCLE_STAT(UICGatheringSubsystem, STATGROUP_Tickables); }
