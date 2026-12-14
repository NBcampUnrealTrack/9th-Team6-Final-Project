// NPC 상점의 가격 확인, 구매·판매 요청과 거래 결과를 관리합니다.
// 거래 전에 아이템과 골드를 확인하고 가방·상점 상태를 맞춥니다.

#include "NPC/LifeNPC/ICShopSubsystem.h"
#include "NPC/Schedule/ICNPCScheduleLibrary.h"
#include "UI/Framework/ICText.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/NPC/ICNPCRow.h"
#include "Data/Rows/NPC/ICScheduleRow.h"
#include "Data/Rows/NPC/ICServiceRow.h"
#include "Data/Rows/NPC/ICShopRow.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Inventory/Types/ICGradePricing.h"
#include "Life/Production/ICLifeSkillBonuses.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/GameInstance.h"
#include "Debug/ICLog.h"

namespace ICShopCart
{
bool EntryUnlocked(const FICShopEntry& Entry,const FICWorldState& State)
{
    return Entry.RequiredRegionID.IsNone() || Entry.RequiredRegionID==TEXT("R01") || State.DiscoveredRegionIDs.Contains(Entry.RequiredRegionID);
}

TMap<FGuid,int32> Reservations(const FICWorldState& State)
{
    TMap<FGuid,int32> Counts;
    for(const auto& Pair:State.ProductionJobs)if(Pair.Value.Status==EICProductionJobStatus::Running||Pair.Value.Status==EICProductionJobStatus::Ready)
        for(const auto& Cost:Pair.Value.Materials)if(Cost.Timing!=EICProductionMaterialTiming::ConsumeAtStart||!Pair.Value.bCostsCommitted)Counts.FindOrAdd(Cost.ItemInstanceID)+=Cost.Count;
    return Counts;
}

bool SelectSale(FICWorldState& State,const FICItemRow& Item,FName ItemID,int32 Count,int64& Total,double Multiplier=1.)
{
    Total=0;if(Count<=0||!Item.bCanSell||Item.SellPrice<=0||Item.Kind==EPlayerItemKind::Quest)return false;
    const auto Reserved=Reservations(State);TArray<int32> Slots;
    for(int32 Index=0;Index<State.Inventory.Bag.Slots.Num();++Index)
    {
        const auto& Slot=State.Inventory.Bag.Slots[Index];
        if(Slot.ItemID==ItemID&&!Slot.bLocked&&Slot.Count>Reserved.FindRef(Slot.InstanceID))Slots.Add(Index);
    }
    // Deterministic order gives the same quotation and removal, retaining higher grades first.
    Slots.StableSort([&](int32 A,int32 B){return State.Inventory.Bag.Slots[A].Grade<State.Inventory.Bag.Slots[B].Grade;});
    int32 Remaining=Count;
    for(int32 Index:Slots)
    {
        auto& Slot=State.Inventory.Bag.Slots[Index];
        const int32 Take=FMath::Min(Remaining,FMath::Max(0,Slot.Count-Reserved.FindRef(Slot.InstanceID)));
        const int32 Price=(Item.Kind==EPlayerItemKind::Material || Item.Kind==EPlayerItemKind::Equipment || Item.bAtlasFood) && Item.CropID.IsNone()
            ? ICGradePricing::MaterialSalePrice(Item.SellPrice,Slot.Grade) : Item.SellPrice;
        Total+=int64(FMath::FloorToDouble(Price*FMath::Clamp(Multiplier,1.,1.15)))*Take;Slot.Count-=Take;Remaining-=Take;
        if(Slot.Count==0)Slot=FPlayerItemInstance();
        if(Remaining==0)return true;
    }
    Total=0;return false;
}
}

int32 UICShopSubsystem::GetSellableCount(AICPlayerController* Player,FName ItemID) const
{
    if(!Player||!Player->GetWorldState())return 0;const auto State=Player->GetWorldState()->ExportState();const auto Reserved=ICShopCart::Reservations(State);int32 Count=0;
    for(const auto& Slot:State.Inventory.Bag.Slots)if(Slot.ItemID==ItemID&&!Slot.bLocked)Count+=FMath::Max(0,Slot.Count-Reserved.FindRef(Slot.InstanceID));return Count;
}
bool UICShopSubsystem::GetSellQuote(AICPlayerController* Player,FName ItemID,int32 Count,int64& Total) const
{
    Total=0;auto* Inventory=Player?Player->GetInventory():nullptr;auto* State=Player?Player->GetWorldState():nullptr;
    const auto* Item=Inventory?Inventory->Find(ItemID):nullptr;if(!State||!Item)return false;
    auto Snapshot=State->ExportState();
    const auto Bonus=FICLifeSkillBonuses::Resolve(Snapshot,Inventory->GetDefinitions(),GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond);
    return ICShopCart::SelectSale(Snapshot,*Item,ItemID,Count,Total,Bonus.Sell);
}
bool UICShopSubsystem::Checkout(AICPlayerController* Player,FName ServiceID,const TArray<FICItemAmount>& Cart,bool bSell,FText& Reason)
{
    Reason=FText::GetEmpty();auto Fail=[&](const TCHAR* Text){Reason=FText::FromString(Text);return false;};
    auto* State=Player?Player->GetWorldState():nullptr;auto* Inventory=Player?Player->GetInventory():nullptr;
    if(!State||!Inventory||Cart.IsEmpty()||Player->IsDead())return Fail(TEXT("장바구니를 확인하세요."));
    TArray<FICShopOffer> Offers;FString Failure;if(!GetOffers(ServiceID,Offers,Failure)){Reason=FText::FromString(Failure);return false;}
    if(!State->FlushParticipants())return Fail(TEXT("현재 상태를 확인할 수 없습니다."));
    auto Next=State->ExportState();TMap<FName,int64> Counts;int64 Total=0;
    const auto Bonus=FICLifeSkillBonuses::Resolve(Next,Inventory->GetDefinitions(),GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond);
    for(const auto& Line:Cart){if(Line.ItemID.IsNone()||Line.Count<=0||Line.Count>999)return Fail(TEXT("수량을 확인하세요."));Counts.FindOrAdd(Line.ItemID)+=Line.Count;}
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(Inventory->GetDefinitions(),Next.Job);if(!Staging->ApplySnapshot(Next.Inventory))return false;
    for(const auto& Line:Counts)
    {
        const auto* Item=Inventory->Find(Line.Key);if(!Item||Line.Value>999)return Fail(TEXT("아이템 또는 수량을 확인하세요."));
        if(bSell)
        {
            int64 Quote=0;if(!ICShopCart::SelectSale(Next,*Item,Line.Key,static_cast<int32>(Line.Value),Quote,Bonus.Sell))return Fail(TEXT("판매할 수 없는 아이템이거나 수량이 부족합니다."));
            Total+=Quote;
        }
        else
        {
            const auto* Offer=Offers.FindByPredicate([&](const FICShopOffer& O){return O.ItemID==Line.Key;});if(!Offer)return Fail(TEXT("판매중인 상품이 아닙니다."));
            Total+=int64(Offer->FinalPrice)*Line.Value;if(!Staging->AddItem(Line.Key,Line.Value,false))return Fail(TEXT("가방에 공간이 부족합니다."));
        }
    }
    const int64 Gold=int64(Next.Gold)+(bSell?Total:-Total);if(Gold<0)return Fail(TEXT("골드가 부족합니다."));if(Gold>MAX_int32)return Fail(TEXT("보유 골드 한도를 초과합니다."));
    if(!bSell)Next.Inventory=Staging->GetSnapshot();
    else for(auto& Quick:Next.Inventory.QuickSlots)if(!Quick.IsNone()&&!Next.Inventory.Bag.Slots.ContainsByPredicate([&](const auto& Slot){return Slot.ItemID==Quick&&Slot.Count>0;}))Quick=NAME_None;
    Next.Gold=Gold;if(!Inventory->ValidateSnapshot(Next.Inventory)||!State->CommitGameplayTransaction(Next,FGuid::NewGuid()))return Fail(TEXT("아이템 상태가 변경됐습니다. 다시 시도하세요."));
    return true;
}

bool UICShopSubsystem::ResolveService(FName ServiceID,const FICServiceRow*& Service,FString& Reason) const
{
    IC_TRACE_FUNCTION();Service=nullptr;
    auto* GI=GetGameInstance();
    auto* D=GI?GI->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    auto* S=GI?GI->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    auto* T=GI?GI->GetSubsystem<UICTimeSubsystem>():nullptr;
    if(!D||!S||!T){Reason=ICText::Get(TEXT("Native_be0be0fc4e06")).ToString();return false;}
    FICDefinitionResult R;
    const auto* Row=D->Find<FICServiceRow>(ServiceID,R);
    if(!Row){Reason=ICText::Get(TEXT("Native_53bfe3e8be69")).ToString();return false;}
    if(Row->Type!=EICServiceType::Shop){Reason=ICText::Get(TEXT("Native_d2152eb47db0")).ToString();return false;}
    const auto NPC=S->GetSnapshot(Row->NPCID);
    if(NPC.IsDowned()){Reason=ICText::Get(TEXT("Native_cf1fbb44a8a2")).ToString();return false;}
    // A recruited merchant keeps its service available with the party.  The shop's
    // physical work-anchor and schedule only apply while the NPC is on duty.
    if (NPC.Mode == EICCharacterMode::Companion)
    {
        Service=Row;
        return true;
    }
    if(NPC.Mode!=EICCharacterMode::Scheduled){Reason=ICText::Get(TEXT("Native_cf1fbb44a8a2")).ToString();return false;}
    const int32 Minute=int32(FMath::FloorToDouble(T->GetClock().GameMinute))%1440;

    bool bOpen=Row->OpeningHours.IsEmpty();
    for(const auto& Hours:Row->OpeningHours)if(Minute>=Hours.OpenGameMinute&&Minute<Hours.CloseGameMinute)bOpen=true;
    if(!bOpen){Reason=ICText::Get(TEXT("Native_d91cd776aeb6")).ToString();return false;}
    if(!Row->bRequireWorkSchedule){Service=Row;return true;}
    if(!Row->WorkAnchorID.IsNone()&&NPC.CurrentAnchorID!=Row->WorkAnchorID){Reason=ICText::Get(TEXT("Native_ae293ed2d69e")).ToString();return false;}
    const auto* NPCRow=D->Find<FICNPCRow>(Row->NPCID,R);
    const auto* Schedule=NPCRow?D->Find<FICScheduleRow>(NPCRow->ScheduleID,R):nullptr;
    const auto* Segment = Schedule ? UICNPCScheduleLibrary::FindActiveSegment(*Schedule, T->GetClock().GameMinute) : nullptr;
    const bool bWorking = Segment && Segment->Activity == EICScheduleActivity::Work && Segment->ServiceIDs.Contains(ServiceID);
    if(!bWorking){Reason=ICText::Get(TEXT("Native_d18d70d85159")).ToString();return false;}

    Service=Row;return true;
}

double UICShopSubsystem::DiscountRatioFor(const FICServiceRow& Service) const
{
    IC_TRACE_FUNCTION();
    auto* S=GetGameInstance()?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    const int32 Affinity=S?S->GetSnapshot(Service.NPCID).Affinity:0;

    int32 BestTier=-1;double Ratio=0.;
    for(const auto& Tier:Service.AffinityDiscounts)if(Affinity>=Tier.MinimumAffinity&&Tier.MinimumAffinity>BestTier){BestTier=Tier.MinimumAffinity;Ratio=Tier.DiscountRatio;}
    return FMath::Clamp(Ratio,0.,1.);
}

bool UICShopSubsystem::CanUseShop(FName ServiceID,FString& Reason) const
{
    IC_TRACE_FUNCTION();
    const FICServiceRow* Service=nullptr;
    return ResolveService(ServiceID,Service,Reason);
}

bool UICShopSubsystem::GetOffers(FName ServiceID,TArray<FICShopOffer>& Offers,FString& Reason) const
{
    IC_TRACE_FUNCTION();Offers.Reset();
    const FICServiceRow* Service=nullptr;
    if(!ResolveService(ServiceID,Service,Reason))return false;
    auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
    const auto* Shop=D->Find<FICShopRow>(Service->ShopID,R);
    if(!Shop||Shop->ServiceID!=ServiceID){Reason=ICText::Get(TEXT("Native_93272e76060d")).ToString();return false;}
    TArray<FICShopEntry> Entries=Shop->Entries;
    Entries.StableSort([](const FICShopEntry& A,const FICShopEntry& B){return A.DisplayOrder<B.DisplayOrder;});
    const double Ratio=DiscountRatioFor(*Service);
    const auto Snapshot=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
    const auto Bonus=FICLifeSkillBonuses::Resolve(Snapshot,D,GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond);
    for(const auto& Entry:Entries)
    {
        if(!ICShopCart::EntryUnlocked(Entry,Snapshot))continue;
        const auto* Item=D->Find<FICItemRow>(Entry.ItemID,R);
        if(!Item||Item->BuyPrice<=0)
        {UE_LOG(LogICData,Warning,TEXT("[Shop.EntrySkipped] Service=%s Item=%s Reason=아이템 정의가 없거나 BuyPrice가 0 이하입니다."),*ServiceID.ToString(),*Entry.ItemID.ToString());continue;}
        FICShopOffer Offer;Offer.ItemID=Entry.ItemID;Offer.BasePrice=Item->BuyPrice;
        const int32 BaseSale=Item->bCanSell?((Item->Kind==EPlayerItemKind::Material||Item->Kind==EPlayerItemKind::Equipment||Item->bAtlasFood)&&Item->CropID.IsNone()?ICGradePricing::MaterialSalePrice(Item->SellPrice,int32(Item->DefaultGrade)):Item->SellPrice):0;
        Offer.FinalPrice=Bonus.PurchasePrice(Item->BuyPrice,BaseSale,Ratio);
        Offer.SellPrice=FMath::Max(0,FMath::FloorToInt(BaseSale*Bonus.Sell));
        Offer.DiscountRatio=FMath::Clamp(1.f-float(Offer.FinalPrice)/Offer.BasePrice,0.f,1.f);
        Offers.Add(Offer);
    }
    return true;
}

bool UICShopSubsystem::Buy(AICPlayerController* Player,FName ServiceID,FName ItemID,int32 Count,FString& Reason)
{
    IC_TRACE_FUNCTION();
    auto* Inventory=Player?Player->GetInventory():nullptr;
    if(!Inventory||Count<=0){Reason=ICText::Get(TEXT("Native_7400376ae37f")).ToString();return false;}
    TArray<FICShopOffer> Offers;
    if(!GetOffers(ServiceID,Offers,Reason))return false;
    const FICShopOffer* Offer=Offers.FindByPredicate([ItemID](const FICShopOffer& O){return O.ItemID==ItemID;});
    if(!Offer){Reason=ICText::Get(TEXT("Native_9ca560bad446")).ToString();return false;}
    const int64 Total=int64(Offer->FinalPrice)*Count;
    const int32 Before=Player->Gold;
    if(Total>Before){Reason=ICText::Get(TEXT("Native_f3aeeb0c0487")).ToString();return false;}

    if(!Player->SetGold(Before-int32(Total))){Reason=ICText::Get(TEXT("Native_8cf07791156c")).ToString();return false;}
    if(!Inventory->AddItem(ItemID,Count,false))
    {
        if(!Player->SetGold(Before))UE_LOG(LogICInventory,Error,TEXT("[Shop.RefundFailed] Service=%s Item=%s Gold=%d"),*ServiceID.ToString(),*ItemID.ToString(),Before);
        Reason=ICText::Get(TEXT("Native_01be2dd95314")).ToString();return false;
    }
    UE_LOG(LogICInventory,Log,TEXT("[Shop.Buy] Service=%s Item=%s Count=%d Total=%lld Gold=%d->%d"),*ServiceID.ToString(),*ItemID.ToString(),Count,Total,Before,Player->Gold);
    return true;
}

bool UICShopSubsystem::Sell(AICPlayerController* Player,FName ServiceID,FName ItemID,int32 Count,FString& Reason)
{
    IC_TRACE_FUNCTION();FICItemAmount Line;Line.ItemID=ItemID;Line.Count=Count;FText Failure;
    const bool bSuccess=Checkout(Player,ServiceID,{Line},true,Failure);Reason=Failure.ToString();return bSuccess;
}

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICShopGradedSaleCheck,"IC.Life.ShopGradedSale",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICShopGradedSaleCheck::RunTest(const FString&)
{
    FICWorldState Discovery;FICShopEntry RegionalSeed;RegionalSeed.RequiredRegionID=TEXT("R01");
    TestTrue(TEXT("Starting village seeds are always available"),ICShopCart::EntryUnlocked(RegionalSeed,Discovery));
    RegionalSeed.RequiredRegionID=TEXT("R03");
    TestFalse(TEXT("Unvisited region seeds cannot bypass progression"),ICShopCart::EntryUnlocked(RegionalSeed,Discovery));
    Discovery.DiscoveredRegionIDs.Add(TEXT("R03"));
    TestTrue(TEXT("Discovered region seeds are available"),ICShopCart::EntryUnlocked(RegionalSeed,Discovery));
    TestEqual(TEXT("C price"),ICGradePricing::MaterialSalePrice(2,0),2);
    TestEqual(TEXT("B price increases even for low values"),ICGradePricing::MaterialSalePrice(2,1),3);
    TestEqual(TEXT("A price"),ICGradePricing::MaterialSalePrice(2,2),4);
    TestEqual(TEXT("S price"),ICGradePricing::MaterialSalePrice(2,3),5);
    TestEqual(TEXT("R price rounds up the atlas 3.6 multiplier"),ICGradePricing::MaterialSalePrice(2,4),8);
    TestEqual(TEXT("Unsellable remains zero"),ICGradePricing::MaterialSalePrice(0,4),0);
    FICItemRow Item;Item.ItemID=TEXT("TEST_CROP");Item.Kind=EPlayerItemKind::Material;Item.SellPrice=2;
    FICWorldState State;State.Inventory.Bag.Slots.Reset();
    for(int32 Grade: {4,0,1}){FPlayerItemInstance Slot;Slot.ItemID=Item.ItemID;Slot.InstanceID=FGuid::NewGuid();Slot.Count=2;Slot.Grade=Grade;State.Inventory.Bag.Slots.Add(Slot);}
    FICProductionJobState Job;Job.JobID=FGuid::NewGuid();FICMaterialReservationState Cost;
    Cost.ItemInstanceID=State.Inventory.Bag.Slots[1].InstanceID;Cost.ItemID=Item.ItemID;Cost.Count=1;Job.Materials.Add(Cost);State.ProductionJobs.Add(Job.JobID,Job);
    int64 Total=0;auto Quoted=State;
    TestTrue(TEXT("Mixed-grade quote respects reservation"),ICShopCart::SelectSale(Quoted,Item,Item.ItemID,4,Total));
    TestEqual(TEXT("Mixed C/B/R value"),Total,int64(16));
    TestEqual(TEXT("Reserved C stays"),Quoted.Inventory.Bag.Slots[1].Count,1);
    TestEqual(TEXT("Two B sold before R"),Quoted.Inventory.Bag.Slots[2].Count,0);
    TestEqual(TEXT("One R remains"),Quoted.Inventory.Bag.Slots[0].Count,1);
    Item.CropID=TEXT("TEST_SEED_CROP");Item.SellPrice=3;auto Seed=State;
    TestTrue(TEXT("Seed quote succeeds"),ICShopCart::SelectSale(Seed,Item,Item.ItemID,1,Total));
    TestEqual(TEXT("Seed definition price is not multiplied again"),Total,int64(3));
    return !HasAnyErrors();
}
#endif
