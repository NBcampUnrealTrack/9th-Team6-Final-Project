#include "World/Warp/ICWarpStone.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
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
        "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing")));
    DiscoverySound=TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT(
        "/Game/IsekaiClass/Audio/SampleAudio/Strategy_Game_Sound_Pack/cues/Strategy_Game/Holy_Resurrection-001_Cue.Holy_Resurrection-001_Cue")));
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
                if (auto* Effect=DiscoveryEffect.LoadSynchronous())
                    UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,Effect,At);
                if (auto* Sound=DiscoverySound.LoadSynchronous()) UGameplayStatics::PlaySoundAtLocation(this,Sound,At);
                GetWorldTimerManager().SetTimer(DiscoveryMapTimer,
                    FTimerDelegate::CreateWeakLambda(Controller,[Controller,DestinationID]
                    {
                        if (Controller->Menu.IsEmpty() && !Controller->IsDead() && !Controller->bInCombat &&
                            !Controller->bInDialogue && !Controller->bInEvent) Controller->OpenPortalMap(DestinationID,true);
                    }),.48f,false);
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
