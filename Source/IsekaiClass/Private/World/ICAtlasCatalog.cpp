// 프로젝트의 지역별 콘텐츠 자료를 게임이 조회하기 쉽게 정리합니다.
// 지역과 ID로 월드·생활 등의 현재 정의를 찾는 데 사용됩니다.

#include "World/ICAtlasCatalog.h"

#include "Data/Rows/Rewards/ICRewardRows.h"
#include "Data/Text/ICLocalization.h"
#include "UI/Framework/ICText.h"
#include "World/State/ICWorldStateTypes.h"

namespace
{
UDataTable* Regions()
{
    return LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/World/DT_IC_AtlasRegion.DT_IC_AtlasRegion"));
}

UDataTable* Chests()
{
    return LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/World/DT_IC_TreasureChest.DT_IC_TreasureChest"));
}
}

FText FICAtlasRegionRow::GetDisplayName() const
{
    return ICLocalization::Localize(DisplayName);
}

TArray<FName> ICAtlas::RegionIDs()
{
    auto* Table = Regions();
    if (!Table) return {};
    auto IDs = Table->GetRowNames();
    IDs.Sort([Table](FName A, FName B)
    {
        return Table->FindRow<FICAtlasRegionRow>(A, TEXT("Atlas"))->Order < Table->FindRow<FICAtlasRegionRow>(B, TEXT("Atlas"))->Order;
    });
    return IDs;
}

const FICAtlasRegionRow* ICAtlas::Region(FName ID)
{
    auto* Table = Regions();
    return Table ? Table->FindRow<FICAtlasRegionRow>(ID, TEXT("Atlas"), false) : nullptr;
}

const FICAtlasRegionRow* ICAtlas::RegionForWarp(FName WarpID)
{
    if (WarpID.IsNone()) return nullptr;
    auto* Table = Regions();
    if (!Table) return nullptr;
    TArray<FICAtlasRegionRow*> Rows;
    Table->GetAllRows(TEXT("Atlas"), Rows);
    for (const auto* Row : Rows)
        if (Row->WarpID == WarpID) return Row;
    return nullptr;
}

bool ICAtlas::IsWarpOpen(const FICAtlasRegionRow& Region, const FICWorldState& State)
{
    return (Region.RegionID == TEXT("R01") && State.bPlayerCreated) || State.UnlockedWarps.Contains(Region.WarpID);
}

bool ICAtlas::IsRegionKnown(FName ID, const FICWorldState& State)
{
    const auto* Row = Region(ID);
    return Row && (IsWarpOpen(*Row, State) || State.DiscoveredRegionIDs.Contains(ID));
}

TArray<FName> ICAtlas::ChestIDs(FName RegionID)
{
    auto* Table = Chests();
    if (!Table) return {};
    TArray<FName> IDs;
    Table->ForeachRow<FICTreasureChestRow>(TEXT("Chests"), [&IDs, RegionID](const FName& ID, const FICTreasureChestRow& Row)
    {
        if (Row.RegionID == RegionID) IDs.Add(ID);
    });
    IDs.Sort([Table](FName A, FName B)
    {
        return Table->FindRow<FICTreasureChestRow>(A, TEXT("Chests"))->DisplayOrder <
            Table->FindRow<FICTreasureChestRow>(B, TEXT("Chests"))->DisplayOrder;
    });
    return IDs;
}

const FICTreasureChestRow* ICAtlas::Chest(FName ID)
{
    auto* Table = Chests();
    return Table ? Table->FindRow<FICTreasureChestRow>(ID, TEXT("Chest"), false) : nullptr;
}

const FICRewardRow* ICAtlas::ChestReward(FName ID)
{
    auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/Rewards/DT_IC_TreasureReward.DT_IC_TreasureReward"));
    return Table ? Table->FindRow<FICRewardRow>(ID, TEXT("Chest reward"), false) : nullptr;
}

FText ICAtlas::ChestTypeName(EICTreasureType Type)
{
    switch (Type)
    {
        case EICTreasureType::A: return ICText::Get(TEXT("TreasureItems"));
        case EICTreasureType::B: return ICText::Get(TEXT("TreasureRecipes"));
        case EICTreasureType::C: // Retained for old serialized assets only; no new C rows.
        case EICTreasureType::D: return ICText::Get(TEXT("TreasureGrowth"));
    }
    return FText::GetEmpty();
}
