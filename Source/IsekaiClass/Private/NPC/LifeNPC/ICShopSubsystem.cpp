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
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/GameInstance.h"
#include "Debug/ICLog.h"

namespace ICShopCart
{
TMap<FGuid,int32> Reservations(const FICWorldState& State)
{
    TMap<FGuid,int32> Counts;
    for(const auto& Pair:State.ProductionJobs)if(Pair.Value.Status==EICProductionJobStatus::Running||Pair.Value.Status==EICProductionJobStatus::Ready)
        for(const auto& Cost:Pair.Value.Materials)if(Cost.Timing!=EICProductionMaterialTiming::ConsumeAtStart||!Pair.Value.bCostsCommitted)Counts.FindOrAdd(Cost.ItemInstanceID)+=Cost.Count;
    return Counts;
}
}

int32 UICShopSubsystem::GetSellableCount(AICPlayerController* Player,FName ItemID) const
{
    if(!Player||!Player->GetWorldState())return 0;const auto State=Player->GetWorldState()->ExportState();const auto Reserved=ICShopCart::Reservations(State);int32 Count=0;
    for(const auto& Slot:State.Inventory.Bag.Slots)if(Slot.ItemID==ItemID&&!Slot.bLocked)Count+=FMath::Max(0,Slot.Count-Reserved.FindRef(Slot.InstanceID));return Count;
}
bool UICShopSubsystem::Checkout(AICPlayerController* Player,FName ServiceID,const TArray<FICItemAmount>& Cart,bool bSell,FText& Reason)
{
    Reason=FText::GetEmpty();auto Fail=[&](const TCHAR* Text){Reason=FText::FromString(Text);return false;};
    auto* State=Player?Player->GetWorldState():nullptr;auto* Inventory=Player?Player->GetInventory():nullptr;
    if(!State||!Inventory||Cart.IsEmpty()||Player->IsDead())return Fail(TEXT("장바구니를 확인하세요."));
    TArray<FICShopOffer> Offers;FString Failure;if(!GetOffers(ServiceID,Offers,Failure)){Reason=FText::FromString(Failure);return false;}
    if(!State->FlushParticipants())return Fail(TEXT("현재 상태를 확인할 수 없습니다."));
    auto Next=State->ExportState();const auto Reserved=ICShopCart::Reservations(Next);TMap<FName,int64> Counts;int64 Total=0;
    for(const auto& Line:Cart){if(Line.ItemID.IsNone()||Line.Count<=0||Line.Count>999)return Fail(TEXT("수량을 확인하세요."));Counts.FindOrAdd(Line.ItemID)+=Line.Count;}
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(Inventory->GetDefinitions(),Next.Job);if(!Staging->ApplySnapshot(Next.Inventory))return false;
    for(const auto& Line:Counts)
    {
        const auto* Item=Inventory->Find(Line.Key);if(!Item||Line.Value>999)return Fail(TEXT("아이템 또는 수량을 확인하세요."));
        if(bSell)
        {
            if(!Item->bCanSell||Item->SellPrice<=0||Item->Kind==EPlayerItemKind::Quest||GetSellableCount(Player,Line.Key)<Line.Value)return Fail(TEXT("판매할 수 없는 아이템이거나 수량이 부족합니다."));
            int32 Remaining=Line.Value;
            for(auto& Slot:Next.Inventory.Bag.Slots)if(Slot.ItemID==Line.Key&&!Slot.bLocked&&Remaining>0)
            {const int32 Take=FMath::Min(Remaining,FMath::Max(0,Slot.Count-Reserved.FindRef(Slot.InstanceID)));Slot.Count-=Take;Remaining-=Take;if(Slot.Count==0)Slot=FPlayerItemInstance();}
            if(Remaining>0)return Fail(TEXT("제작 예약 재료는 판매할 수 없습니다."));Total+=int64(Item->SellPrice)*Line.Value;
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
    for(const auto& Entry:Entries)
    {
        const auto* Item=D->Find<FICItemRow>(Entry.ItemID,R);
        if(!Item||Item->BuyPrice<=0)
        {UE_LOG(LogICData,Warning,TEXT("[Shop.EntrySkipped] Service=%s Item=%s Reason=아이템 정의가 없거나 BuyPrice가 0 이하입니다."),*ServiceID.ToString(),*Entry.ItemID.ToString());continue;}
        FICShopOffer Offer;Offer.ItemID=Entry.ItemID;Offer.BasePrice=Item->BuyPrice;
        Offer.FinalPrice=FMath::Max(1,FMath::FloorToInt(Item->BuyPrice*(1.-Ratio)));
        Offer.SellPrice=Item->bCanSell?FMath::Max(0,Item->SellPrice):0;Offer.DiscountRatio=float(Ratio);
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
    IC_TRACE_FUNCTION();
    auto* Inventory=Player?Player->GetInventory():nullptr;
    if(!Inventory||Count<=0){Reason=ICText::Get(TEXT("Native_7400376ae37f")).ToString();return false;}
    const FICServiceRow* Service=nullptr;
    if(!ResolveService(ServiceID,Service,Reason))return false;
    const auto* Item=Inventory->Find(ItemID);
    if(!Item||!Item->bCanSell||Item->SellPrice<=0){Reason=ICText::Get(TEXT("Native_25b5f09ab4e5")).ToString();return false;}
    if(Inventory->CountItem(ItemID)<Count){Reason=ICText::Get(TEXT("Native_0d533fd103ed")).ToString();return false;}
    const int64 Total=int64(Item->SellPrice)*Count;
    const int32 Before=Player->Gold;
    if(int64(Before)+Total>MAX_int32){Reason=ICText::Get(TEXT("Native_3d428eb4fe40")).ToString();return false;}

    if(!Inventory->Consume(ItemID,Count)){Reason=ICText::Get(TEXT("Native_1aefea6d1ba4")).ToString();return false;}
    if(!Player->SetGold(Before+int32(Total)))
    {
        if(!Inventory->AddItem(ItemID,Count,false))UE_LOG(LogICInventory,Error,TEXT("[Shop.RollbackFailed] Service=%s Item=%s Count=%d"),*ServiceID.ToString(),*ItemID.ToString(),Count);
        Reason=ICText::Get(TEXT("Native_eb279504d649")).ToString();return false;
    }
    UE_LOG(LogICInventory,Log,TEXT("[Shop.Sell] Service=%s Item=%s Count=%d Total=%lld Gold=%d->%d"),*ServiceID.ToString(),*ItemID.ToString(),Count,Total,Before,Player->Gold);
    return true;
}
