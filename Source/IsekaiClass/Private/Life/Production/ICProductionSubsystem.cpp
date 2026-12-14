// 제작·강화 등 시간이 걸리는 작업을 등록하고 완료합니다.
// 재료·조건 검증과 작업 상태를 관리하며 완료된 결과만 가방에 지급합니다.

#include "Life/Production/ICProductionSubsystem.h"
#include "Life/Production/ICBuiltInTools.h"
#include "Life/Production/ICConstructionCapacity.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Life/Production/ICLifeSkillBonuses.h"
#include "Life/Crafting/ICCraftingStation.h"
#include "UI/Framework/ICText.h"
#include "Debug/ICLog.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/World/ICAnchorRow.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Subsystems/SubsystemCollection.h"
#include "Quest/ICQuestSubsystem.h"
#include "Life/Production/ICAtlasAchievementLibrary.h"

namespace
{
void AwardRecipeCompletion(FICWorldState& Next,FICProductionJobState& Job,const FICRecipeRow* Recipe,UICDefinitionSubsystem* Definitions,UICLifeMasterySubsystem* Mastery,double Minute)
{
    if(Job.bMasteryAwarded||!Recipe||!Mastery)return;
    Mastery->Award(Next,Recipe->MasteryTrack,Recipe->CompletionMasteryXP);Job.bMasteryAwarded=true;
    FICDefinitionResult Lookup;
                    FICAtlasAchievementEvent E;E.ActionID=Job.JobID;E.Event=TEXT("recipe_completed");E.TargetID=Job.RecipeID;
                    E.Values.Add(TEXT("grade"),FString::Chr(TEXT("CBASR")[FMath::Clamp(Job.ResultGrade,0,4)]));
                    E.Values.Add(TEXT("quantity"),TEXT("1"));
                    if(!Recipe->Results.IsEmpty())if(const auto* Item=Definitions->Find<FICItemRow>(Recipe->Results[0].ItemID,Lookup))
                        if(const auto* Gear=Definitions->Find<FICEquipmentRow>(Item->EquipmentID,Lookup))E.Values.Add(TEXT("weaponFamily"),StaticEnum<EICWeaponFamily>()->GetNameStringByValue(int64(Gear->WeaponFamily)));
                    E.Values.Add(TEXT("gameDay"),FString::FromInt(FMath::FloorToInt(Minute/1440)));
                    E.Values.Add(TEXT("gameMinute"),FString::SanitizeFloat(FMath::Fmod(Minute,1440.)));
                    UICAtlasAchievementLibrary::Record(Next,E);
                    if(Recipe->ResultKind==EICProductionResultKind::HousingPart)
                    {
                        E.Event=TEXT("housing_piece_crafted");E.TargetID=Recipe->HousingVariant;E.Values.Add(TEXT("quantity"),FString::FromInt(Recipe->HousingCount));UICAtlasAchievementLibrary::Record(Next,E);
                    }
                    if(!Recipe->CreatedStationType.IsNone())
                    {E.Event=TEXT("station_completed");E.TargetID=Recipe->HousingVariant;UICAtlasAchievementLibrary::Record(Next,E);}
}

FName RecipeAnchor(UWorld* World, FName WorkAnchor)
{
    if (World && (WorkAnchor.ToString().StartsWith(TEXT("HOUSE_WORK_"))||WorkAnchor.ToString().StartsWith(TEXT("ATLAS_WORK_"))))
    {
        for (TActorIterator<AICCraftingStation> Station(World); Station; ++Station)
            if (Station->WorkAnchorID==WorkAnchor) return Station->RecipeAnchorID;
        return NAME_None;
    }
    return WorkAnchor;
}
}

void UICProductionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    IC_TRACE_FUNCTION();
    Super::Initialize(Collection);
    ConfigureServices(Collection.InitializeDependency<UICDefinitionSubsystem>(),Collection.InitializeDependency<UICWorldStateSubsystem>(),Collection.InitializeDependency<UICTimeSubsystem>());
}
void UICProductionSubsystem::ConfigureServices(UICDefinitionSubsystem* InDefinitions,UICWorldStateSubsystem* InState,UICTimeSubsystem* InClock)
{
    IC_TRACE_FUNCTION();
    if(Clock)Clock->OnPlaySecondsAdvanced.RemoveDynamic(this,&ThisClass::PlaySecondsAdvanced);
    Definitions=InDefinitions;State=InState;Clock=InClock;
    if(Clock)Clock->OnPlaySecondsAdvanced.AddUniqueDynamic(this,&ThisClass::PlaySecondsAdvanced);
    UE_LOG(LogICProduction, Verbose, TEXT("[Production.Configure] Definitions=%s State=%s Clock=%s"),*GetNameSafe(Definitions),*GetNameSafe(State),*GetNameSafe(Clock));
}
void UICProductionSubsystem::Deinitialize()
{ IC_TRACE_FUNCTION(); ConfigureServices(nullptr,nullptr,nullptr);RuntimeInventory.Reset();Super::Deinitialize(); }

void UICProductionSubsystem::PreviewRecipeWork(const FICRecipeRow& Recipe,double& SPCost,double& Duration) const
{
    auto Candidate=State->ExportState();
    ResolveRecipeWork(Recipe,Candidate,SPCost,Duration);
}

FICLifeSkillBonuses UICProductionSubsystem::ResolveRecipeWork(const FICRecipeRow& Recipe,FICWorldState& Candidate,double& SPCost,double& Duration) const
{
    const double Now=Clock->GetClock().PlaySecond;
    const auto SkillBonus=FICLifeSkillBonuses::Resolve(Candidate,Definitions,Now);
    SPCost=Recipe.SPCost;
    Duration=Recipe.WorkDurationPlaySeconds*SkillBonus.RecipeDuration(Recipe);
    if (Recipe.ResultKind==EICProductionResultKind::HousingPart&&Recipe.CreatedStationType.IsNone())
        GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>()->ConsumeActionBonus(Candidate,TEXT("build"),Now,SPCost,Duration);
    return SkillBonus;
}

bool UICProductionSubsystem::StartRecipe(FName RecipeID,FName WorkAnchorID,UICInventoryComponent* Inventory,FGuid& JobID,FString& Reason)
{
    return StartRecipeInternal(RecipeID,WorkAnchorID,Inventory,JobID,Reason,false);
}

bool UICProductionSubsystem::StartRecipeInternal(FName RecipeID,FName WorkAnchorID,UICInventoryComponent* Inventory,
    FGuid& JobID,FString& Reason,bool bExperiment)
{
    IC_TRACE_FUNCTION();
    JobID.Invalidate();Reason.Reset();
    auto Fail=[&](const TCHAR* Text){ IC_TRACE_FUNCTION();Reason=Text;UE_LOG(LogICProduction, Verbose, TEXT("[Production.Start.Rejected] Recipe=%s Anchor=%s Reason=%s"),*RecipeID.ToString(),*WorkAnchorID.ToString(),Text);return false;};FICDefinitionResult R;
    if(!Definitions||!State||!Clock||!Inventory)return Fail(*ICText::Get(TEXT("Native_1e038cacd7e3")).ToString());
    const auto* Recipe=Definitions->Find<FICRecipeRow>(RecipeID,R);
    const auto* Production=Recipe?Definitions->Find<FICProductionRow>(Recipe->ProductionID,R):nullptr;
    const FName BaseAnchor=RecipeAnchor(GetWorld(),WorkAnchorID);
    const auto* Anchor=Definitions->Find<FICAnchorRow>(BaseAnchor,R);
    if(!Recipe||!Production||!Anchor)return Fail(*ICText::Get(TEXT("Native_da3541bc00b0")).ToString());
    const bool Storage=Recipe->ResultKind==EICProductionResultKind::InstallStorage;
    const bool Housing=Recipe->ResultKind==EICProductionResultKind::HousingPart;
    if (FICHouseBuildState::IsRetiredConstructionRecipe(*Recipe))
        return Fail(*ICText::Get(TEXT("GardenUnavailableRecipe")).ToString());
    if((!Housing&&Recipe->ResultKind!=EICProductionResultKind::BagItems)||Production->ResultKind!=Recipe->ResultKind)
        return Fail(*ICText::Get(TEXT("Native_ed13b90bdcba")).ToString());
    if(!Recipe->UnlockConditions.IsEmpty()||!Production->StartConditions.IsEmpty())
        return Fail(*ICText::Get(TEXT("Native_adde31bc12cb")).ToString());
    if(!Production->WorkAnchorIDs.IsEmpty()&&!Production->WorkAnchorIDs.Contains(BaseAnchor))return Fail(*ICText::Get(TEXT("Native_fb46dc569135")).ToString());
    if (Recipe->StationTier > Anchor->WorkshopTier)
        return Fail(*NSLOCTEXT("ICCraft","TierUnavailable","상위 단계의 제작대가 필요합니다.").ToString());
    // Recipe DT owns the duration and SP cost of recipe jobs. Production rows
    // also serve other life activities and must not override these settings.
    if(!FMath::IsFinite(Recipe->WorkDurationPlaySeconds)||Recipe->WorkDurationPlaySeconds<0||!FMath::IsFinite(Recipe->SPCost)||Recipe->SPCost<0)
        return Fail(*ICText::Get(TEXT("Native_8420321993ee")).ToString());
    if(!State->FlushParticipants())return Fail(*ICText::Get(TEXT("Native_ed7cb0d52fdb")).ToString());
    FICWorldState Next=State->ExportState();
    if(Housing&&!ICConstructionCapacity::CanAdd(Next,Recipe->HousingVariant,Recipe->HousingCount))return Fail(*ICText::Get(FICHouseBuildState::IsFarmVariant(Recipe->HousingVariant)?TEXT("AtlasFarmCapacity"):TEXT("AtlasHousingCapacity")).ToString());
    if(!Next.bPlayerCreated)return Fail(*ICText::Get(TEXT("Native_44dad2d7eb9d")).ToString());
    if(Recipe->bDeprecated)return false;
    if(Recipe->bAtlasProduction)
    {
        auto* Mastery=GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>();
        if(!Mastery||Mastery->Resolve(Next,Recipe->MasteryTrack).Level<Recipe->RequiredMasteryLevel)
            return Fail(*ICText::Get(TEXT("AtlasProductionMasteryRequired")).ToString());
    }
    if((!bExperiment||Recipe->bRequiresRecipeDiscovery)&&!Recipe->bUnlockedByDefault&&!Next.UnlockedRecipeIDs.Contains(RecipeID))
        return Fail(*ICText::Get(TEXT("Native_3186c7959639")).ToString());
    if(!Recipe->RequiredDiscoveredItem.IsNone()&&!Next.Codex.AcquiredItemIDs.Contains(Recipe->RequiredDiscoveredItem))
        return Fail(*ICText::Get(TEXT("HouseThemePlanNeeded")).ToString());
    int32 Queued = 0;
    double FinishFrom = Clock->GetClock().PlaySecond;
    TMap<FGuid,int32> ReservedCounts;
    for (const auto& Pair:Next.ProductionJobs)
    {
        const auto& Pending = Pair.Value;
        if (Pending.OwnerCharacterID != UICWorldStateSubsystem::PlayerId() ||
            (Pending.Status != EICProductionJobStatus::Running && Pending.Status != EICProductionJobStatus::Ready)) continue;
        if (!Recipe->bCollectAtStation) return Fail(*ICText::Get(TEXT("Native_c6ffb67d4c4b")).ToString());
        if (Pending.WorkAnchorID == WorkAnchorID)
        {
            ++Queued;
            FinishFrom = FMath::Max(FinishFrom,Pending.CompletesAtPlaySecond);
        }
        for (const auto& Material:Pending.Materials)
            if (Material.Timing!=EICProductionMaterialTiming::ConsumeAtStart || !Pending.bCostsCommitted)
                ReservedCounts.FindOrAdd(Material.ItemInstanceID) += Material.Count;
    }
    if (Queued >= 1) return Fail(*ICText::Get(TEXT("AtlasProductionQueueFull")).ToString());
    double ActionSP,ActionDuration;
    const auto SkillBonus=ResolveRecipeWork(*Recipe,Next,ActionSP,ActionDuration);
    auto* Player=Next.Characters.Find(UICWorldStateSubsystem::PlayerId());
    if(!Player||Player->HP<=0||Player->IsDowned())return Fail(*ICText::Get(TEXT("Native_f17087bb7433")).ToString());
    if(Player->SP<ActionSP)
    {
        if(const auto* Pawn=Cast<APawn>(Inventory->GetOwner()))
            if(auto* Controller=Cast<AICPlayerController>(Pawn->GetController())) Controller->ShowHungerBubble();
        return Fail(*ICText::Get(TEXT("AtlasLifeNeedSP")).ToString());
    }
    if(Recipe->RequiredMainStatValue>0&&Player->MainStats.Get(Recipe->RequiredMainStat)<Recipe->RequiredMainStatValue)return Fail(TEXT("제작에 필요한 능력치가 부족합니다."));
    for(const auto& Tool:Recipe->Tools)if(!ICBuiltInTools::IsTool(Tool.ItemID)&&(!Definitions->Find<FICItemRow>(Tool.ItemID,R)||Tool.Count<=0||Inventory->CountItem(Tool.ItemID)<Tool.Count))
        return Fail(*ICText::Get(TEXT("Native_b6a433a1e2f6")).ToString());
    for(const auto& Tool:Production->Tools)if(!ICBuiltInTools::IsTool(Tool.ItemID)&&(!Definitions->Find<FICItemRow>(Tool.ItemID,R)||Tool.Count<=0||Inventory->CountItem(Tool.ItemID)<Tool.Count))
        return Fail(*ICText::Get(TEXT("Native_7cfdcdab4ecb")).ToString());

    if((Recipe->Ingredients.IsEmpty()&&Recipe->IngredientGroups.IsEmpty())||(!Storage&&!Housing&&Recipe->Results.IsEmpty()))return Fail(*ICText::Get(TEXT("Native_adb58b3f2cfa")).ToString());
    TMap<FName,int64> Costs;
    for(const auto& Cost:Recipe->Ingredients)
    {
        if(Cost.Count<=0||!Definitions->Find<FICItemRow>(Cost.ItemID,R))return Fail(*ICText::Get(TEXT("Native_4c18c41902f5")).ToString());
        Costs.FindOrAdd(Cost.ItemID)+=Cost.Count;if(Costs[Cost.ItemID]>MAX_int32)return Fail(*ICText::Get(TEXT("Native_be3592e134a1")).ToString());
    }
    FICInventoryState Preview=Next.Inventory;
    for (auto& Item:Preview.Bag.Slots)
    {
        Item.Count -= ReservedCounts.FindRef(Item.InstanceID);
        if (Item.Count <= 0) Item = FPlayerItemInstance();
    }
    for(const auto& Cost:Costs)if(!Inventory->Remove(Preview.Bag,Cost.Key,Cost.Value))return Fail(*ICText::Get(TEXT("Native_1a362c4b1158")).ToString());
    for(const auto& Group:Recipe->IngredientGroups)
    {
        if(Group.Count<=0||Group.ItemIDs.IsEmpty())return Fail(TEXT("재료 그룹 설정을 확인하세요."));
        int32 Remaining=Group.Count;TSet<FName> Seen;
        for(FName ID:Group.ItemIDs)
        {
            if(Seen.Contains(ID)||!Definitions->Find<FICItemRow>(ID,R))return Fail(TEXT("재료 그룹의 아이템 설정을 확인하세요."));
            Seen.Add(ID);int64 Available=0;
            for(const auto& Item:Preview.Bag.Slots)if(!Item.IsEmpty()&&!Item.bLocked&&Item.ItemID==ID)Available+=Item.Count;
            const int32 Take=static_cast<int32>(FMath::Min<int64>(Remaining,Available));
            if(Take>0)
            {
                Costs.FindOrAdd(ID)+=Take;if(Costs[ID]>MAX_int32||!Inventory->Remove(Preview.Bag,ID,Take))return Fail(TEXT("재료 수량 설정을 확인하세요."));
                Remaining-=Take;
            }
        }
        if(Remaining>0)return Fail(*FText::Format(NSLOCTEXT("ICCraft","GroupMissing","{0} 재료가 부족합니다. 합계 {1}개가 필요합니다."),Group.DisplayName,FText::AsNumber(Group.Count)).ToString());
    }
    for(const auto& Result:Recipe->Results)
    {
        if(Housing)break;
        const auto* Item=Definitions->Find<FICItemRow>(Result.ItemID,R);
        if(!Item||Item->Kind==EPlayerItemKind::Quest||Result.Count<=0||Inventory->Insert(Preview.Bag,Result.ItemID,Result.Count)!=Result.Count)
            return Fail(*ICText::Get(TEXT("Native_d290b2e0fe80")).ToString());
    }
    FICProductionJobState Job;Job.JobID=FGuid::NewGuid();Job.OwnerCharacterID=Player->CharacterId;
    Job.RecipeID=RecipeID;Job.ProductionID=Recipe->ProductionID;Job.WorkAnchorID=WorkAnchorID;
    Job.StartedAtPlaySecond=Clock->GetClock().PlaySecond;Job.CompletesAtPlaySecond=FinishFrom+ActionDuration;

    Job.ReservedSP=ActionSP;
    Job.bAtlasJob=Recipe->bAtlasProduction;Job.DurationPlaySeconds=ActionDuration;
    Job.bCostsCommitted=true;
    if(Job.bCostsCommitted)Player->SP-=ActionSP;
    for(const auto& Cost:Costs)
    {
        int32 Remaining=Cost.Value;
        for(const auto& Item:Next.Inventory.Bag.Slots)if(Item.ItemID==Cost.Key&&!Item.bLocked&&Remaining>0)
        {
            const int32 Available = Item.Count - ReservedCounts.FindRef(Item.InstanceID);
            if (Available <= 0) continue;
            FICMaterialReservationState Reservation;Reservation.ItemInstanceID=Item.InstanceID;Reservation.ItemID=Item.ItemID;
            Reservation.Count=FMath::Min(Remaining,Available);Job.Materials.Add(Reservation);Remaining-=Reservation.Count;
        }
        if(Remaining)return Fail(*ICText::Get(TEXT("Native_7be88f327b17")).ToString());
    }
    if(Job.bAtlasJob)
    {
        double WeightedGrade=0;int32 Count=0;
        for(auto& Material:Job.Materials)
        {
            auto* Item=Next.Inventory.Bag.Slots.FindByPredicate([&](const auto& I){return I.InstanceID==Material.ItemInstanceID;});
            if(!Item||Item->Count<Material.Count)return false;
            Count+=Material.Count;WeightedGrade+=FMath::Clamp(Item->Grade,0,4)*Material.Count;
            Item->Count-=Material.Count;if(Item->Count==0)*Item=FPlayerItemInstance();
            Material.Timing=EICProductionMaterialTiming::ConsumeAtStart;
        }
        auto Rank=GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>()->Resolve(Next,Recipe->MasteryTrack);
        if(Recipe->bMaterialQualityAffectsResult&&Count>0&&Rank.RanchGradeWeights.Num()==5)
        {
            for(int32 Step=0;Step<WeightedGrade/Count;++Step)
            {const auto Base=Rank.RanchGradeWeights;for(int32 G=0;G<5;++G)Rank.RanchGradeWeights[G]=Base[G]*(G==4?1:.8)+(G>0?Base[G-1]*.2:0);}
        }
        FRandomStream Random(GetTypeHash(Job.JobID));Job.ResultGrade=Recipe->bRollResultGrade?UICLifeMasterySubsystem::RollMaterialGrade(Rank,Random.FRand()):0;
        if(Recipe->bRollResultGrade&&Random.FRand()<SkillBonus.RecipeQuality(*Recipe))Job.ResultGrade=FMath::Min(4,Job.ResultGrade+1);
    }
    Next.ProductionJobs.Add(Job.JobID,Job);
    if(!Inventory->ValidateSnapshot(Next.Inventory)||!State->CommitGameplayTransaction(Next,Job.JobID))return Fail(*ICText::Get(TEXT("Native_a03ef09e44cf")).ToString());
    RuntimeInventory=Inventory;JobID=Job.JobID;
    if(Job.bAtlasJob)PlaySecondsAdvanced(0);
    UE_LOG(LogICProduction, Log, TEXT("[Production.Started] Job=%s Recipe=%s Anchor=%s CompleteAt=%.2f SPCost=%.2f"),*JobID.ToString(),*RecipeID.ToString(),*WorkAnchorID.ToString(),Job.CompletesAtPlaySecond,Job.ReservedSP);OnProductionChanged.Broadcast(JobID,ICText::Get(TEXT("Production_Started")).ToString());return true;
}

bool UICProductionSubsystem::StartExperiment(const TArray<FName>& Ingredients,EPlayerRecipeType Type,
    FName WorkAnchorID,UICInventoryComponent* Inventory,FGuid& JobID,FString& Reason)
{
    JobID.Invalidate();
    Reason.Reset();
    if (!State || !Definitions || !Inventory || Ingredients.IsEmpty() || Ingredients.Num() > 5) return false;
    for(const auto& Pair:State->ExportState().ProductionJobs)
        if(Pair.Value.WorkAnchorID==WorkAnchorID&&(Pair.Value.Status==EICProductionJobStatus::Running||Pair.Value.Status==EICProductionJobStatus::Ready))
        {Reason=ICText::Get(TEXT("AtlasProductionQueueFull")).ToString();return false;}
    const FName BaseAnchor=RecipeAnchor(GetWorld(),WorkAnchorID);
    const FString AnchorName=BaseAnchor.ToString();
    const bool bSingle=Type!=EPlayerRecipeType::Cook||AnchorName.Contains(TEXT("_SMOKE_"))||
        AnchorName.Contains(TEXT("_FERMENT_"))||AnchorName.Contains(TEXT("_DRY_"));
    if(bSingle&&Ingredients.Num()>1){Reason=ICText::Get(TEXT("AtlasSingleProcessingInput")).ToString();return false;}
    TMap<FName,int32> Picked;
    FICDefinitionResult Result;
    for (FName ID:Ingredients)
    {
        const auto* Item = Inventory->Find(ID);
        if (!Item || Item->Kind == EPlayerItemKind::Quest || Item->Kind == EPlayerItemKind::Equipment) return false;
        ++Picked.FindOrAdd(ID);
    }
    TArray<FName> IDs;
    if (!Definitions->GetDefinitionIDs(EICDefinitionType::Recipe,IDs).bSuccess) return false;
    bool bMatchesOtherStation=false;
    for (FName ID:IDs)
    {
        const auto* Row = Definitions->Find<FICRecipeRow>(ID,Result);
        if (!Row || !Row->bExperimental || Row->Type != Type || Row->Ingredients.Num() != Picked.Num()) continue;
        if (Row->Ingredients.ContainsByPredicate([&Picked](const FICItemAmount& Item)
            { return Picked.FindRef(Item.ItemID) != Item.Count; })) continue;
        const auto* Production = Definitions->Find<FICProductionRow>(Row->ProductionID,Result);
        if (!Production || !Production->WorkAnchorIDs.Contains(BaseAnchor))
        {
            bMatchesOtherStation=true;
            continue;
        }
        return StartRecipeInternal(ID,WorkAnchorID,Inventory,JobID,Reason,true);
    }
    Reason=(bMatchesOtherStation?NSLOCTEXT("ICCraft","ExperimentNeedsStation","이 조합에 맞는 제작대 또는 상위 단계가 필요합니다."):
        ICText::Get(TEXT("AtlasUnknownRecipe"))).ToString();
    return false;
}

// 등록된 작업 ID가 실제로 완료될 조건인지 확인한 뒤 결과를 가방에 보냅니다.
// 진행 중으로 남은 작업이나 잘못된 대상은 완료 요청만으로 결과를 받지 않습니다.
bool UICProductionSubsystem::CompleteJob(FGuid JobID,UICInventoryComponent* Inventory,FString& Reason)
{
    return CompleteJobInternal(JobID,Inventory,Reason,nullptr);
}

bool UICProductionSubsystem::CompleteJobWithReceipt(FGuid JobID,UICInventoryComponent* Inventory,FString& Reason,TArray<FICItemAmount>& Rewards)
{
    Rewards.Reset();
    return CompleteJobInternal(JobID,Inventory,Reason,&Rewards);
}

bool UICProductionSubsystem::CompleteJobInternal(FGuid JobID,UICInventoryComponent* Inventory,FString& Reason,TArray<FICItemAmount>* Receipt)
{
    IC_TRACE_FUNCTION();
    Reason.Reset();auto Fail=[&](const TCHAR* Text){ IC_TRACE_FUNCTION();Reason=Text;UE_LOG(LogICProduction, Verbose, TEXT("[Production.Complete.Rejected] Job=%s Reason=%s"),*JobID.ToString(),Text);return false;};FICDefinitionResult R;
    if(!State||!Clock||!Definitions||!Inventory)return Fail(*ICText::Get(TEXT("Native_1e038cacd7e3")).ToString());
    if(!State->FlushParticipants())return Fail(*ICText::Get(TEXT("Native_ed7cb0d52fdb")).ToString());
    FICWorldState Next=State->ExportState();auto* Job=Next.ProductionJobs.Find(JobID);
    if(!Job || Job->Status==EICProductionJobStatus::Cancelled || Job->Status==EICProductionJobStatus::Completed)return Fail(*ICText::Get(TEXT("Native_2003cd00007c")).ToString());
    if(Clock->GetClock().PlaySecond<Job->CompletesAtPlaySecond)return Fail(*ICText::Get(TEXT("Native_b7ee8700f83d")).ToString());
    if(Job->bEnhancementJob)return CompleteEnhancement(JobID,Inventory,Reason);
    const auto* Recipe=Definitions->Find<FICRecipeRow>(Job->RecipeID,R);
    const auto* Production=Definitions->Find<FICProductionRow>(Job->ProductionID,R);
    if(!Recipe||!Production||Recipe->ProductionID!=Job->ProductionID||(Recipe->ResultKind!=EICProductionResultKind::BagItems&&Recipe->ResultKind!=EICProductionResultKind::InstallStorage&&Recipe->ResultKind!=EICProductionResultKind::HousingPart)||(Recipe->ResultKind==EICProductionResultKind::BagItems&&Recipe->Results.IsEmpty()))
        return Fail(*ICText::Get(TEXT("Native_9bd6a6be260b")).ToString());
    if(Job->OwnerCharacterID!=UICWorldStateSubsystem::PlayerId())return Fail(*ICText::Get(TEXT("Native_0b3335415e48")).ToString());
    if(Recipe->ResultKind==EICProductionResultKind::InstallStorage)
    {
        if(Recipe->RequiredExtraStorage<0||Recipe->RequiredExtraStorage>=2||Next.ProgressionStages.FindRef(TEXT("PLAYER_STORAGE"))!=Recipe->RequiredExtraStorage||Next.Inventory.Storage.Contains(Recipe->InstalledContainerID)||Recipe->InstallationAnchorIDs.Num()!=1||Recipe->StorageCapacityAdded!=40)return Fail(TEXT("창고 설치 상태가 변경되었습니다."));
        Next.Inventory.Storage.Add(Recipe->InstalledContainerID).Slots.SetNum(40);
        auto& Installed=Next.StorageInstallations.Add(Recipe->InstallationAnchorIDs[0]);Installed.HomeID=Recipe->HomeID;Installed.ContainerID=Recipe->InstalledContainerID;Installed.ProductionID=Recipe->ProductionID;
        Next.ProgressionStages.Add(TEXT("PLAYER_STORAGE"),Recipe->RequiredExtraStorage+1);
    }
    if(!Job->bCostsCommitted)
    {
        auto* Owner=Next.Characters.Find(Job->OwnerCharacterID);
        if(!Owner||Owner->SP<Job->ReservedSP||Next.Gold<Job->ReservedGold)return Fail(*ICText::Get(TEXT("Native_bf04650a49c0")).ToString());
        Owner->SP-=Job->ReservedSP;Next.Gold-=Job->ReservedGold;
    }

    for(const auto& Reserved:Job->Materials)
    {
        if(Reserved.Timing==EICProductionMaterialTiming::ConsumeAtStart&&Job->bCostsCommitted)continue;
        auto* Item=Next.Inventory.Bag.Slots.FindByPredicate([&](const auto& I){ IC_TRACE_FUNCTION();return I.InstanceID==Reserved.ItemInstanceID;});
        if (!Item)
            for (auto& Container : Next.Inventory.Storage)
                if (Container.Key.ToString().StartsWith(TEXT("PlayerBagOverflow_")))
                    if ((Item=Container.Value.Slots.FindByPredicate([&](const auto& I){return I.InstanceID==Reserved.ItemInstanceID;}))) break;
        if(!Item||Item->ItemID!=Reserved.ItemID||Item->bLocked||Item->Count<Reserved.Count||!Inventory->Find(Item->ItemID))return Fail(*ICText::Get(TEXT("Native_b7bed5bf8b3c")).ToString());
        Item->Count-=Reserved.Count;if(Item->Count==0)*Item=FPlayerItemInstance();
    }
    TArray<FICItemAmount> Rewards = Recipe->Results;
    if(Recipe->ResultKind==EICProductionResultKind::HousingPart)
    {
        if(!ICConstructionCapacity::CanAdd(Next,Recipe->HousingVariant,Recipe->HousingCount,JobID))return Fail(*ICText::Get(FICHouseBuildState::IsFarmVariant(Recipe->HousingVariant)?TEXT("AtlasFarmCapacity"):TEXT("AtlasHousingCapacity")).ToString());
        Next.PlayerHouse.ConstructionStock.FindOrAdd(Recipe->HousingVariant)+=Recipe->HousingCount;Rewards.Reset();
    }
    if (!Recipe->GemOutputs.IsEmpty() && GetGameInstance())
    {
        auto* Mastery = GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>();
        if (!Mastery) return false;
        const auto Rank = Mastery->Resolve(Next,TEXT("gem"));
        FRandomStream Random(GetTypeHash(JobID));
        FICItemAmount Output;
        Output.Count = 1;
        Output.ItemID = TEXT("ITM_NEW_FAILED_CRAFT");
        if (Random.FRand() < Rank.GemSuccessChance)
        {
            const float GradeRoll = Random.FRand();
            const float Top = .02f + .01f*(Rank.Level-1);
            const float Rare = .12f + .01f*(Rank.Level-1);
            const int32 Grade = GradeRoll < Top ? 2 : GradeRoll < Top+Rare ? 1 : 0;
            float Weight = 0;
            for (const auto& Candidate:Recipe->GemOutputs)
                if (Candidate.GradeIndex==Grade) Weight += FMath::Max(0.f,Candidate.Weight);
            float Roll = Random.FRand()*Weight;
            for (const auto& Candidate:Recipe->GemOutputs)
            {
                if (Candidate.GradeIndex != Grade || Candidate.Weight <= 0) continue;
                Roll -= Candidate.Weight;
                if (Roll < 0) { Output.ItemID = Candidate.ItemID; break; }
            }
        }
        Rewards = {Output};
    }
    for(const auto& Result:Rewards)
    {
        FPlayerItemInstance Graded;
        const FPlayerItemInstance* Original=nullptr;
        if(Job->bAtlasJob&&Recipe->bRollResultGrade)
        {
            Graded.ItemID=Result.ItemID;Graded.Count=1;Graded.InstanceID=FGuid::NewGuid();Graded.Grade=Job->ResultGrade;Graded.bSelfCrafted=true;Original=&Graded;
        }
        if(Result.Count<=0||Inventory->Insert(Next.Inventory.Bag,Result.ItemID,Result.Count,Original)!=Result.Count)
            return Fail(*ICText::Get(TEXT("Native_58afefb41c27")).ToString());
    }
    Job->Status=EICProductionJobStatus::Completed;Job->bResultsCommitted=Job->bCostsCommitted=true;Job->CompletionTransactionID=FGuid::NewGuid();
    const FGuid Transaction=Job->CompletionTransactionID;
    if (Recipe->bExperimental) Next.UnlockedRecipeIDs.Add(Recipe->RecipeID);
    if (auto* GI = GetGameInstance())
    {
        const FName Track = !Recipe->MasteryTrack.IsNone() ? Recipe->MasteryTrack :
            Production->Activity==EICLifeActivity::Cooking ? TEXT("cook") : TEXT("craft");
        AwardRecipeCompletion(Next,*Job,Recipe,Definitions,GI->GetSubsystem<UICLifeMasterySubsystem>(),Clock->GetClock().GameMinute);
    }
    if(!Inventory->ValidateSnapshot(Next.Inventory)||!State->CommitGameplayTransaction(Next,Transaction))return Fail(*ICText::Get(TEXT("Native_92ba81004379")).ToString());
    if(Receipt)*Receipt=Rewards;
    UE_LOG(LogICProduction, Log, TEXT("[Production.Completed] Job=%s Transaction=%s"),*JobID.ToString(),*Transaction.ToString());
    if (!Rewards.IsEmpty()) State->OnItemsReceived.Broadcast(Rewards);
    if (UICQuestSubsystem* Quests = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICQuestSubsystem>() : nullptr)
    {
        Quests->ReportObjectiveEvent(EICQuestObjectiveType::Craft, Job->RecipeID, 1, JobID,
            Production->Activity, Rewards.IsEmpty()?NAME_None:Rewards[0].ItemID);
    }
    OnProductionChanged.Broadcast(JobID,ICText::Get(TEXT("Production_Complete")).ToString());return true;
}

bool UICProductionSubsystem::CancelJob(FGuid JobID)
{
    IC_TRACE_FUNCTION();
    if(!State)return false;FICWorldState Next=State->ExportState();auto* Job=Next.ProductionJobs.Find(JobID);
    if(!Job||Job->Status==EICProductionJobStatus::Completed||Job->Status==EICProductionJobStatus::Cancelled)return false;
    // A weapon is held by its workbench until collection; cancellation cannot destroy it or reroll the result.
    if(Job->bEnhancementJob)return false;
    Job->Status=EICProductionJobStatus::Cancelled;
    if(!State->CommitGameplayTransaction(Next,FGuid::NewGuid()))return false;
    UE_LOG(LogICProduction, Log, TEXT("[Production.Cancelled] Job=%s: 예약 재료 해제"),*JobID.ToString());OnProductionChanged.Broadcast(JobID,ICText::Get(TEXT("Production_Cancelled")).ToString());return true;
}

void UICProductionSubsystem::PlaySecondsAdvanced(double Seconds)
{
    IC_TRACE_FUNCTION();
    if(!State||!Clock)return;
    UICInventoryComponent* Inventory=RuntimeInventory.Get();
    if(!Inventory&&GetWorld())if(auto* PC=Cast<AICPlayerController>(GetWorld()->GetFirstPlayerController()))Inventory=PC->GetInventory();
    if(!Inventory)return;
    // Each station owns one job, including completed goods awaiting collection.
    // Materials/SP and the result quality were committed when the job was started.
    {
        auto Next=State->ExportState();bool Changed=false;
        TArray<FGuid> Ordered;for(const auto& Pair:Next.ProductionJobs)if(Pair.Value.bAtlasJob&&Pair.Value.Status==EICProductionJobStatus::Running)Ordered.Add(Pair.Key);
        for(FGuid ID:Ordered)
        {
            auto& Job=Next.ProductionJobs[ID];FICDefinitionResult Lookup;
            if(Job.bEnhancementJob)
            {
                if(Clock->GetClock().PlaySecond>=Job.CompletesAtPlaySecond){Job.Status=EICProductionJobStatus::Ready;Changed=true;}
                continue;
            }
            const auto* Recipe=Definitions->Find<FICRecipeRow>(Job.RecipeID,Lookup);if(!Recipe)continue;
            auto* Mastery=GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>();
            const double Now = Clock->GetClock().PlaySecond;
            const double Scheduled = Job.CompletesAtPlaySecond - Job.StartedAtPlaySecond;
            if (Recipe->Type == EPlayerRecipeType::Cook && Scheduled - Recipe->WorkDurationPlaySeconds > .001
                && Recipe->WorkDurationPlaySeconds > 0.0 && Now < Job.CompletesAtPlaySecond)
            {
                // Keep the work already done when loading a job created with the old cooking times.
                const double Progress = FMath::Clamp((Now - Job.StartedAtPlaySecond) / Scheduled, 0., 1.);
                Job.DurationPlaySeconds = Recipe->WorkDurationPlaySeconds;
                Job.StartedAtPlaySecond = FMath::Max(0., Now - Progress * Job.DurationPlaySeconds);
                Job.CompletesAtPlaySecond = Job.StartedAtPlaySecond + Job.DurationPlaySeconds;
                Changed = true;
            }
            if(Now>=Job.CompletesAtPlaySecond)
            {
                Job.Status=EICProductionJobStatus::Ready;
                AwardRecipeCompletion(Next,Job,Recipe,Definitions,Mastery,Clock->GetClock().GameMinute);
                Changed=true;continue;
            }

        }
        if(Changed)State->CommitGameplayTransaction(Next,FGuid::NewGuid());
    }
    const FICWorldState Snapshot=State->ExportState();
    for(const auto& Pair:Snapshot.ProductionJobs)
    {
        if(Pair.Value.bAtlasJob)continue;
        if(Pair.Value.OwnerCharacterID!=UICWorldStateSubsystem::PlayerId())continue;
        if(Pair.Value.Status!=EICProductionJobStatus::Running||Clock->GetClock().PlaySecond<Pair.Value.CompletesAtPlaySecond)continue;
        FString Reason;
        FICDefinitionResult Result;
        const auto* Recipe = Definitions ? Definitions->Find<FICRecipeRow>(Pair.Value.RecipeID,Result) : nullptr;
        if ((Recipe && Recipe->bCollectAtStation) || !CompleteJob(Pair.Key,Inventory,Reason))
        {
            FICWorldState Next=State->ExportState();auto* Job=Next.ProductionJobs.Find(Pair.Key);
            if(Job&&Job->Status==EICProductionJobStatus::Running)
            {Job->Status=EICProductionJobStatus::Ready;if(State->CommitGameplayTransaction(Next,FGuid::NewGuid())){UE_LOG(LogICProduction, Warning, TEXT("[Production.Ready] Job=%s 완료 보류: %s"),*Pair.Key.ToString(),*Reason);OnProductionChanged.Broadcast(Pair.Key,Reason);}}
        }
    }
}
