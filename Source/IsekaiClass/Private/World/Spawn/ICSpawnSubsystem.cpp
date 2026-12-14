// 현재 로드된 지역의 몬스터 출현, 재생과 제거를 관리합니다.
// 지역과 스폰 슬롯의 상태를 비교해 필요한 오브젝트만 만들거나 정리합니다.

#include "World/Spawn/ICSpawnSubsystem.h"
#include "Debug/ICMonsterLayoutIDs.h"
#include "UI/Framework/ICText.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "World/Anchors/ICWorldAnchor.h"
#include "World/Spawn/ICPlacedMonsterSpawnPoint.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/World/ICNPCStoryGate.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Components/CapsuleComponent.h"
#include "Debug/ICLog.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "Engine/OverlapResult.h"
#include "Quest/ICFinalTrial.h"

namespace ICSpawnNPC
{
    void GetCapsuleSize(UClass* Type, float& Radius, float& HalfHeight)
    {
        const AICNPCBase* CDO = Type ? Cast<AICNPCBase>(Type->GetDefaultObject()) : nullptr;
        const UCapsuleComponent* Capsule = CDO ? CDO->GetCapsuleComponent() : nullptr;
        Radius = Capsule ? Capsule->GetScaledCapsuleRadius() : 42.f;
        HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.f;
    }

    // 앵커를 막고 있는 것이 침대(생활 오브젝트)뿐인지 확인한다.
    // NPC 캡슐은 원래 침대를 무시하고 움직이므로(AICNPCBase::BeginPlay) 침대와 겹쳐 생성해도 된다.
    enum class ESpace { Free, Bed, Blocked };
    ESpace CheckSpace(UWorld* World, UClass* Type, const FVector& Location)
    {
        float Radius, HalfHeight; GetCapsuleSize(Type, Radius, HalfHeight);
        TArray<FOverlapResult> Overlaps;
        World->OverlapMultiByChannel(Overlaps, Location, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, HalfHeight));
        bool bAnyBed = false;
        for (const FOverlapResult& Overlap : Overlaps)
        {
            if (!Overlap.bBlockingHit) continue;
            const AICLifeObjectActor* Object = Cast<AICLifeObjectActor>(Overlap.GetActor());
            if (!Object || Object->ObjectType != EICLifeObjectType::Bed) return ESpace::Blocked;
            bAnyBed = true;
        }
        return bAnyBed ? ESpace::Bed : ESpace::Free;
    }

    // 앵커 주변(1~3m) 빈 바닥을 찾는다. 침대는 NPC가 통과하므로 막힘으로 보지 않는다.
    bool FindClearSpotNear(UWorld* World, UClass* Type, const FTransform& Anchor, FTransform& Out)
    {
        float Radius, HalfHeight; GetCapsuleSize(Type, Radius, HalfHeight);
        auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
        const bool bHasNav = Nav && Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate);
        for (const float Ring : {0.f, 100.f, 200.f, 300.f})
        for (int32 I = 0; I < (Ring == 0.f ? 1 : 8); ++I)
        {
            const double Angle = I * PI / 4.;
            FVector Position = Anchor.GetLocation() + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.) * Ring;
            if (bHasNav)
            {
                FNavLocation Point;
                if (Nav->ProjectPointToNavigation(Position, Point, FVector(80, 80, 300))) Position = Point.Location;
            }
            FHitResult Floor;
            if (!World->LineTraceSingleByChannel(Floor, Position + FVector(0, 0, 200), Position - FVector(0, 0, 400), ECC_Visibility) || Floor.ImpactNormal.Z < .65f) continue;
            Position = Floor.ImpactPoint + FVector(0, 0, HalfHeight + Radius * (1.f / Floor.ImpactNormal.Z - 1.f) + 2.f);
            TArray<FOverlapResult> Overlaps;
            World->OverlapMultiByChannel(Overlaps, Position, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, HalfHeight));
            const bool bBlocked = Overlaps.ContainsByPredicate([](const FOverlapResult& Overlap)
            {
                const AICLifeObjectActor* Object = Cast<AICLifeObjectActor>(Overlap.GetActor());
                return Overlap.bBlockingHit && !(Object && Object->ObjectType == EICLifeObjectType::Bed);
            });
            if (bBlocked) continue;
            Out = FTransform(FRotator(0., Anchor.Rotator().Yaw, 0.), Position);
            return true;
        }
        return false;
    }
}
bool UICSpawnSubsystem::DoesSupportWorldType(EWorldType::Type Type) const { IC_TRACE_FUNCTION();return Type==EWorldType::Game||Type==EWorldType::PIE; }
void UICSpawnSubsystem::OnWorldBeginPlay(UWorld& World)
{
    IC_TRACE_FUNCTION();Super::OnWorldBeginPlay(World);bReady=true;if(auto* GI=GetWorld()->GetGameInstance())if(auto* S=GI->GetSubsystem<UICWorldStateSubsystem>())S->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::WorldRestored);
}
TStatId UICSpawnSubsystem::GetStatId() const { IC_TRACE_FUNCTION();RETURN_QUICK_DECLARE_CYCLE_STAT(UICSpawnSubsystem,STATGROUP_Tickables); }
void UICSpawnSubsystem::Tick(float DeltaTime)
{
    IC_TRACE_FUNCTION();if(!bReady||bTearingDown)return;auto* GI=GetWorld()->GetGameInstance();auto* T=GI?GI->GetSubsystem<UICTimeSubsystem>():nullptr;if(!T||!T->IsRunning())return;
    if(T->GetClock().PlaySecond>=NextRefreshAt){NextRefreshAt=T->GetClock().PlaySecond+.5;RefreshSpawns();}
}
bool UICSpawnSubsystem::RegisterAnchor(AICWorldAnchor* Anchor)
{
    IC_TRACE_FUNCTION();if(!Anchor||Anchor->AnchorID.IsNone())return false;auto* GI=GetWorld()->GetGameInstance();auto* D=GI?GI->GetSubsystem<UICDefinitionSubsystem>():nullptr;FICDefinitionResult R;
    if(!D||!D->Find<FICAnchorRow>(Anchor->AnchorID,R)){UE_LOG(LogICData,Warning,TEXT("[Anchor.MissingDefinition] %s %s"),*Anchor->AnchorID.ToString(),*R.Reason);return false;}
    auto* Existing=Anchors.Find(Anchor->AnchorID);if(Existing&&Existing->IsValid()&&Existing->Get()!=Anchor){UE_LOG(LogICWorldState,Warning,TEXT("[Anchor.Duplicate] %s"),*Anchor->AnchorID.ToString());return false;}
    Anchors.Add(Anchor->AnchorID,Anchor);NextRefreshAt=-1;return true;
}
void UICSpawnSubsystem::UnregisterAnchor(AICWorldAnchor* Anchor) { IC_TRACE_FUNCTION();if(Anchor){auto* A=Anchors.Find(Anchor->AnchorID);if(A&&A->Get()==Anchor)Anchors.Remove(Anchor->AnchorID);}if(!bTearingDown)RefreshSpawns(); }
bool UICSpawnSubsystem::IsPlacedSpawnerID(FName ID)
{
    const FString Text=ID.ToString();FGuid Guid;
    return Text.StartsWith(TEXT("PLACED_MONSTER_"))&&FGuid::ParseExact(Text.Mid(15),EGuidFormats::Digits,Guid)&&Guid.IsValid();
}
bool UICSpawnSubsystem::RegisterPlacedMonster(AICEnemyBase* Monster)
{
    if(!IsValid(Monster)||bTearingDown||!Monster->PlacementGuid.IsValid())return false;
    auto* GI=GetWorld()->GetGameInstance();auto* D=GI?GI->GetSubsystem<UICDefinitionSubsystem>():nullptr;FICDefinitionResult R;
    // 폐기된 BP 기본값만 바꿉니다. 제작자가 배치한 클래스와 현행 행이 다르면 교체하지 않습니다.
    const FName Active = ICMonsterLayout::ActiveID(Monster->MonsterID);
    if (D && Active != Monster->MonsterID)
        if (const auto* Current = D->Find<FICMonsterRow>(Active, R); Current && Current->PawnClass.Get()==Monster->GetClass())
            Monster->MonsterID = Active;
    if(!D||!D->Find<FICMonsterRow>(Monster->MonsterID,R))
    {UE_LOG(LogICData,Warning,TEXT("[Spawn.PlacedMonsterMissingDefinition] Actor=%s MonsterID=%s"),*Monster->GetPathName(),*Monster->MonsterID.ToString());return false;}
    // Runtime WP cells have generated package names. Retain the source world's
    // identity so respawn/save IDs do not change whenever the actor streams in.
    FString Level=UWorld::RemovePIEPrefix(Monster->GetLevel()->GetOutermost()->GetName());
    if (GetWorld()->IsPartitionedWorld())
    {
        Level=UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName());
        Level.RemoveFromEnd(TEXT("_WP"));
    }
    const FName ID(*(TEXT("PLACED_MONSTER_")+FGuid::NewDeterministicGuid(Level+TEXT(":")+Monster->PlacementGuid.ToString(EGuidFormats::Digits)).ToString(EGuidFormats::Digits)));
    if(const auto* Existing=PlacedMonsterPoints.Find(ID);Existing&&Existing->IsValid())
    {UE_LOG(LogICData,Warning,TEXT("[Spawn.PlacedMonsterDuplicateID] Actor=%s ID=%s"),*Monster->GetPathName(),*ID.ToString());return false;}
    FActorSpawnParameters Params;Params.OverrideLevel=Monster->GetLevel();Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Point=GetWorld()->SpawnActor<AICPlacedMonsterSpawnPoint>(AICPlacedMonsterSpawnPoint::StaticClass(),Monster->GetActorTransform(),Params);
    if(!Point)return false;
    Point->SpawnerID=ID;Point->PlacementGuid=Monster->PlacementGuid;Point->MonsterClass=Monster->GetClass();Point->Slot.MonsterID=Monster->MonsterID;Point->Slot.LeashRadiusCm=FMath::Max(50.,Monster->PlacedLeashRadiusCm);
    PlacedMonsterPoints.Add(ID,Point);Enemies.Add(FName(*(ID.ToString()+TEXT(":0"))),Monster);
    Monster->SetActorHiddenInGame(true);Monster->SetActorEnableCollision(false);NextRefreshAt=-1;
    return true;
}
void UICSpawnSubsystem::UnregisterPlacedMonster(AICPlacedMonsterSpawnPoint* Point)
{
    if(Point)if(const auto* Existing=PlacedMonsterPoints.Find(Point->SpawnerID);Existing&&Existing->Get()==Point)
    {PlacedMonsterPoints.Remove(Point->SpawnerID);NextRefreshAt=-1;}
}
bool UICSpawnSubsystem::ResolveLoadedAnchor(FName ID,FTransform& Transform) const { IC_TRACE_FUNCTION();const auto* A=Anchors.Find(ID);if(!A||!A->IsValid())return false;Transform=A->Get()->GetActorTransform();return true; }
AICCharacterBase* UICSpawnSubsystem::FindCharacter(FName ID) const
{ IC_TRACE_FUNCTION();for(TActorIterator<AICCharacterBase> It(GetWorld());It;++It)if(It->GetCharacterID()==ID&&!It->IsActorBeingDestroyed())return *It;return nullptr; }
bool UICSpawnSubsystem::FindSafePartyPlacement(FName ID,FTransform& Transform) const
{
    IC_TRACE_FUNCTION();auto* Player=UGameplayStatics::GetPlayerPawn(GetWorld(),0);if(!Player)return false;
    auto* Existing = FindCharacter(ID);
    const auto* Capsule = Existing ? Existing->GetCapsuleComponent() : nullptr;
    const float Radius = Capsule ? Capsule->GetScaledCapsuleRadius() : 42.f;
    const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.f;
    FCollisionQueryParams Q;Q.AddIgnoredActor(Player);if(Existing)Q.AddIgnoredActor(Existing);
    FCollisionQueryParams Clearance;
    if (Existing) Clearance.AddIgnoredActor(Existing);
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    const bool HasNavigation = Nav && Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate);
    // Prefer navigation, then allow clear walkable ground when the player has left the navigation bounds.
    for (int32 Pass = 0; Pass < (HasNavigation ? 2 : 1); ++Pass)
    for(int32 I=0;I<12;++I)
    {
        const double Angle=PI+I*PI/6.;FVector Position=Player->GetActorLocation()+Player->GetActorRotation().RotateVector(FVector(FMath::Cos(Angle),FMath::Sin(Angle),0))*(150+(I/6)*100);
        if (HasNavigation && Pass == 0)
        {
            FNavLocation Point;
            if (!Nav->ProjectPointToNavigation(Position, Point, FVector(80,80,200))) continue;
            Position = Point.Location;
        }
        FHitResult Floor;if(!GetWorld()->LineTraceSingleByChannel(Floor,Position+FVector(0,0,150),Position-FVector(0,0,400),ECC_Visibility,Q)||Floor.ImpactNormal.Z<.65)continue;
        // A capsule resting on a slope needs more vertical clearance than on a
        // flat floor. Otherwise every candidate can overlap walkable terrain.
        const float SlopeClearance=Radius*(1.f/Floor.ImpactNormal.Z-1.f)+2.f;
        Position=Floor.ImpactPoint+FVector(0,0,HalfHeight+SlopeClearance);
        if(GetWorld()->OverlapBlockingTestByChannel(Position,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Radius,HalfHeight),Clearance))continue;
        Transform=FTransform(Player->GetActorRotation(),Position);return true;
    }
    return false;
}
// 로드된 월드에서 어떤 몬스터가 있어야 하는지 스폰 지점과 저장 상태로 결정합니다.
// 이미 살아 있는 몬스터를 매번 새로 만들지 않고, 출현과 제거가 필요한 경우를 구분합니다.
void UICSpawnSubsystem::RefreshSpawns()
{
    IC_TRACE_FUNCTION();if(!bReady||bRefreshing||bTearingDown)return;TGuardValue<bool> Guard(bRefreshing,true);auto* GI=GetWorld()->GetGameInstance();auto* S=GI?GI->GetSubsystem<UICWorldStateSubsystem>():nullptr;auto* D=GI?GI->GetSubsystem<UICDefinitionSubsystem>():nullptr;auto* T=GI?GI->GetSubsystem<UICTimeSubsystem>():nullptr;if(!S||!D||!T||!S->HasCreatedPlayer())return;
    // Keep the current party, but leave village schedules and pending rewards outside.
    const auto* Trial=GI->GetSubsystem<UICFinalTrialSubsystem>();
    const bool bFinalArena=Trial && Trial->IsArena();
    FICDefinitionResult R;
    if(!bFinalArena)for(const auto& Pair:S->ExportState().SpawnSlots)if(Pair.Value.bDefeated&&Pair.Value.bRewardPending)if(const auto* Monster=D->Find<FICMonsterRow>(Pair.Value.MonsterID,R))
    {auto Rewards=S->ExportState();FString Reason;if(FICRewardService::PrepareMonsterDefeat(Rewards,Pair.Key,*Monster,D,T->GetClock().PlaySecond,Reason))S->CommitGameplayTransaction(Rewards,Pair.Value.IncarnationID);}
    TArray<FName> IDs;D->GetDefinitionIDs(EICDefinitionType::NPC,IDs);
    for(FName ID:IDs)
    {
        const auto* Row=D->Find<FICNPCRow>(ID,R);if(!Row||Row->InitialAnchorID.IsNone())continue;const auto* Stored=S->GetStoredCharacter(ID);FTransform Position;bool Wanted=false;
        if (!ICNPCStoryGate::CanSpawn(*Row, S->GetQuestStates()))
        {
            if (AActor* Existing = FindCharacter(ID); Existing && !Existing->IsActorBeingDestroyed()) Existing->Destroy();
            continue;
        }
        const bool bRoutineUnlocked = ICNPCStoryGate::CanRunRoutine(*Row, S->GetQuestStates());
        const bool Party=Stored&&Stored->PartySlot>=0;
        if(bFinalArena && !Party)continue;
        // The reunion's text scene includes the journey home. Recreate the two
        // residents at their existing homes instead of making them walk across
        // the entire world from the jungle. Other residents are unaffected.
        if (bRoutineUnlocked && !Party && Stored && !Row->IntroductionAnchorID.IsNone()
            && Stored->CurrentAnchorID == Row->IntroductionAnchorID)
        {
            FTransform Home;
            if (ResolveLoadedAnchor(Row->InitialAnchorID, Home))
            {
                auto Arrived = *Stored;
                if (auto* Existing = Cast<AICNPCBase>(FindCharacter(ID))) Existing->ReleaseForLoad();
                Arrived.CurrentAnchorID = Row->InitialAnchorID;
                Arrived.Position = Home.GetLocation(); Arrived.Rotation = Home.Rotator();
                if (S->SetCharacterState(Arrived)) Stored = S->GetStoredCharacter(ID);
            }
        }
        const auto* Reservation=ReviveReservations.Find(ID);const bool Reserved=Reservation&&Reservation->IsValid()&&Reservation->Get()->GetActionID().IsValid();
        if(Party)Wanted=Reserved||(!Stored->IsDowned()&&(FindCharacter(ID)||FindSafePartyPlacement(ID,Position)));
        else
        {
            const bool bFixedPlacement = Row->ScheduleID.IsNone() && Row->ScheduleStateTree.IsNull();
            // Older saves may still point at deleted staging/lineup anchors.
            // Repair only missing definitions, never a valid but unloaded WP anchor.
            if (!bFixedPlacement && Stored && !Stored->CurrentAnchorID.IsNone()
                && !D->Find<FICAnchorRow>(Stored->CurrentAnchorID, R))
            {
                FTransform Home;
                if (ResolveLoadedAnchor(Row->InitialAnchorID, Home))
                {
                    auto Restored = *Stored;
                    Restored.CurrentAnchorID = Row->InitialAnchorID;
                    Restored.Position = Home.GetLocation();
                    Restored.Rotation = Home.Rotator();
                    if (S->SetCharacterState(Restored)) Stored = S->GetStoredCharacter(ID);
                }
            }
            const FName RequiredAnchor = !bRoutineUnlocked ? ICNPCStoryGate::InitialAnchor(*Row, S->GetQuestStates())
                : (!bFixedPlacement && Stored && !Stored->CurrentAnchorID.IsNone()
                    ? Stored->CurrentAnchorID : Row->InitialAnchorID);
            Wanted=ResolveLoadedAnchor(RequiredAnchor,Position);
            if(!Wanted)
            {
                // 월드 파티션에서 먼 지역의 앵커는 아직 메모리에 없을 수 있습니다.
                // 정의 자체가 없을 때만 경고하고, 정상적인 셀 대기는 등록 시 재시도합니다.
                if(!NPCsWaitingForAnchor.Contains(ID) && !D->Find<FICAnchorRow>(RequiredAnchor,R))
                    UE_LOG(LogICWorldState,Warning,TEXT("[Spawn.NPCMissingAnchor] NPC=%s Anchor=%s"),*ID.ToString(),*RequiredAnchor.ToString());
                NPCsWaitingForAnchor.Add(ID);
            }
            else NPCsWaitingForAnchor.Remove(ID);
        }
        auto* Existing=Cast<AICNPCBase>(FindCharacter(ID));if(Existing){NPCs.Add(ID,Existing);if(!Wanted&&!Existing->IsActorBeingDestroyed())Existing->Destroy();continue;}if(!Wanted)continue;
        UClass* Type=Row->ActorClass.IsNull()?AICNPCBase::StaticClass():Row->ActorClass.LoadSynchronous();if(!Type||!Type->IsChildOf(AICNPCBase::StaticClass())){UE_LOG(LogICData,Warning,TEXT("[Spawn.NPCClassInvalid] %s"),*ID.ToString());continue;}
        // 실패한 액터를 생성했다가 없애지 않도록 먼저 NPC 캡슐을 검사합니다.
        // 바닥에 파묻힌 경우 같은 자리의 높이를 먼저 맞추고, 이후 반경 3m까지 탐색합니다.
        auto Space=ICSpawnNPC::CheckSpace(GetWorld(),Type,Position.GetLocation());
        if(Space==ICSpawnNPC::ESpace::Blocked)
        {
            FTransform Nearby;
            if(ICSpawnNPC::FindClearSpotNear(GetWorld(),Type,Position,Nearby))
            {
                UE_LOG(LogICWorldState,Log,TEXT("[Spawn.NPCMovedNearAnchor] NPC=%s Anchor=%s -> %s"),*ID.ToString(),*Position.GetLocation().ToCompactString(),*Nearby.GetLocation().ToCompactString());
                Position=Nearby;
                Space=ICSpawnNPC::CheckSpace(GetWorld(),Type,Position.GetLocation());
            }
        }
        FActorSpawnParameters SpawnParams;
        // 침대만 겹친 경우에 한해 기존 취침 위치를 허용합니다. 벽이나 다른 NPC는 무시하지 않습니다.
        SpawnParams.SpawnCollisionHandlingOverride=Space==ICSpawnNPC::ESpace::Bed
            ? ESpawnActorCollisionHandlingMethod::AlwaysSpawn
            : ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
        auto* Actor=GetWorld()->SpawnActor<AICNPCBase>(Type,Position,SpawnParams);
        if(!Actor)
        {
            UE_LOG(LogICWorldState,Warning,TEXT("[Spawn.NPCCreateFailed] NPC=%s Class=%s Location=%s 앵커 위치가 바닥/벽/다른 오브젝트에 막혀 있습니다. 앵커를 바닥에서 약 100cm 위, 빈 공간으로 옮겨 주세요."),*ID.ToString(),*GetNameSafe(Type),*Position.GetLocation().ToCompactString());
        }
        else if(!Actor->InitializeNPC(ID))
        {
            UE_LOG(LogICWorldState,Warning,TEXT("[Spawn.NPCInitializeFailed] NPC=%s Class=%s"),*ID.ToString(),*GetNameSafe(Type));
            Actor->Destroy();
        }
        else
        {
            NPCs.Add(ID,Actor);
            UE_LOG(LogICWorldState,Log,TEXT("[Spawn.NPCCreated] NPC=%s Actor=%s AnchorLocation=%s"),*ID.ToString(),*Actor->GetName(),*Position.GetLocation().ToCompactString());
        }
    }
    if(bFinalArena)return; // The final encounter subsystem owns its single dragon.
    D->GetDefinitionIDs(EICDefinitionType::Spawner,IDs);TSet<FName> WantedKeys;
    auto* Player=Cast<AICCharacterBase>(UGameplayStatics::GetPlayerPawn(GetWorld(),0));
    for(FName ID:IDs)if(const auto* Row=D->Find<FICSpawnerRow>(ID,R))for(const auto& Slot:Row->Slots)
    {
        FTransform Origin;if(!ResolveLoadedAnchor(Slot.OriginAnchorID,Origin))continue;const auto* Monster=D->Find<FICMonsterRow>(Slot.MonsterID,R);if(!Monster)continue;
        if(Player&&Player->GetICAbilitySystem()&&!Player->GetICAbilitySystem()->Conditions(Slot.Availability))continue;
        const FName Key=FName(*(ID.ToString()+TEXT(":")+FString::FromInt(Slot.SpawnSlotIndex)));
        if(Row->ActivationRadiusCm>0.)
        {
            const double Range=Row->ActivationRadiusCm*(Enemies.FindRef(Key).IsValid()?1.35:1.);
            if(!Player||FVector::DistSquared2D(Player->GetActorLocation(),Origin.GetLocation())>FMath::Square(Range))continue;
        }
        WantedKeys.Add(Key);
        UClass* Type=Monster->PawnClass.IsNull()?AICEnemyBase::StaticClass():Monster->PawnClass.LoadSynchronous();if(!Type||!Type->IsChildOf(AICEnemyBase::StaticClass())){UE_LOG(LogICData,Warning,TEXT("[Spawn.EnemyClassInvalid] %s"),*Slot.MonsterID.ToString());continue;}
        RefreshEnemySlot(ID,Slot,Origin,Type,false,Row->ActivationRadiusCm>0.);
    }
    for(auto It=PlacedMonsterPoints.CreateIterator();It;++It)
    {
        auto* Point=It.Value().Get();if(!Point){It.RemoveCurrent();continue;}
        WantedKeys.Add(FName(*(Point->SpawnerID.ToString()+TEXT(":0"))));
        RefreshEnemySlot(Point->SpawnerID,Point->Slot,Point->GetActorTransform(),Point->MonsterClass,true);
    }
    TArray<FVector, TInlineAllocator<4>> PlayerLocations;
    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        if (const APlayerController* Controller = It->Get())
            if (const APawn* Pawn = Controller->GetPawn()) PlayerLocations.Add(Pawn->GetActorLocation());

    for (auto It = Enemies.CreateIterator(); It; ++It)
    {
        AICEnemyBase* Enemy = It.Value().Get();
        if (!WantedKeys.Contains(It.Key()))
        {
            if (Enemy) Enemy->Destroy();
            It.RemoveCurrent();
            continue;
        }
        if (!Enemy) continue;

        double ClosestDistanceSquared = PlayerLocations.IsEmpty() ? 0.0 : TNumericLimits<double>::Max();
        const FVector EnemyLocation = Enemy->GetActorLocation();
        for (const FVector& PlayerLocation : PlayerLocations)
            ClosestDistanceSquared = FMath::Min(ClosestDistanceSquared, FVector::DistSquared(EnemyLocation, PlayerLocation));
        Enemy->UpdateIdleUpdateRate(ClosestDistanceSquared);
    }
}
void UICSpawnSubsystem::RefreshEnemySlot(FName ID,const FICSpawnSlotDefinition& Slot,const FTransform& Origin,UClass* Class,bool bPlaced,bool bRestoreOnActivation)
{
    auto* GI=GetWorld()->GetGameInstance();auto* S=GI->GetSubsystem<UICWorldStateSubsystem>();auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* T=GI->GetSubsystem<UICTimeSubsystem>();FICDefinitionResult R;
    const auto* Monster=D->Find<FICMonsterRow>(Slot.MonsterID,R);if(!Monster||!Class||!Class->IsChildOf(AICEnemyBase::StaticClass()))return;
    const FName Key(*(ID.ToString()+TEXT(":")+FString::FromInt(Slot.SpawnSlotIndex)));
    const FICSpawnSlotState* Saved = S->GetStoredSpawnSlot(Key);
    AICEnemyBase* Existing=Enemies.FindRef(Key).Get();
    if(Saved&&Saved->bDefeated)
    {
        double RespawnReadyAt = Saved->RespawnReadyAtGameMinute;
        const bool bRewardPending = Saved->bRewardPending;
        if (RespawnReadyAt < 0)
        {
            RespawnReadyAt = T->GetClock().GameMinute + FMath::Max(0., Monster->RespawnGameMinutes);
            auto World = S->ExportState();
            World.SpawnSlots.FindChecked(Key).RespawnReadyAtGameMinute = RespawnReadyAt;
            if (!S->ApplyWorldProgress(World)) return;
        }
        // A placed copy loaded during its cooldown must not resurrect the enemy.
        if(Existing&&!Existing->HasInitializedEnemy()){Existing->ReleaseForLoad();Existing->Destroy();Enemies.Remove(Key);Existing=nullptr;}
        if (bRewardPending || T->GetClock().GameMinute < RespawnReadyAt) return;
        if(Existing){Existing->Destroy();Enemies.Remove(Key);Existing=nullptr;}
    }
    if(Existing&&Existing->HasInitializedEnemy())return;
    FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    if(bPlaced)if(auto* Point=PlacedMonsterPoints.FindRef(ID).Get())Params.OverrideLevel=Point->GetLevel();
    auto* Actor=Existing?Existing:GetWorld()->SpawnActor<AICEnemyBase>(Class,Origin,Params);
    if(!Actor)return;
    if(bPlaced)if(auto* Point=PlacedMonsterPoints.FindRef(ID).Get())Actor->PlacementGuid=Point->PlacementGuid;
    if(!Actor->InitializeEnemy(ID,Slot,Origin,bPlaced||bRestoreOnActivation)){Actor->ReleaseForLoad();Actor->Destroy();Enemies.Remove(Key);return;}
    Enemies.Add(Key,Actor);
}
bool UICSpawnSubsystem::FlushActors() { IC_TRACE_FUNCTION();auto* GI=GetWorld()->GetGameInstance();auto* S=GI?GI->GetSubsystem<UICWorldStateSubsystem>():nullptr;if(!S)return true;for(const auto& E:Enemies)if(E.Value.IsValid()&&!E.Value->FlushToWorldState_Implementation(S))return false;return true; }
bool UICSpawnSubsystem::CanRestoreActors(const FICWorldState& State) const
{
    IC_TRACE_FUNCTION();auto* D=GetWorld()->GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
    if(!D)return false;
    for(const auto& Pair:State.SpawnSlots)
    {
        if(!D->Find<FICMonsterRow>(Pair.Value.MonsterID,R))return false;
        if(IsPlacedSpawnerID(Pair.Value.SpawnerID))
        {
            if(Pair.Value.SlotIndex!=0||Pair.Key!=FName(*(Pair.Value.SpawnerID.ToString()+TEXT(":0"))))return false;
            if(auto* Point=PlacedMonsterPoints.FindRef(Pair.Value.SpawnerID).Get();Point&&Point->Slot.MonsterID!=Pair.Value.MonsterID)return false;
            continue; // Other streamed levels/maps may not have loaded their points yet.
        }
        const auto* Row=D->Find<FICSpawnerRow>(Pair.Value.SpawnerID,R);
        if(!Row||!Row->Slots.ContainsByPredicate([&Pair](const auto& Slot){return Slot.SpawnSlotIndex==Pair.Value.SlotIndex&&Slot.MonsterID==Pair.Value.MonsterID;}))return false;
    }
    return true;
}
void UICSpawnSubsystem::RestoreActors()
{
    IC_TRACE_FUNCTION();TGuardValue<bool> Guard(bRefreshing,true);auto N=NPCs;auto E=Enemies;NPCs.Reset();Enemies.Reset();ReviveReservations.Reset();NPCsWaitingForAnchor.Reset();

    for(const auto& P:N)if(P.Value.IsValid()){P.Value->ReleaseForLoad();P.Value->Destroy();}
    for(const auto& P:E)if(P.Value.IsValid()){P.Value->ReleaseForLoad();P.Value->Destroy();}NextRefreshAt=-1;
}
void UICSpawnSubsystem::WorldRestored() { IC_TRACE_FUNCTION();RestoreActors(); }
bool UICSpawnSubsystem::CanReviveAtCurrentPlacement(AICCharacterBase* Target) const
{
    IC_TRACE_FUNCTION();if(!Target)return false;FCollisionQueryParams Q;Q.AddIgnoredActor(Target);
    return !GetWorld()->OverlapBlockingTestByChannel(Target->GetActorLocation(),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(42,90),Q);
}
AICNPCBase* UICSpawnSubsystem::ReserveReviveTarget(FName ID,UICAbilitySystemComponent* Caster,FString& Reason)
{
    IC_TRACE_FUNCTION();Reason.Empty();if(!Caster){Reason=ICText::Get(TEXT("Native_01e3d20fd15d")).ToString();return nullptr;}
    auto* S=GetWorld()->GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();auto* D=GetWorld()->GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();const auto State=S->GetSnapshot(ID);FTransform Transform;FICDefinitionResult R;
    if(State.CharacterId.IsNone()||!State.IsDowned()||State.PartySlot<0||State.Kind!=EICCharacterKind::Recruitable){Reason=ICText::Get(TEXT("Native_e9d0ed549f03")).ToString();return nullptr;}
    if(auto* Existing=Cast<AICNPCBase>(FindCharacter(ID))){if(!CanReviveAtCurrentPlacement(Existing)){Reason=ICText::Get(TEXT("Native_06b639551f1b")).ToString();return nullptr;}Existing->HoldDownedActor();ReviveReservations.Add(ID,Caster);return Existing;}
    if(!FindSafePartyPlacement(ID,Transform)){Reason=ICText::Get(TEXT("Native_06b639551f1b")).ToString();return nullptr;}
    const auto* Row=D->Find<FICNPCRow>(ID,R);UClass* Type=Row&&!Row->InitialAnchorID.IsNone()?(Row->ActorClass.IsNull()?AICNPCBase::StaticClass():Row->ActorClass.LoadSynchronous()):nullptr;
    if(!Type||!Type->IsChildOf(AICNPCBase::StaticClass())){Reason=ICText::Get(TEXT("Native_d21587f276c1")).ToString();return nullptr;}
    FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Actor=GetWorld()->SpawnActor<AICNPCBase>(Type,Transform,Params);
    if(!Actor||!Actor->InitializeNPC(ID)){if(Actor){Actor->ReleaseForLoad();Actor->Destroy();}Reason=ICText::Get(TEXT("Native_8bee5d678230")).ToString();return nullptr;}
    Actor->SetActorEnableCollision(false);NPCs.Add(ID,Actor);ReviveReservations.Add(ID,Caster);return Actor;
}
void UICSpawnSubsystem::Deinitialize()
{
    IC_TRACE_FUNCTION();bTearingDown=true;if(auto* GI=GetWorld()->GetGameInstance())if(auto* S=GI->GetSubsystem<UICWorldStateSubsystem>())S->OnWorldRestored.RemoveDynamic(this,&ThisClass::WorldRestored);Anchors.Reset();NPCs.Reset();Enemies.Reset();PlacedMonsterPoints.Reset();NPCsWaitingForAnchor.Reset();Super::Deinitialize();
}
