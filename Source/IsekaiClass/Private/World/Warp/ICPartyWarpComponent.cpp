// 워프 요청을 받아 목적지 준비와 플레이어·동료 이동을 조정합니다.
// 도착지 구역이 준비된 뒤 위치를 바꾸어, 로드가 덜 된 바닥에 캐릭터가 놓이는 문제를 피합니다.

#include "World/Warp/ICPartyWarpComponent.h"

#include "Components/CapsuleComponent.h"
#include "Quest/ICFinalTrial.h"
#include "Character/Base/ICCharacterBase.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/World/ICWarpRow.h"
#include "Debug/ICLog.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Quest/ICQuestSubsystem.h"
#include "UI/Framework/ICText.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "World/ICAtlasCatalog.h"
#include "World/Warp/ICWarpStone.h"
#include "World/State/ICStateParticipant.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/Streaming/ICDestinationStreaming.h"
#include "UI/Map/ICMapWidget.h"
#include "Kismet/GameplayStatics.h"

namespace
{
const AICWarpStone* FindAtlasStone(UWorld& World, FName WarpID)
{
    const AICWarpStone* Found = nullptr;
    for (TActorIterator<AICWarpStone> It(&World); It; ++It)
        if (!It->AtlasRegionID.IsNone() && It->GetEffectiveWarpID() == WarpID)
        {
            if (Found) return nullptr;
            Found = *It;
        }
    return Found;
}

bool ResolveArrival(const AICPlayerCharacter& Player, const FICWarpRow& Destination, FTransform& Arrival, bool bRequireGround = true)
{
    UWorld* World = Player.GetWorld();
    if (!World) return false;
    if (!ICAtlas::RegionForWarp(Destination.ID))
    {
        const auto* Spawns = World->GetSubsystem<UICSpawnSubsystem>();
        return Spawns && Spawns->ResolveLoadedAnchor(Destination.ArrivalAnchorID, Arrival);
    }

    const auto* Stone = FindAtlasStone(*World, Destination.ID);
    if (!Stone || !Stone->ArrivalPoint) return false;
    const FVector At = Stone->ArrivalPoint->GetComponentLocation();
    if (!bRequireGround)
    {
        Arrival = FTransform(Stone->ArrivalPoint->GetComponentRotation(), At);
        return true;
    }
    FCollisionQueryParams Query(SCENE_QUERY_STAT(AtlasWarpGround), false, &Player);
    Query.AddIgnoredActor(Stone);
    FHitResult Hit;
    const FCollisionObjectQueryParams GroundObjects(ECC_WorldStatic);
    if (!World->LineTraceSingleByObjectType(Hit, At + FVector(0, 0, 100), At - FVector(0, 0, 350), GroundObjects, Query) ||
        Hit.ImpactNormal.Z < .65) return false;
    Arrival = FTransform(Stone->ArrivalPoint->GetComponentRotation(), Hit.ImpactPoint +
        FVector(0, 0, Player.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3));
    return true;
}
}

UICPartyWarpComponent::UICPartyWarpComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = .5f;
}

void UICPartyWarpComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Function)
{
    Super::TickComponent(DeltaTime, TickType, Function);
    const auto* Player = GetPlayerCharacter();
    if (!Player || !Player->IsLocallyControlled() || !GetWorld()->IsPartitionedWorld())
    {
        BorderStreaming.Reset();
        return;
    }
    const FVector Here = Player->GetActorLocation();
    const double Speed = Player->GetVelocity().Size2D();
    const double Now = GetWorld()->GetTimeSeconds();
    if (Speed < 80.)
    {
        // 짧게 멈추거나 방향을 돌릴 때 같은 셀을 내렸다 다시 읽지 않습니다.
        if (Now >= BorderExpiresAt) BorderStreaming.Reset();
        return;
    }
    const FName Level(UGameplayStatics::GetCurrentLevelName(this, true));
    const FVector Ahead = Here + Player->GetVelocity().GetSafeNormal2D() * FMath::Clamp(Speed * 16., 10000., 15000.);
    const FName Region = UICMapWidget::GetTerrainRegion(Level, FVector2D(Here));
    const FName NextRegion = UICMapWidget::GetTerrainRegion(Level, FVector2D(Ahead));
    if (NextRegion.IsNone() || Region == NextRegion)
    {
        BorderStreaming.Reset();
        return;
    }
    BorderExpiresAt = Now + 1.5;
    if (!BorderStreaming || FVector::DistSquared2D(Ahead, BorderStreaming->GetLocation()) > FMath::Square(3500.))
    {
        BorderStreaming.Reset();
        // 경계 앞에서는 패키지만 준비하고, 일반 플레이어 소스가 접근하면 셀을 활성화합니다.
        BorderStreaming = MakeShared<FICDestinationStreaming>(GetWorld(), Ahead, false, TEXT("IC_RegionAhead"),
            EStreamingSourcePriority::Low, 16000.f, EStreamingSourceTargetState::Loaded);
    }
}

void UICPartyWarpComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    BorderStreaming.Reset();
    Super::EndPlay(Reason);
}

AICPlayerCharacter* UICPartyWarpComponent::GetPlayerCharacter() const
{
    return Cast<AICPlayerCharacter>(GetOwner());
}

UICWorldStateSubsystem* UICPartyWarpComponent::GetWorldState() const
{
    const AICPlayerCharacter* Player = GetPlayerCharacter();
    const UGameInstance* GameInstance = Player ? Player->GetGameInstance() : nullptr;
    return GameInstance ? GameInstance->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
}

bool UICPartyWarpComponent::ResolveWarp(FName WarpID, FICWarpRow& OutWarp, FString& OutReason) const
{
    OutReason.Empty();
    if (WarpID.IsNone()) { OutReason = TEXT("워프 ID가 없습니다."); return false; }

    if (const auto* Region = ICAtlas::RegionForWarp(WarpID))
    {
        OutWarp = FICWarpRow();
        OutWarp.ID = WarpID;
        OutWarp.RegionID = Region->RegionID;
        return true;
    }

    const AICPlayerCharacter* Player = GetPlayerCharacter();
    UGameInstance* GameInstance = Player ? Player->GetGameInstance() : nullptr;
    UICDefinitionSubsystem* Definitions = GameInstance ? GameInstance->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    if (!Definitions) { OutReason = TEXT("정의 데이터를 찾을 수 없습니다."); return false; }

    FICDefinitionResult Result;
    const FICWarpRow* Warp = Definitions->Find<FICWarpRow>(WarpID, Result);
    if (!Warp)
    {
        OutReason = FString::Printf(TEXT("워프 데이터 '%s'를 찾을 수 없습니다. (%s)"),
            *WarpID.ToString(), Result.Reason.IsEmpty() ? TEXT("DT_IC_Warp 행/카탈로그를 확인하세요.") : *Result.Reason);
        return false;
    }
    if (Warp->ArrivalAnchorID.IsNone())
    {
        OutReason = FString::Printf(TEXT("워프 데이터 '%s'의 Arrival Anchor ID가 비어 있습니다."), *WarpID.ToString());
        return false;
    }
    OutWarp = *Warp;
    return true;
}

bool UICPartyWarpComponent::UnlockWarp(FName WarpID, FVector StoneLocation, FString& OutReason)
{
    FICWarpRow Warp;
    if (!ResolveWarp(WarpID, Warp, OutReason)) return false;

    AICPlayerCharacter* Player = GetPlayerCharacter();
    UICWorldStateSubsystem* State = GetWorldState();
    if (!Player || !State) { OutReason = TEXT("워프 시스템을 초기화할 수 없습니다."); return false; }

    const FVector PlayerLocation = Player->GetActorLocation();
    const double DistanceCm = FVector::Distance(PlayerLocation, StoneLocation);
    if (DistanceCm > Warp.VisitRadiusCm)
    {
        OutReason = FString::Printf(
            TEXT("워프 돌 범위 밖입니다. 거리: %.0fcm / 허용: %.0fcm (플레이어: %s, 돌: %s)"),
            DistanceCm, Warp.VisitRadiusCm, *PlayerLocation.ToCompactString(), *StoneLocation.ToCompactString());
        return false;
    }

    FICWorldState Next = State->ExportState();
    if (const auto* Region = ICAtlas::RegionForWarp(WarpID))
    {
        if (!FindAtlasStone(*Player->GetWorld(), WarpID))
        {
            OutReason = TEXT("이 지역의 포탈 배치가 없거나 동일한 지역 ID가 두 번 배치되었습니다.");
            return false;
        }
        Next.DiscoveredRegionIDs.Add(Region->RegionID);
    }
    Next.UnlockedWarps.Add(Warp.ID);
    if (!State->ApplyWorldProgress(Next)) { OutReason = TEXT("워프게이트 해금 상태를 저장하지 못했습니다."); return false; }
    UE_LOG(LogICWorldState, Log, TEXT("[Warp.Unlocked] Warp=%s"), *Warp.ID.ToString());
    return true;
}

bool UICPartyWarpComponent::IsWarpUnlocked(FName WarpID) const
{
    const UICWorldStateSubsystem* State = GetWorldState();
    if(!State||WarpID.IsNone())return false;
    const FICWorldState Progress = State->ExportState();
    if (const auto* Region = ICAtlas::RegionForWarp(WarpID)) return ICAtlas::IsWarpOpen(*Region, Progress);
    if(Progress.UnlockedWarps.Contains(WarpID))return true;
    FICWarpRow Warp;FString Reason;
    return ResolveWarp(WarpID,Warp,Reason)&&Warp.bUnlockedByDefault;
}

bool UICPartyWarpComponent::CanWarp(FName DestinationWarpID, int32 CostGold, FString& OutReason) const
{
    return CanWarpInternal(DestinationWarpID, CostGold, OutReason, true);
}

bool UICPartyWarpComponent::CanWarpInternal(FName DestinationWarpID, int32 CostGold, FString& OutReason, bool bRequireUnlock) const
{
    if (GetWorld() && GetWorld()->GetGameInstance())
    if (auto* Trial = GetWorld()->GetGameInstance()->GetSubsystem<UICFinalTrialSubsystem>(); Trial && Trial->IsSaveForbidden())
    { OutReason = ICText::Get(TEXT("FinalTrialNoSave")).ToString(); return false; }
    const auto* Carrier = GetPlayerCharacter();
    const auto* Instance = Carrier ? Carrier->GetGameInstance() : nullptr;
    const auto* Quests = Instance ? Instance->GetSubsystem<UICQuestSubsystem>() : nullptr;
    if (Quests && !Quests->GetActiveTradeQuest().IsNone())
    {
        OutReason = ICText::Get(TEXT("Trade_PortalsLocked")).ToString();
        return false;
    }
    if (CostGold < 0) { OutReason = TEXT("워프 비용은 0 이상이어야 합니다."); return false; }
    FICWarpRow Destination;
    if (!ResolveWarp(DestinationWarpID, Destination, OutReason)) return false;
    if (bRequireUnlock && !IsWarpUnlocked(DestinationWarpID)) { OutReason = TEXT("아직 잠긴 목적지입니다. 현장의 워프돌과 먼저 상호작용하세요."); return false; }

    const UICWorldStateSubsystem* State = GetWorldState();
    if (!State || State->ExportState().Gold < CostGold) { OutReason = TEXT("골드가 부족합니다."); return false; }

    const AICPlayerCharacter* Player = GetPlayerCharacter();
    FTransform ArrivalTransform;
    if (!Player || !ResolveArrival(*Player, Destination, ArrivalTransform, !GetWorld()->IsPartitionedWorld()))
    {
        OutReason = TEXT("워프 도착 지점이 현재 맵에 준비되지 않았습니다.");
        return false;
    }
    return true;
}

bool UICPartyWarpComponent::WarpParty(FName DestinationWarpID, int32 CostGold, FString& OutReason)
{
    return WarpPartyInternal(DestinationWarpID, CostGold, OutReason, false);
}

#if !UE_BUILD_SHIPPING
bool UICPartyWarpComponent::DebugWarpParty(FName DestinationWarpID, FString& OutReason)
{
    return WarpPartyInternal(DestinationWarpID, 0, OutReason, false, false, false);
}
#endif

TSharedPtr<FICDestinationStreaming> UICPartyWarpComponent::PrepareDestination(FName DestinationWarpID) const
{
    const auto* Player = GetPlayerCharacter();
    FICWarpRow Destination;
    FTransform Arrival;
    FString Reason;
    if (!Player || !GetWorld()->IsPartitionedWorld() || !ResolveWarp(DestinationWarpID, Destination, Reason) ||
        !ResolveArrival(*Player, Destination, Arrival, false)) return nullptr;
    return MakeShared<FICDestinationStreaming>(GetWorld(), Arrival.GetLocation(), false, TEXT("IC_WarpArrival"),
        EStreamingSourcePriority::Highest, 16000.f, EStreamingSourceTargetState::Loaded);
}

bool UICPartyWarpComponent::WarpPartyPrepared(FName DestinationWarpID, int32 CostGold, FString& OutReason)
{
    return WarpPartyInternal(DestinationWarpID, CostGold, OutReason, false, true);
}

bool UICPartyWarpComponent::GetHomeRecoveryLocation(FVector& Location) const
{
    auto* Player = GetPlayerCharacter();
    FICWarpRow Home;
    FTransform Arrival;
    FString Reason;
    if (!Player || !ResolveWarp(TEXT("WRP_OW_01_HOME"), Home, Reason)) return false;
    if (ResolveArrival(*Player, Home, Arrival, false))
    {
        Location = Arrival.GetLocation();
        return true;
    }
    // The atlas stone stays available when the village's local actors are streamed out.
    const auto* Stone = FindAtlasStone(*Player->GetWorld(), TEXT("WRP_ATLAS_R01"));
    if (!Stone || !Stone->ArrivalPoint) return false;
    Location = Stone->ArrivalPoint->GetComponentLocation();
    return true;
}

bool UICPartyWarpComponent::RecoverToHome(FString& OutReason, bool bDestinationReady)
{
    return WarpPartyInternal(TEXT("WRP_OW_01_HOME"), 0, OutReason, true, bDestinationReady);
}

bool UICPartyWarpComponent::WarpPartyInternal(FName DestinationWarpID, int32 CostGold, FString& OutReason,
    bool bRecoveringHome, bool bDestinationReady, bool bRequireUnlock)
{
    if (!CanWarpInternal(DestinationWarpID, CostGold, OutReason, bRequireUnlock)) return false;

    FICWarpRow Destination;
    if (!ResolveWarp(DestinationWarpID, Destination, OutReason)) return false;

    AICPlayerCharacter* Player = GetPlayerCharacter();
    UICWorldStateSubsystem* State = GetWorldState();
    UICSpawnSubsystem* Spawns = Player ? Player->GetWorld()->GetSubsystem<UICSpawnSubsystem>() : nullptr;
    FTransform ArrivalTransform;
    if (!Player || !ResolveArrival(*Player, Destination, ArrivalTransform, !GetWorld()->IsPartitionedWorld())) return false;
    TOptional<FICDestinationStreaming> DestinationCells;
    if (!bDestinationReady) DestinationCells.Emplace(GetWorld(), ArrivalTransform.GetLocation());
    if (DestinationCells && !DestinationCells->Load())
    {
        OutReason = TEXT("워프 도착 지점이 현재 맵에 준비되지 않았습니다.");
        return false;
    }
    if (!Player || !State || !Spawns || !ResolveArrival(*Player, Destination, ArrivalTransform))
    {
        OutReason = TEXT("워프 도착 지점을 준비할 수 없습니다.");
        return false;
    }
    if (bRecoveringHome)
    {
        const FVector At = ArrivalTransform.GetLocation();
        const auto* Capsule = Player->GetCapsuleComponent();
        const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
        FHitResult Ground;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(UnstuckHomeGround), false, Player);
        const FCollisionObjectQueryParams GroundObjects(ECC_WorldStatic);
        if (!Player->GetWorld()->LineTraceSingleByObjectType(Ground, At, At - FVector(0, 0, HalfHeight + 120), GroundObjects, Query) ||
            !Player->GetCharacterMovement()->IsWalkable(Ground))
        {
            OutReason = TEXT("The home arrival anchor has no walkable ground.");
            return false;
        }
        const float Clearance = Capsule->GetScaledCapsuleRadius() * (1.f / Ground.ImpactNormal.Z - 1.f) + 3.f;
        ArrivalTransform.SetLocation(Ground.ImpactPoint + FVector(0, 0, HalfHeight + Clearance));
    }

    const FICWorldState Snapshot = State->ExportState();
    const FTransform PlayerBefore(Player->GetActorRotation(), Player->GetActorLocation());
    if (!Player->TeleportTo(ArrivalTransform.GetLocation(), ArrivalTransform.Rotator()))
    {
        OutReason = TEXT("플레이어를 워프게이트로 이동하지 못했습니다.");
        return false;
    }
    Player->GetCharacterMovement()->StopMovementImmediately();

    struct FMovedCompanion { AICCharacterBase* Character = nullptr; FTransform Before; };
    TArray<FMovedCompanion> MovedCompanions;
    for (const TPair<FName, FICCharacterState>& Pair : Snapshot.Characters)
    {
        const FICCharacterState& Member = Pair.Value;
        if (Member.Kind != EICCharacterKind::Recruitable || Member.Mode != EICCharacterMode::Companion || Member.PartySlot < 0 || Member.IsDowned()) continue;

        AICCharacterBase* Companion = Spawns->FindCharacter(Pair.Key);
        FTransform Placement;
        const FTransform CompanionBefore = Companion ? FTransform(Companion->GetActorRotation(), Companion->GetActorLocation()) : FTransform::Identity;
        if (!Companion || !Spawns->FindSafePartyPlacement(Pair.Key, Placement) || !Companion->TeleportTo(Placement.GetLocation(), Placement.Rotator()))
        {
            if (bRecoveringHome) continue;
            for (const FMovedCompanion& Moved : MovedCompanions)
                if (IsValid(Moved.Character)) Moved.Character->TeleportTo(Moved.Before.GetLocation(), Moved.Before.Rotator());
            Player->TeleportTo(PlayerBefore.GetLocation(), PlayerBefore.Rotator());
            OutReason = TEXT("동료가 안전하게 도착할 위치를 찾지 못했습니다.");
            return false;
        }
        Companion->GetCharacterMovement()->StopMovementImmediately();
        MovedCompanions.Add({Companion, CompanionBefore});
    }

    // Record the destination after actors have been placed.
    if (!State->SetPlayerTransform(Player->GetActorLocation(), Player->GetActorRotation()))
    {
        OutReason = TEXT("플레이어 위치를 저장하지 못했습니다.");
        return false;
    }
    for (const FMovedCompanion& Moved : MovedCompanions)
        if (IsValid(Moved.Character)) IICStateParticipant::Execute_FlushToWorldState(Moved.Character, State);

    if (!bRecoveringHome && !State->SetPlayerGold(Snapshot.Gold - CostGold))
    {
        OutReason = TEXT("워프 비용을 처리하지 못했습니다.");
        return false;
    }

    UE_LOG(LogICWorldState, Log, TEXT("[Warp.Completed] Destination=%s Cost=%d Companions=%d"), *DestinationWarpID.ToString(), CostGold, MovedCompanions.Num());
    return true;
}

TArray<FName> UICPartyWarpComponent::GetUnlockedWarpIDs() const
{
    TArray<FName> WarpIDs;
    if (const UICWorldStateSubsystem* State = GetWorldState())
    {
        const FICWorldState Progress = State->ExportState();
        WarpIDs = Progress.UnlockedWarps.Array();
        if (const auto* Village = ICAtlas::Region(TEXT("R01")); Village && ICAtlas::IsWarpOpen(*Village, Progress))
            WarpIDs.AddUnique(Village->WarpID);
    }
    const auto* Player=GetPlayerCharacter();
    const auto* Definitions=Player&&Player->GetGameInstance()?Player->GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    if(Definitions)
    {
        TArray<FName> IDs;Definitions->GetDefinitionIDs(EICDefinitionType::Warp,IDs);
        for(FName ID:IDs){FICDefinitionResult Result;if(const auto* Warp=Definitions->Find<FICWarpRow>(ID,Result);Warp&&Warp->bUnlockedByDefault)WarpIDs.AddUnique(ID);}
    }
    WarpIDs.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
    return WarpIDs;
}
