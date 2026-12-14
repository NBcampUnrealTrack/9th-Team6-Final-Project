// 강화 작업 중 가방에서 사용할 아이템과 장비의 결과를 처리합니다.
// 강화 요구 재료와 대상이 올바른지 검사하고 완료한 강화 상태를 장비 기록에 반영합니다.

#include "Inventory/Components/ICInventoryComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Life/Production/ICProductionSubsystem.h"
#include "Life/Crafting/ICCraftingStation.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "UI/Framework/ICText.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"

TArray<FICEnhancementTarget> UICInventoryComponent::GetEnhancementTargets() const
{
    TArray<FICEnhancementTarget> Result;FICDefinitionResult R;auto* D=GetDefinitions();if(!D)return Result;
    for(const auto& I:GetSnapshot().Bag.Slots)
    {
        const auto* Item=I.IsEmpty()?nullptr:Find(I.ItemID);const auto* Gear=Item?D->Find<FICEquipmentRow>(Item->EquipmentID,R):nullptr;
        if(!Item||Item->bDeprecated||I.bLocked||Item->EquipSlot!=EPlayerEquipSlot::Weapon||!Gear||!Gear->bAtlasBalance||I.Upgrade>=10)continue;
        auto& Entry=Result.AddDefaulted_GetRef();Entry.Item=I;Entry.OwnerID=I.OwnerID;Entry.Location=ICText::Get(TEXT("AtlasEnhanceBag"));
    }
    return Result;
}

bool UICInventoryComponent::GetEnhancementOffer(FGuid ID,FName OreID,double& Probability,int32& GoldCost,int32& OreCount,FText& Reason) const
{
    Probability=0;GoldCost=0;OreCount=0;Reason=ICText::Get(TEXT("AtlasEnhancePickBag"));
    const auto Targets=GetEnhancementTargets();const auto* Target=Targets.FindByPredicate([&](const auto& T){return T.Item.InstanceID==ID;});if(!Target)return false;
    auto* D=GetDefinitions();FICDefinitionResult R;const auto* Item=Find(Target->Item.ItemID);const auto* Gear=D->Find<FICEquipmentRow>(Item->EquipmentID,R);
    const auto* Rules=Gear?D->Find<FICEnhancementRow>(Gear->EnhancementID,R):nullptr;
    const auto* Step=Rules?Rules->Steps.FindByPredicate([&](const auto& S){return S.TargetLevel==Target->Item.Upgrade+1;}):nullptr;
    if(!Step)return false;
    auto* PC=GetWorld()?Cast<AICPlayerController>(GetWorld()->GetFirstPlayerController()):nullptr;
    AICCraftingStation* Bench=nullptr;
    if(PC)for(TActorIterator<AICCraftingStation> It(GetWorld());It;++It)if(It->WorkAnchorID==PC->ActiveWorkAnchor&&It->SupportsGemcraft()){Bench=*It;break;}
    Probability=Step->SuccessProbability;OreCount=Step->OreCount;
    Reason=FText::Format(ICText::Get(TEXT("AtlasEnhanceOffer")),Target->Item.Upgrade+1,FText::AsNumber(Probability*100),OreCount,FText::AsNumber(Step->SPCost),FText::AsNumber(Step->WorkSeconds/60.),Step->StationTier);
    return Bench&&Bench->StationTier>=Step->StationTier&&Step->AllowedOreIDs.Contains(OreID)&&CountItem(OreID)>=OreCount;
}

bool UICInventoryComponent::TryEnhanceWeapon(FGuid ID,FName OreID,bool& Success,FText& Message)
{
    Success=false;auto* PC=GetWorld()?Cast<AICPlayerController>(GetWorld()->GetFirstPlayerController()):nullptr;
    if(!PC||!GetWorld()->GetGameInstance())return false;FGuid Job;
    return GetWorld()->GetGameInstance()->GetSubsystem<UICProductionSubsystem>()->StartEnhancement(ID,OreID,PC->ActiveWorkAnchor,this,Job,Message);
}
