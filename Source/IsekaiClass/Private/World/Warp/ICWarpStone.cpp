// 맵에서 사용할 수 있는 워프 오브젝트와 지역 이동 안내를 연결합니다.
// 플레이어의 상호작용이 안전하게 목적지 선택과 파티 이동 요청으로 이어지도록 합니다.

#include "World/Warp/ICWarpStone.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "Engine/StaticMesh.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Quest/ICQuestSubsystem.h"
#include "UI/Framework/ICText.h"
#include "World/Warp/ICPartyWarpComponent.h"
#include "World/ICAtlasCatalog.h"

AICWarpStone::AICWarpStone()
{
    Action = TEXT("Warp");
    InteractionText = NSLOCTEXT("ICWarpStone", "Interaction", "워프 돌 조사하기");
    ArrivalPoint = CreateDefaultSubobject<USceneComponent>(TEXT("ArrivalPoint"));
    ArrivalPoint->SetupAttachment(Shape);
    ArrivalPoint->SetRelativeLocation(FVector(250, 0, 40));
    DiscoveryEffect=TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(TEXT(
        "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave")));
    DiscoveryRingEffect=TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(TEXT(
        "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle2.NS_Free_Magic_Circle2")));
    DiscoverySparkEffect=TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(TEXT(
        "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2.NS_Free_Magic_Hit2")));
    DiscoverySound=TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT(
        "/Game/IsekaiClass/Audio/SampleAudio/Strategy_Game_Sound_Pack/cues/Strategy_Game/Holy_Resurrection-001_Cue.Holy_Resurrection-001_Cue")));
}

void AICWarpStone::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);RefreshPortalAppearance();
}
void AICWarpStone::BeginPlay()
{
    Super::BeginPlay();RefreshPortalAppearance();
}
void AICWarpStone::RefreshPortalAppearance()
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Buildings/HouseModules/Decoration/SM_Farm_StonePost_01.SM_Farm_StonePost_01"));
    if(!Mesh||!Shape)return;
    const FTransform Arrival = ArrivalPoint->GetComponentTransform();
    Shape->SetStaticMesh(Mesh);Shape->EmptyOverrideMaterials();
    const auto Bounds=Mesh->GetBoundingBox();const double Scale=220./FMath::Max(1.,Bounds.GetSize().Z);
    Shape->SetRelativeScale3D(FVector(Scale));
    // Shape is the inherited root: never change its relative location (that would move the portal/warp endpoint).
    // Arrival offsets are world metres, independent of the decorative mesh's native scale.
    ArrivalPoint->AttachToComponent(GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
    ArrivalPoint->SetAbsolute(false,false,true);
    ArrivalPoint->SetWorldTransform(Arrival);
}
void AICWarpStone::PlayDiscoveryBurst()
{
    const auto Spawn=[this](TSoftObjectPtr<UNiagaraSystem> Asset,FVector Offset,float Scale,float Speed,float Life)
    {
        auto* System=Asset.LoadSynchronous();if(!System)return;
        auto* Effect=UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,System,GetActorLocation()+Offset,FRotator::ZeroRotator,FVector(Scale));
        if(!Effect)return;Effect->SetCustomTimeDilation(Speed);
        FTimerHandle Cleanup;GetWorldTimerManager().SetTimer(Cleanup,FTimerDelegate::CreateWeakLambda(Effect,[Effect]{Effect->DestroyComponent();}),Life,false);
    };
    Spawn(DiscoveryEffect,FVector(0,0,45),1.35f,2.5f,.8f);
    Spawn(DiscoveryRingEffect,FVector(0,0,15),.85f,3.f,.65f);
    Spawn(DiscoverySparkEffect,FVector(0,0,175),1.1f,2.f,.7f);
}

FName AICWarpStone::GetEffectiveWarpID() const
{
    if (AtlasRegionID.IsNone()) return WarpID;
    const auto* Region = ICAtlas::Region(AtlasRegionID);
    return Region ? Region->WarpID : NAME_None;
}

TArray<FString> AICWarpStone::GetAtlasRegionOptions() const
{
    TArray<FString> Options{TEXT("None")};
    for (FName ID : ICAtlas::RegionIDs()) Options.Add(ID.ToString());
    return Options;
}

bool AICWarpStone::TryInteract_Implementation(AICPlayerController* Controller)
{
    if (const auto* Quests = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICQuestSubsystem>() : nullptr;
        Controller && Quests && !Quests->GetActiveTradeQuest().IsNone())
    {
        Controller->ShowLocalized(ICText::Get(TEXT("Trade_PortalsLocked")));
        return true;
    }
    FString Reason;
    if (GetWorldTimerManager().IsTimerActive(DiscoveryMapTimer)) return true;
    AICPlayerCharacter* Player = Controller ? Cast<AICPlayerCharacter>(Controller->GetPawn()) : nullptr;
    const FName DestinationID = GetEffectiveWarpID();
    if (!Player || !Player->PartyWarp) Reason = TEXT("플레이어의 워프 기능을 찾을 수 없습니다.");
    else if (DestinationID.IsNone()) Reason = TEXT("포탈의 Atlas Region ID 또는 Warp ID를 확인하세요.");
    else
    {
        const bool bFirst=!Player->PartyWarp->IsWarpUnlocked(DestinationID);
        if (Player->PartyWarp->UnlockWarp(DestinationID, GetActorLocation(), Reason))
        {
            if (bFirst)
            {
                if (auto* Quests = GetGameInstance()->GetSubsystem<UICQuestSubsystem>())
                    Quests->RefreshAvailableQuests();
                Controller->ShowLocalized(NSLOCTEXT("ICWarp", "StoneRegistered", "워프 돌이 활성화되었습니다."));
                Controller->AutoSavePlayer();
            }
            if (bFirst && ICAtlas::RegionForWarp(DestinationID))
            {
                const FVector At=GetActorLocation()+FVector(0,0,62);
                PlayDiscoveryBurst();
                if (auto* Sound=DiscoverySound.LoadSynchronous()) UGameplayStatics::PlaySoundAtLocation(this,Sound,At);
                GetWorldTimerManager().SetTimer(DiscoveryMapTimer,
                    FTimerDelegate::CreateWeakLambda(Controller,[Controller,DestinationID]
                    {
                        if (Controller->Menu.IsEmpty() && !Controller->IsDead() && !Controller->bInCombat &&
                            !Controller->bInDialogue && !Controller->bInEvent) Controller->OpenPortalMap(DestinationID,true);
                    }),.7f,false);
            }
            else Controller->OpenPortalMap(DestinationID);
            return true;
        }
    }
    // The controller otherwise replaces a false return value with its generic
    // interaction error, hiding the useful warp-specific failure reason.
    if (Controller && !Reason.IsEmpty())
    {
        Controller->Show(FString::Printf(TEXT("[%s] %s"), *GetName(), *Reason));
        return true;
    }
    return false;
}

TArray<FName> AICWarpStone::GetUnlockedDestinations(AICPlayerCharacter* Player) const
{
    return Player && Player->PartyWarp ? Player->PartyWarp->GetUnlockedWarpIDs() : TArray<FName>();
}

bool AICWarpStone::WarpToDestination(AICPlayerCharacter* Player, FName DestinationWarpID, FString& OutReason)
{
    if (!Player || !Player->PartyWarp)
    {
        OutReason = TEXT("플레이어의 워프 기능을 찾을 수 없습니다.");
        return false;
    }
    return Player->PartyWarp->WarpParty(DestinationWarpID, ICAtlas::RegionForWarp(DestinationWarpID)?0:CostGold, OutReason);
}
