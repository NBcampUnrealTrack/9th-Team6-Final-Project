// 생산 작업 형태로 진행되는 무기 강화의 시작과 완료를 다룹니다.
// 장비와 광석·작업대를 확인한 뒤 진행을 등록하고 결과를 장비에 반영합니다.

#include "Life/Production/ICProductionSubsystem.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Life/Production/ICAtlasAchievementLibrary.h"
#include "Life/Crafting/ICCraftingStation.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Framework/ICText.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"

// 강화할 장비와 광석, 작업대가 맞는지 확인하고 시간 경과가 필요한 작업을 등록합니다.
// 강화 성공 여부와 결과 적용은 작업 진행 기록과 연결됩니다.
bool UICProductionSubsystem::StartEnhancement(FGuid WeaponID,FName OreID,FName WorkAnchorID,UICInventoryComponent* Inventory,FGuid& JobID,FText& Reason)
{
    JobID.Invalidate();
    auto Fail=[&](const TCHAR* Key){Reason=ICText::Get(Key);return false;};
    if(!State||!Clock||!Definitions||!Inventory||!GetWorld())return Fail(TEXT("AtlasEnhanceUnavailable"));
    auto* PC=Cast<AICPlayerController>(GetWorld()->GetFirstPlayerController());
    if(!PC||PC->GetInventory()!=Inventory||PC->Menu!=TEXT("Station")||PC->ActiveWorkAnchor!=WorkAnchorID||PC->IsDead()||PC->bInCombat||PC->bInDialogue||PC->bInEvent||!PC->GetPawn())return Fail(TEXT("AtlasEnhanceUnavailable"));
    AICCraftingStation* Bench=nullptr;
    for(TActorIterator<AICCraftingStation> It(GetWorld());It;++It)if(It->WorkAnchorID==WorkAnchorID&&It->SupportsGemcraft()){Bench=*It;break;}
    if(!Bench||FVector::DistSquared(PC->GetPawn()->GetActorLocation(),Bench->GetActorLocation())>FMath::Square(350.f))return Fail(TEXT("AtlasEnhanceUnavailable"));
    if(!State->FlushParticipants())return false;
    auto Next=State->ExportState();
    for(const auto& Pair:Next.ProductionJobs)if(Pair.Value.WorkAnchorID==WorkAnchorID&&(Pair.Value.Status==EICProductionJobStatus::Running||Pair.Value.Status==EICProductionJobStatus::Ready))return Fail(TEXT("AtlasProductionQueueFull"));
    auto* Weapon=Next.Inventory.Bag.Slots.FindByPredicate([&](const auto& I){return I.InstanceID==WeaponID&&!I.IsEmpty()&&!I.bLocked;});
    FICDefinitionResult R;const auto* Item=Weapon?Definitions->Find<FICItemRow>(Weapon->ItemID,R):nullptr;
    const auto* Gear=Item?Definitions->Find<FICEquipmentRow>(Item->EquipmentID,R):nullptr;
    const auto* Rule=Gear?Definitions->Find<FICEnhancementRow>(Gear->EnhancementID,R):nullptr;
    if(!Weapon||!Item||Item->EquipSlot!=EPlayerEquipSlot::Weapon||!Gear||!Gear->bAtlasBalance||!Rule||Weapon->Count!=1||Weapon->Upgrade>=Rule->MaximumLevel)return Fail(TEXT("AtlasEnhancePickBag"));
    const int32 Level=Weapon->Upgrade+1;
    const auto* Step=Rule->Steps.FindByPredicate([&](const auto& S){return S.TargetLevel==Level;});
    if(!Step||Step->StationTier>Bench->StationTier||!Step->AllowedOreIDs.Contains(OreID)||Step->OreCount<=0||!FMath::IsFinite(Step->WorkSeconds)||Step->WorkSeconds<=0||!FMath::IsFinite(Step->SPCost)||Step->SPCost<0)return Fail(TEXT("AtlasEnhanceOreTier"));
    auto* Player=Next.Characters.Find(UICWorldStateSubsystem::PlayerId());
    if(!Player)return Fail(TEXT("AtlasEnhanceUnavailable"));
    if(Player->SP<Step->SPCost){PC->ShowHungerBubble();return Fail(TEXT("AtlasLifeNeedSP"));}
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(Definitions,Next.Job);
    if(!Staging->ApplySnapshot(Next.Inventory)||!Staging->Consume(OreID,Step->OreCount))return Fail(TEXT("AtlasEnhanceOreTier"));
    FICProductionJobState Job;Job.JobID=FGuid::NewGuid();Job.OwnerCharacterID=Player->CharacterId;Job.WorkAnchorID=WorkAnchorID;
    Job.ProductionID=FName(*FString::Printf(TEXT("PRD_ATLAS_ENHANCE_%02d"),Level));
    Job.bAtlasJob=Job.bEnhancementJob=Job.bCostsCommitted=true;Job.EnhancementWeapon=*Weapon;
    Job.EnhancementXP=Step->MasteryXP;Job.ReservedSP=Step->SPCost;Job.StartedAtPlaySecond=Clock->GetClock().PlaySecond;
    Job.DurationPlaySeconds=Step->WorkSeconds;Job.CompletesAtPlaySecond=Job.StartedAtPlaySecond+Step->WorkSeconds;
    FRandomStream Random(GetTypeHash(Job.JobID));Job.bEnhancementSucceeded=Random.FRand()<FMath::Clamp(Step->SuccessProbability,0.,1.);
    Next.Inventory=Staging->GetSnapshot();
    auto* Held=Next.Inventory.Bag.Slots.FindByPredicate([&](const auto& I){return I.InstanceID==WeaponID;});if(!Held)return false;*Held={};
    Player->SP-=Step->SPCost;Next.ProductionJobs.Add(Job.JobID,Job);
    if(!State->CommitGameplayTransaction(Next,Job.JobID))return false;
    RuntimeInventory=Inventory;JobID=Job.JobID;Reason=ICText::Get(TEXT("AtlasEnhanceStarted"));
    OnProductionChanged.Broadcast(JobID,Reason.ToString());return true;
}

bool UICProductionSubsystem::CompleteEnhancement(FGuid JobID,UICInventoryComponent* Inventory,FString& Reason)
{
    if(!State||!Clock||!Inventory||!State->FlushParticipants())return false;
    auto Next=State->ExportState();auto* Job=Next.ProductionJobs.Find(JobID);
    if(!Job||!Job->bEnhancementJob||Job->OwnerCharacterID!=UICWorldStateSubsystem::PlayerId()||Job->bResultsCommitted||Job->Status==EICProductionJobStatus::Cancelled||Clock->GetClock().PlaySecond<Job->CompletesAtPlaySecond)return false;
    auto Weapon=Job->EnhancementWeapon;if(Weapon.IsEmpty()||!Weapon.InstanceID.IsValid())return false;
    if(Job->bEnhancementSucceeded)++Weapon.Upgrade;
    if(Inventory->Insert(Next.Inventory.Bag,Weapon.ItemID,1,&Weapon)!=1){Reason=ICText::Get(TEXT("Life_BagFull")).ToString();return false;}
    if(!Job->bMasteryAwarded)GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>()->Award(Next,TEXT("craft"),Job->EnhancementXP);
    if(Job->bEnhancementSucceeded)
    {
        auto Event=UICAtlasAchievementLibrary::Make(JobID,TEXT("weapon_enhanced"),Weapon.ItemID,NAME_None,1,Weapon.Grade,Clock->GetClock().GameMinute);
        Event.Values.Add(TEXT("enhancementLevel"),FString::FromInt(Weapon.Upgrade));UICAtlasAchievementLibrary::Record(Next,Event);
    }
    Job->bMasteryAwarded=Job->bResultsCommitted=true;Job->Status=EICProductionJobStatus::Completed;
    Job->CompletionTransactionID=FGuid::NewGuid();const auto Receipt=Job->CompletionTransactionID;
    Reason=ICText::Get(Job->bEnhancementSucceeded?TEXT("AtlasEnhanceSuccess"):TEXT("AtlasEnhanceFailure")).ToString();
    if(!State->CommitGameplayTransaction(Next,Receipt))return false;
    OnProductionChanged.Broadcast(JobID,Reason);return true;
}
