// 보물상자를 열 수 있는 조건과 보상 지급을 처리합니다.
// 상자 ID로 받을 품목이나 레시피를 찾고 열린 상태를 보존해 중복 수령을 막습니다.

#include "World/ICTreasureChest.h"

#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "NiagaraComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "UI/Framework/ICText.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "World/State/ICWorldStateSubsystem.h"

AICTreasureChest::AICTreasureChest()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    LidHinge = CreateDefaultSubobject<USceneComponent>(TEXT("LidHinge"));
    LidHinge->SetupAttachment(Shape);
    Lid = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lid"));
    Lid->SetupAttachment(LidHinge);
    Lid->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shape->SetMobility(EComponentMobility::Movable);
    InteriorSparkles = CreateDefaultSubobject<UNiagaraComponent>(TEXT("InteriorSparkles"));
    InteriorSparkles->SetupAttachment(Shape);
    InteriorSparkles->SetAutoActivate(false);
    InteriorLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("InteriorLight"));
    InteriorLight->SetupAttachment(Shape);
    InteriorLight->SetIntensity(0.f);
    InteriorLight->SetAttenuationRadius(220.f);
    InteriorLight->SetCastShadows(false);
    Action = TEXT("TreasureChest");
    InteractionText = NSLOCTEXT("ICTreasure", "Open", "보물상자 열기");
}

TArray<FString> AICTreasureChest::GetChestIDOptions() const
{
    TArray<FString> Options;
    for (FName Region : ICAtlas::RegionIDs())
        for (FName ID : ICAtlas::ChestIDs(Region))
            if (!bRestrictChestType || ICAtlas::Chest(ID)->Type == ChestType) Options.Add(ID.ToString());
    return Options;
}

EICTreasureType AICTreasureChest::GetTreasureType() const
{
    const auto* Row = ICAtlas::Chest(ChestID);
    return Row ? Row->Type : ChestType;
}

void AICTreasureChest::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    ApplyLidPose();
    InteriorSparkles->SetRelativeLocation(GlowOffset);
    InteriorLight->SetRelativeLocation(GlowOffset);
    InteriorLight->SetLightColor(GlowColor);
    if (!bRestrictChestType)
        if (const auto* Row = ICAtlas::Chest(ChestID)) ChestType = Row->Type;
}

void AICTreasureChest::BeginPlay()
{
    Super::BeginPlay();
    // 낮은 보물상자는 보행 경로에 반영되지 않아 주민이 벽과 상자 사이에 갇힐 수 있습니다.
    // 주민 전용 채널만 통과시킵니다. 플레이어의 물리 충돌, 탐색 및 상호작용은 유지합니다.
    if (Shape) Shape->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
    if (auto* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr)
    {
        State->OnWorldRestored.AddUniqueDynamic(this, &ThisClass::RefreshCollectedVisibility);
        State->OnInventoryChanged.AddUniqueDynamic(this, &ThisClass::RefreshIfCollected);
    }
    RefreshCollectedVisibility();
}

void AICTreasureChest::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (auto* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr)
    {
        State->OnWorldRestored.RemoveDynamic(this, &ThisClass::RefreshCollectedVisibility);
        State->OnInventoryChanged.RemoveDynamic(this, &ThisClass::RefreshIfCollected);
    }
    Super::EndPlay(EndPlayReason);
}

bool AICTreasureChest::IsOpened() const
{
    const auto* State = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
    return State && State->HasOpenedTreasure(ChestID);
}

FText AICTreasureChest::GetInteractionText() const
{
    return IsOpened() || bOpening || ChestID.IsNone() ? FText::GetEmpty() : ICText::Get(TEXT("TreasureOpen"));
}

void AICTreasureChest::ApplyLidPose()
{
    LidHinge->SetRelativeLocation(HingeOffset);
    LidHinge->SetRelativeRotation(OpenRotation * FMath::InterpEaseInOut(0.f, 1.f, OpenAmount, 2.f));
    Lid->SetRelativeLocation(LidClosedOffset - HingeOffset);
}

void AICTreasureChest::ResetOpening()
{
    bOpening = false;
    OpeningPlayer.Reset();
    OpenAmount = 0.f;
    RevealElapsed = 0.f;
    InteriorSparkles->DeactivateImmediate();
    InteriorLight->SetIntensity(0.f);
    if (OpeningAudio) OpeningAudio->Stop();
    OpeningAudio = nullptr;
    SetActorTickEnabled(false);
    ApplyLidPose();
}

void AICTreasureChest::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Controller = OpeningPlayer.Get();
    const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
    if (!bOpening || !Controller || Controller->IsDead() || !Pawn || !Controller->Menu.IsEmpty()
        || IsOpened() || IsHidden() || FVector::DistSquared(Pawn->GetActorLocation(), GetActorLocation()) > FMath::Square(350.f))
    {
        ResetOpening();
        RefreshCollectedVisibility();
        return;
    }
    const float PreviousAmount = OpenAmount;
    OpenAmount = FMath::Min(1.f, OpenAmount + DeltaSeconds / FMath::Max(.1f, OpeningSeconds));
    ApplyLidPose();
    if (PreviousAmount < .55f && OpenAmount >= .55f) InteriorSparkles->Activate(true);
    InteriorLight->SetIntensity(OpenAmount * (1800.f + 250.f * FMath::Sin(RevealElapsed * 12.f)));
    if (PreviousAmount >= 1.f) RevealElapsed += DeltaSeconds;
    if (OpenAmount >= 1.f && RevealElapsed >= RevealSeconds)
    {
        bOpening = false;
        SetActorTickEnabled(false);
        // Re-read the current inventory at the award point. No stale reservation or partial reward.
        if (!GrantTreasure(Controller)) ResetOpening();
    }
}

void AICTreasureChest::RefreshIfCollected()
{
    // A mistakenly duplicated ChestID must disappear on all loaded copies after one award.
    // Unrelated inventory changes must not interrupt an opening chest.
    if (!bHiddenByCollection && IsOpened()) RefreshCollectedVisibility();
}

void AICTreasureChest::RefreshCollectedVisibility()
{
    ResetOpening();
    const bool bCollected = IsOpened();
    if (bCollected == bHiddenByCollection) return;
    if (bCollected)
    {
        bHiddenBeforeCollection = IsHidden();
        bCollisionBeforeCollection = GetActorEnableCollision();
    }
    bHiddenByCollection = bCollected;
    SetActorHiddenInGame(bCollected || bHiddenBeforeCollection);
    SetActorEnableCollision(!bCollected && bCollisionBeforeCollection);
}

bool AICTreasureChest::TryInteract_Implementation(AICPlayerController* Controller)
{
    auto* State = Controller ? Controller->GetWorldState() : nullptr;
    if (!State || !Controller->bCreated || bOpening || Controller->IsDead() || !Controller->GetPawn()
        || State->HasOpenedTreasure(ChestID)) return false;
    const auto* Row = ICAtlas::Chest(ChestID);
    const auto* Reward = Row ? ICAtlas::ChestReward(Row->RewardID) : nullptr;
    if (!Row || !Reward || !ICAtlas::Region(Row->RegionID) || (bRestrictChestType && Row->Type != ChestType))
    {
        Controller->ShowLocalized(ICText::Get(TEXT("TreasureInvalid")));
        return true;
    }

    if (!State->FlushParticipants()) return false;
    auto Preview = State->ExportState();
    auto* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    if (!FICRewardService::ApplyFixedReward(Preview, *Reward, Definitions))
    {
        Controller->ShowLocalized(ICText::Get(TEXT("TreasureBagFull")));
        return true;
    }
    OpeningPlayer = Controller;
    OpenAmount = 0.f;
    RevealElapsed = 0.f;
    bOpening = true;
    if (OpeningSound)
    {
        OpeningAudio = UGameplayStatics::SpawnSoundAttached(OpeningSound, Shape, NAME_None, FVector::ZeroVector,
            EAttachLocation::KeepRelativeOffset, true, .8f, 1.f);
        if (OpeningAudio)
        {
            FSoundAttenuationSettings Attenuation;
            Attenuation.bAttenuate = true;
            Attenuation.bSpatialize = true;
            Attenuation.AttenuationShapeExtents = FVector(100.f, 0.f, 0.f);
            Attenuation.FalloffDistance = 750.f;
            OpeningAudio->AdjustAttenuation(Attenuation);
        }
    }
    SetActorTickEnabled(true);
    return true;
}

bool AICTreasureChest::GrantTreasure(AICPlayerController* Controller)
{
    auto* State = Controller ? Controller->GetWorldState() : nullptr;
    const auto* Row = ICAtlas::Chest(ChestID);
    const auto* Reward = Row ? ICAtlas::ChestReward(Row->RewardID) : nullptr;
    if (!State || !Row || !Reward || State->HasOpenedTreasure(ChestID)
        || (bRestrictChestType && Row->Type != ChestType)) return false;
    if (!State->FlushParticipants()) return false;
    auto Next = State->ExportState();
    auto* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    bool bHasActiveRecipe = false;
    TSet<FName> NewRecipes;
    for (FName RecipeID : Reward->UnlockRecipeIDs)
    {
        FICDefinitionResult Result;
        const auto* Recipe = Definitions->Find<FICRecipeRow>(RecipeID, Result);
        if (!Recipe || FICHouseBuildState::IsRetiredConstructionRecipe(*Recipe)) continue;
        bHasActiveRecipe = true;
        if (!Recipe->bUnlockedByDefault && !Next.UnlockedRecipeIDs.Contains(RecipeID))
            NewRecipes.Add(RecipeID);
    }
    if (!FICRewardService::ApplyFixedReward(Next, *Reward, Definitions))
    {
        Controller->ShowLocalized(ICText::Get(TEXT("TreasureBagFull")));
        return false;
    }
    Next.Codex.OpenedTreasureIDs.Add(ChestID);
    Next.DiscoveredRegionIDs.Add(Row->RegionID);
    if (!State->CommitGameplayTransaction(Next, FGuid::NewGuid())) return false;

    if (!Reward->Items.IsEmpty()) State->OnItemsReceived.Broadcast(Reward->Items);
    if (!NewRecipes.IsEmpty()) State->OnChestRecipesLearned.Broadcast(NewRecipes.Num());
    if (bHasActiveRecipe)
        Controller->ShowLocalized(ICText::Get(NewRecipes.IsEmpty() ? TEXT("TreasureKnown") : TEXT("TreasureLearned")));
    else Controller->ShowLocalized(ICText::Get(TEXT("TreasureCollected")));
    OnChestOpened();
    RefreshCollectedVisibility();
    Controller->AutoSavePlayer();
    return true;
}
