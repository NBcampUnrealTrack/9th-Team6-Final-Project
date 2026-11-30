#include "Inventory/Components/ICInventoryComponent.h"

TArray<FICEnhancementTarget> UICInventoryComponent::GetEnhancementTargets() const
{
    return {};
}

bool UICInventoryComponent::GetEnhancementOffer(FGuid, FName, double& Probability, int32& GoldCost, int32& OreCount, FText& Reason) const
{
    Probability=0;
    GoldCost=0;
    OreCount=0;
    Reason=NSLOCTEXT("ICEnhance","CraftReplacement","제작대에서 상위 무기를 새로 만들 수 있습니다.");
    return false;
}

bool UICInventoryComponent::TryEnhanceWeapon(FGuid, FName, bool& Success, FText& Message)
{
    double Probability;
    int32 GoldCost, OreCount;
    Success=false;
    return GetEnhancementOffer(FGuid(),NAME_None,Probability,GoldCost,OreCount,Message);
}
