// 플레이어가 소모품이나 다른 사용 아이템을 쓸 때 실제 효과를 처리합니다.
// 유효한 대상과 사용 조건을 먼저 확인한 뒤 소비와 효과를 연결합니다.

#include "Inventory/Use/ICItemUseService.h"
#include "UI/Framework/ICText.h"
#include "Combat/GAS/Simulation/ICCombatSimulation.h"
#include "Debug/ICLog.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Combat/ICStatusEffectRow.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Life/Production/ICLifeSkillBonuses.h"
#include "Time/ICTimeSubsystem.h"
#include "Engine/GameInstance.h"

double UICItemUseService::FoodGradePotency(int32 Grade)
{
    constexpr double Potency[]={1,1.1,1.2,1.35,1.5};
    return Potency[FMath::Clamp(Grade,0,4)];
}

FName UICItemUseService::FoodStatusForGrade(FName Status,int32 Grade)
{
    return FName(*(Status.ToString()+FString::Printf(TEXT("_G%d"),FMath::Clamp(Grade,0,4))));
}

FICItemUseResult UICItemUseService::Prepare(UICInventoryComponent* Inventory,UICDefinitionSubsystem* Definitions,FName ItemID,const FICCharacterState& Target,
    bool bPartyUse)
{
    return PrepareInternal(Inventory,Definitions,ItemID,Target,bPartyUse,false);
}

FICItemUseResult UICItemUseService::PrepareAtGrowthDesk(UICInventoryComponent* Inventory,UICDefinitionSubsystem* Definitions,FName ItemID,const FICCharacterState& Target)
{
    return PrepareInternal(Inventory,Definitions,ItemID,Target,false,true);
}

FICItemUseResult UICItemUseService::PrepareInternal(UICInventoryComponent* Inventory,UICDefinitionSubsystem* Definitions,FName ItemID,const FICCharacterState& Target,bool bPartyUse,bool bAtGrowthDesk)
{
    IC_TRACE_FUNCTION();
    FICItemUseResult R;R.ItemID=ItemID;R.TargetID=Target.CharacterId;
    auto Fail=[&](const TCHAR* Field,const FString& Reason){ IC_TRACE_FUNCTION();R.Field=Field;R.Reason=Reason;UE_LOG(LogICInventory, Verbose, TEXT("[Item.Prepare.Rejected] Item=%s Target=%s Field=%s Reason=%s"),*ItemID.ToString(),*Target.CharacterId.ToString(),Field,*Reason);return R;};
    FICDefinitionResult Lookup;
    const auto* D=Definitions?Definitions->Find<FICItemRow>(ItemID,Lookup):nullptr;
    if(!Inventory || !D)return Fail(TEXT("ItemID"),ICText::Get(TEXT("Native_95077894d065")).ToString());
    if((D->UseEffect==EICItemEffect::GrowthBook||D->UseEffect==EICItemEffect::GrowthElixir)&&!bAtGrowthDesk)
        return Fail(TEXT("GrowthDesk"),ICText::Get(TEXT("GrowthDesk_Required")).ToString());
    if(D->Kind!=EPlayerItemKind::Consumable || !UICWorldStateSubsystem::IsCharacterIdValid(Target.CharacterId) || !Target.HasStats())
        return Fail(TEXT("Target"),ICText::Get(TEXT("Native_23a0ec358bbb")).ToString());
    if(Target.HP<=0&&!Target.IsDowned())return Fail(TEXT("Target.HP"),ICText::Get(TEXT("Native_ae947b06ab74")).ToString());
    const bool Player=Target.Kind==EICCharacterKind::Player;
    const bool Party=Target.Kind==EICCharacterKind::Recruitable && Target.Mode==EICCharacterMode::Companion && Target.PartySlot>=0;
    const bool Outside=Target.Kind==EICCharacterKind::Recruitable && !Party;
    bool Allowed=false;
    switch(D->UseTarget)
    {
        case EICItemTarget::PlayerOnly:Allowed=(Player||(bPartyUse&&Party))&&!Target.IsDowned();break;
        case EICItemTarget::LivingParty:Allowed=(Player||Party||(Outside&&D->bAllowNonCompanionRecruitUse))&&!Target.IsDowned();break;
        case EICItemTarget::DownedCompanion:Allowed=Party&&Target.IsDowned();break;
        case EICItemTarget::NonCompanionRecruit:Allowed=Outside&&!Target.IsDowned();break;
        default:break;
    }
    if(!Allowed)return Fail(TEXT("UseTarget"),ICText::Get(TEXT("Native_2e83db18024b")).ToString());

    if(!D->StatusEffectIDs.IsEmpty())
    {
        for(FName ID:D->StatusEffectIDs)if(!Definitions->Find<FICStatusEffectRow>(ID,Lookup))
            return Fail(TEXT("StatusEffectIDs"),ICText::Get(TEXT("Native_34b7631c3281")).ToString());
    }
    FICInventoryState Items;
    if(!Inventory->BuildConsumption(ItemID,1,Items))return Fail(TEXT("Inventory"),ICText::Get(TEXT("Native_86d4e1888edc")).ToString());
    int32 Grade=0;
    if(D->bAtlasFood)for(const auto& Before:Inventory->GetSnapshot().Bag.Slots)
    {
        if(Before.ItemID!=ItemID||Before.IsEmpty())continue;
        const auto* After=Items.Bag.Slots.FindByPredicate([&](const auto& I){return I.InstanceID==Before.InstanceID;});
        if(!After||After->Count<Before.Count){Grade=FMath::Clamp(Before.Grade,0,4);break;}
    }
    FICLifeSkillBonuses FoodBonus;
    if(D->bAtlasFood)if(auto* GI=Definitions->GetGameInstance())
        if(auto* State=GI->GetSubsystem<UICWorldStateSubsystem>())
            if(auto* Time=GI->GetSubsystem<UICTimeSubsystem>())FoodBonus=FICLifeSkillBonuses::Resolve(State->ExportState(),Definitions,Time->GetClock().PlaySecond);
    const double Scale=D->bAtlasFood?FoodGradePotency(Grade)*FoodBonus.FoodPotency:1;
    const double RatioScale=D->bAtlasFood?FoodBonus.FoodPotency:1;
    FICCharacterState C=Target;if(Player)C.Equipment.Reset();
    if(D->bAtlasFood)C.Combat.Effects.RemoveAll([](const auto& E){return E.EffectID.ToString().StartsWith(TEXT("STE_ATLAS_MEAL_"));});
    bool Changed=false;
    switch(D->UseEffect)
    {
        case EICItemEffect::Recovery:
        {
            const double Values[]={D->RestoreHP,D->RestoreMP,D->RestoreSP,D->RestoreHPRatio,D->RestoreMPRatio,D->RestoreSPRatio};
            for(double V:Values)if(!FMath::IsFinite(V)||V<0)return Fail(TEXT("Recovery"),ICText::Get(TEXT("Native_0f62d5bb1ef1")).ToString());
            if(D->RestoreHPRatio>1 || D->RestoreMPRatio>1 || D->RestoreSPRatio>1)return Fail(TEXT("RecoveryRatio"),ICText::Get(TEXT("Native_f60eae1ba17b")).ToString());
            const float HP=FMath::Min<double>(C.MaxHP,C.HP+FMath::FloorToDouble(D->RestoreHP*Scale)+C.MaxHP*D->RestoreHPRatio*RatioScale);
            const float MP=FMath::Min<double>(C.MaxMP,C.MP+FMath::FloorToDouble(D->RestoreMP*Scale)+C.MaxMP*D->RestoreMPRatio*RatioScale);
            const float SP=Player?FMath::Min<double>(C.MaxSP,C.SP+FMath::FloorToDouble(D->RestoreSP*Scale)+C.MaxSP*D->RestoreSPRatio*RatioScale):0.f;
            Changed=HP!=C.HP||MP!=C.MP||SP!=C.SP;C.HP=HP;C.MP=MP;C.SP=SP;break;
        }
        case EICItemEffect::GrowthBook:
        case EICItemEffect::GrowthElixir:
        {
            TArray<FName> Settings;
            if(!Definitions->GetDefinitionIDs(EICDefinitionType::Settings,Settings).bSuccess)return Fail(TEXT("StatSettings"),ICText::Get(TEXT("Native_21f5a25f1253")).ToString());
            const FICStatSettingsRow* Rules=nullptr;
            for(FName ID:Settings)if(const auto* Found=Definitions->Find<FICStatSettingsRow>(ID,Lookup)){if(Rules)return Fail(TEXT("StatSettings"),ICText::Get(TEXT("Native_5ba8a50c7af9")).ToString());Rules=Found;}
            const int32 Index=static_cast<int32>(D->GrowthStat);
            if(!Rules || Rules->MainStatCap<1 || Rules->MainStatCap>10000 || Index<0 || Index>5 || Index==4 || D->GrowthAmount<=0)
                return Fail(TEXT("GrowthStat"),ICText::Get(TEXT("Native_fb0f8e10e9ad")).ToString());
            const int32 Values[]={C.MainStats.STR,C.MainStats.DEX,C.MainStats.INT,C.MainStats.CON,C.MainStats.CHA,C.MainStats.LUK};
            const int32 Before=Values[Index];const int32 After=static_cast<int32>(FMath::Min<int64>(Rules->MainStatCap,int64(Before)+D->GrowthAmount));
            if(After<Before)return Fail(TEXT("MainStatCap"),ICText::Get(TEXT("Native_3e3c9980e589")).ToString());
            Changed=After>Before;
            if(!Changed&&!D->bConsumeAtGrowthCap)return Fail(TEXT("MainStatCap"),ICText::Get(TEXT("Native_9b82835c52de")).ToString());
            C.MainStats.Set(static_cast<EICMainStat>(Index),After);R.GrowthStat=D->GrowthStat;R.GrowthAmount=After-Before;break;
        }
        case EICItemEffect::Revival:
            if(!Party||!C.IsDowned()||!FMath::IsFinite(D->RevivalHPRatio)||D->RevivalHPRatio<=0||D->RevivalHPRatio>1
                || !FMath::IsFinite(D->RevivalMinimumMPRatio)||D->RevivalMinimumMPRatio<0||D->RevivalMinimumMPRatio>1)
                return Fail(TEXT("Revival"),ICText::Get(TEXT("Native_4bd3821c5068")).ToString());
            C.LifeState=EICCharacterLifeState::Alive;C.HP=C.MaxHP*D->RevivalHPRatio;
            C.MP=FMath::Max<double>(C.MP,C.MaxMP*D->RevivalMinimumMPRatio);Changed=true;break;
        case EICItemEffect::Dispel:
        {
            TSet<FGuid> Remove;
            for(const auto& Effect:C.Combat.Effects)
            {
                const auto* Rule=Definitions->Find<FICStatusEffectRow>(Effect.EffectID,Lookup);
                if(!Rule)return Fail(TEXT("Combat.Effects"),ICText::Get(TEXT("Native_a782a10287b9")).ToString());
                if(Effect.bHarmful && Rule->bHarmful && (D->DispelTags.IsEmpty() || Rule->Tags.HasAny(D->DispelTags) || Rule->GrantedStateTags.HasAny(D->DispelTags))
                    && (Rule->AllowedCureItemIDs.IsEmpty() || Rule->AllowedCureItemIDs.Contains(ItemID)))Remove.Add(Effect.InstanceID);
            }
            Changed=!Remove.IsEmpty();C.Combat.Effects.RemoveAll([&](const auto& E){ IC_TRACE_FUNCTION();return Remove.Contains(E.InstanceID);});break;
        }
        case EICItemEffect::None:if(D->StatusEffectIDs.IsEmpty())return Fail(TEXT("UseEffect"),ICText::Get(TEXT("Native_74b370552341")).ToString());break;
        default:return Fail(TEXT("UseEffect"),ICText::Get(TEXT("Native_74b370552341")).ToString());
    }
    for(FName ID:D->StatusEffectIDs)
    {
        if(D->bAtlasFood)ID=FoodStatusForGrade(ID,Grade);
        FString Reason;if(!ICCombatSimulation::PrepareItemStatus(C,ID,Definitions,Reason)){R.Field=TEXT("StatusEffectIDs");R.Reason=Reason;return R;}
        if(D->bAtlasFood)if(auto* Effect=C.Combat.Effects.FindByPredicate([ID](const auto& E){return E.EffectID==ID;}))
        {
            if(!Effect->bInfinite)Effect->ExpiresAtPlaySecond=C.LastSimPlaySecond+(Effect->ExpiresAtPlaySecond-C.LastSimPlaySecond)*FoodBonus.FoodDuration;
            Effect->CapturedMagnitudes.Add(TEXT("ItemPotency"),FoodBonus.FoodPotency);
            if(auto* Magnitude=Effect->CapturedMagnitudes.Find(TEXT("Magnitude")))*Magnitude*=FoodBonus.FoodPotency;
            Effect->RemainingShield*=FoodBonus.FoodPotency;
        }
        Changed=true;
    }
    const bool ConsumeAtCap=(D->UseEffect==EICItemEffect::GrowthBook||D->UseEffect==EICItemEffect::GrowthElixir)&&D->bConsumeAtGrowthCap;
    if(!Changed&&D->bRejectWhenNoEffect&&!ConsumeAtCap)return Fail(TEXT("UseEffect"),ICText::Get(TEXT("Native_95e036acbacb")).ToString());
    R.Character=MoveTemp(C);R.Inventory=MoveTemp(Items);R.bSuccess=true;
    UE_LOG(LogICInventory, Verbose, TEXT("[Item.Prepared] Item=%s Target=%s HP=%.2f MP=%.2f SP=%.2f Growth=%d: 아직 원본에 반영하지 않음"),*ItemID.ToString(),*R.TargetID.ToString(),R.Character.HP,R.Character.MP,R.Character.SP,R.GrowthAmount);return R;
}
