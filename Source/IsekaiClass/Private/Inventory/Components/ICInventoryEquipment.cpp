// 아이템을 장착하고 해제하거나 무기 슬롯을 전환합니다.
// 착용 조건과 가방 공간을 확인해 아이템이 중복되거나 사라지지 않도록 관리합니다.

#include "Inventory/Components/ICInventoryComponent.h"
#include "UI/Framework/ICText.h"
#include "Debug/ICLog.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"

bool UICInventoryComponent::MeetsEquipmentRequirements(FName CharacterID,FName ItemID,FText& Reason) const
{
    Reason=FText::GetEmpty();FICDefinitionResult Result;
    const auto* Item=Find(ItemID);const auto* Gear=Item&&GetDefinitions()?GetDefinitions()->Find<FICEquipmentRow>(Item->EquipmentID,Result):nullptr;
    if(!Gear)return false;
    if(Gear->RequiredMainStatValue==0)return true;
    if(Gear->RequiredMainStatValue<0||!WorldState)return false;
    const auto Stats=WorldState->GetSnapshot(CharacterID).MainStats;int32 Value=0;FText Name;
    switch(Gear->RequiredMainStat)
    {
        case EICStat::STR:Value=Stats.STR;Name=NSLOCTEXT("ICEquipment","STR","근력");break;
        case EICStat::DEX:Value=Stats.DEX;Name=NSLOCTEXT("ICEquipment","DEX","민첩");break;
        case EICStat::INT:Value=Stats.INT;Name=NSLOCTEXT("ICEquipment","INT","지력");break;
        case EICStat::CON:Value=Stats.CON;Name=NSLOCTEXT("ICEquipment","CON","체력");break;
        case EICStat::LUK:Value=Stats.LUK;Name=NSLOCTEXT("ICEquipment","LUK","운");break;
        default:return false;
    }
    if(Value>=Gear->RequiredMainStatValue)return true;
    Reason=FText::Format(NSLOCTEXT("ICEquipment","Requirement","{0} {1} 이상 필요합니다. (현재 {2})"),Name,FText::AsNumber(Gear->RequiredMainStatValue),FText::AsNumber(Value));return false;
}

bool UICInventoryComponent::RollRandomOptions(FPlayerItemInstance& Item,const FICItemRow& Definition) const
{
    IC_TRACE_FUNCTION();
    auto* Service=GetDefinitions();FICDefinitionResult R;
    const auto* Gear=Service?Service->Find<FICEquipmentRow>(Definition.EquipmentID,R):nullptr;
    if(!Gear || Gear->ItemID!=Definition.ID || Gear->Slot!=Definition.EquipSlot)return false;
    if (!Gear->EnhancementID.IsNone() && !Service->Find<FICEnhancementRow>(Gear->EnhancementID,R)) return false;
    Item.Grade=static_cast<int32>(Gear->DefaultGrade);Item.Options.Reset();
    if(Gear->OptionPoolID.IsNone())return true;
    const auto* Pool=Service->Find<FICOptionPoolRow>(Gear->OptionPoolID,R);if(!Pool||Pool->bAllowDuplicateOptions)return false;
    const auto* Grade=Pool->Grades.FindByPredicate([&](const auto& G){ IC_TRACE_FUNCTION();return G.Grade==Gear->DefaultGrade;});
    if(!Grade || Grade->OptionCount<0 || Grade->OptionCount>4)return false;
    TArray<FICWeightedOption> Options=Grade->Options;TSet<FName> Seen;

    for(const auto& Entry:Options)
    {
        const auto* Rule=Service->Find<FICOptionRow>(Entry.OptionID,R);
        if(!Rule || Seen.Contains(Entry.OptionID) || !FMath::IsFinite(Entry.Weight) || Entry.Weight<0
            || Rule->Stat==EICStat::None || !FMath::IsFinite(Rule->MinimumValue) || !FMath::IsFinite(Rule->MaximumValue)
            || Rule->MinimumValue>Rule->MaximumValue
            || (!Rule->AllowedSlots.IsEmpty()&&!Rule->AllowedSlots.Contains(Gear->Slot))
            || (!Rule->AllowedWeaponFamilies.IsEmpty()&&!Rule->AllowedWeaponFamilies.Contains(Gear->WeaponFamily)))return false;
        Seen.Add(Entry.OptionID);
    }
    for(int32 Index=0;Index<Grade->OptionCount;++Index)
    {
        double Total=0;for(const auto& Entry:Options)Total+=Entry.Weight;
        if(!FMath::IsFinite(Total)||Total<=0)return false;
        double Roll=FMath::FRand()*Total;int32 Pick=INDEX_NONE;
        for(int32 N=0;N<Options.Num();++N)if(Options[N].Weight>0){Pick=N;Roll-=Options[N].Weight;if(Roll<0)break;}
        if(Pick==INDEX_NONE)return false;
        const auto* Rule=Service->Find<FICOptionRow>(Options[Pick].OptionID,R);if(!Rule)return false;
        Item.Options.Add(Rule->ID,FMath::Lerp(Rule->MinimumValue,Rule->MaximumValue,FMath::FRand()));Options.RemoveAt(Pick);
    }
    UE_LOG(LogICInventory, VeryVerbose, TEXT("[Equipment.Options] Item=%s Instance=%s Options=%d"),*Item.ItemID.ToString(),*Item.InstanceID.ToString(),Item.Options.Num());
    return true;
}

bool UICInventoryComponent::EnhanceEquipment(int32, int32&)
{
    return false;
}

bool UICInventoryComponent::GetFixedEquipmentModifiers(FName ItemID, int32 Upgrade, TArray<FICStatModifier>& Out) const
{
    Out.Reset();
    auto* Service=GetDefinitions();
    const auto* Item=Find(ItemID);
    FICDefinitionResult Result;
    const auto* Gear=Service&&Item?Service->Find<FICEquipmentRow>(Item->EquipmentID,Result):nullptr;
    if (!Gear || Upgrade < 0) return false;
    if (Gear->EnhancementID.IsNone())
    {
        if (Upgrade != 0) return false;
        Out = Gear->BaseModifiers;
        return true;
    }
    const auto* Rules=Gear?Service->Find<FICEnhancementRow>(Gear->EnhancementID,Result):nullptr;
    if(!Rules||Upgrade<0||Upgrade>Rules->MaximumLevel)return false;

    double Bonus=0;
    for(int32 Level=1;Level<=Upgrade;++Level)
    {
        const auto* Step=Rules->Steps.FindByPredicate([Level](const auto& Candidate){return Candidate.TargetLevel==Level;});
        if(!Step)return false;
        Bonus+=Step->OriginalBaseBonusRatio;
    }
    Out=Gear->BaseModifiers;
    for(auto& Modifier:Out)
        if(Rules->EnhancedStats.Contains(Modifier.Stat))Modifier.Flat*=1+Bonus;
    return true;
}

bool UICInventoryComponent::GetItemEquipmentModifiers(const FPlayerItemInstance& Item,TArray<FICStatModifier>& Out) const
{
    auto* Service=GetDefinitions();
    if(!Service||!GetFixedEquipmentModifiers(Item.ItemID,Item.Upgrade,Out))return false;
    FICDefinitionResult R;
    const auto* Definition=Find(Item.ItemID);
    const auto* Gear=Definition?Service->Find<FICEquipmentRow>(Definition->EquipmentID,R):nullptr;
    if(Gear&&Gear->bAtlasBalance)
    {
        static constexpr double GradeScales[]={1.,1.12,1.25,1.45,1.7};
        for(auto& Modifier:Out)if(Modifier.Stat==EICStat::PhysicalAttack||Modifier.Stat==EICStat::MagicAttack)
            if(const auto* Base=Gear->BaseModifiers.FindByPredicate([&](const auto& M){return M.Stat==Modifier.Stat;}))
                Modifier.Flat=FMath::RoundToDouble(FMath::CeilToDouble(Base->Flat*GradeScales[FMath::Clamp(Item.Grade,0,4)])*(1.+.05*Item.Upgrade));
    }
    if(const auto* Gem=Item.SocketedGemID.IsNone()?nullptr:Find(Item.SocketedGemID);Gem&&Gem->SocketStat!=EICStat::None&&Gem->SocketAmount>0)
        Out.Add({Gem->SocketStat,Gem->SocketAmount,0});
    for(const auto& Option:Item.Options)
    {
        const auto* Rule=Service->Find<FICOptionRow>(Option.Key,R);
        if(!Rule)return false;
        auto& Modifier=Out.AddDefaulted_GetRef();Modifier.Stat=Rule->Stat;
        if(Rule->bPercentage)Modifier.Percent=Option.Value;else Modifier.Flat=Option.Value;
    }
    return true;
}

FPlayerEquipmentStats UICInventoryComponent::GetEquipmentStats() const
{
    IC_TRACE_FUNCTION();
    FPlayerEquipmentStats Result;auto* Service=GetDefinitions();if(!Service)return Result;
    auto Add=[&](EICStat Stat,double Value)
    {
        IC_TRACE_FUNCTION();
        switch(Stat)
        {
            case EICStat::PhysicalAttack:case EICStat::MagicAttack:Result.Attack+=Value;break;
            case EICStat::Defense:Result.Defense+=Value;break;
            case EICStat::MaxHP:Result.MaxHP+=Value;break;case EICStat::MaxMP:Result.MaxMP+=Value;break;case EICStat::MaxSP:Result.MaxSP+=Value;break;
            case EICStat::AttackSpeed:Result.AttackSpeed+=Value;break;case EICStat::MoveSpeed:Result.MoveSpeed+=Value;break;case EICStat::CriticalChance:Result.CriticalRate+=Value;break;
            default:break;
        }
    };
    TMap<EICStat,double> Flat,Percent;
    for(const auto& Item:GetSnapshot().Equipment)
    {
        if(Item.IsEmpty())continue;
        TArray<FICStatModifier> Fixed;
        if(!GetItemEquipmentModifiers(Item,Fixed))return FPlayerEquipmentStats();
        for(const auto& M:Fixed)
        {Flat.FindOrAdd(M.Stat)+=M.Flat;Percent.FindOrAdd(M.Stat)+=M.Percent;}
    }
    TSet<EICStat> Stats;
    for(const auto& Entry:Flat)Stats.Add(Entry.Key);
    for(const auto& Entry:Percent)Stats.Add(Entry.Key);
    for(EICStat Stat:Stats)
    {
        FICStatModifier Modifier;Modifier.Stat=Stat;Modifier.Flat=Flat.FindRef(Stat);Modifier.Percent=Percent.FindRef(Stat);
        Result.Modifiers.Add(Modifier);
        const bool RatioStat=Stat==EICStat::AttackSpeed||Stat==EICStat::MoveSpeed||Stat==EICStat::CriticalChance;
        Add(Stat,RatioStat?Modifier.Flat+Modifier.Percent:Modifier.Flat);
    }
    Result.Modifiers.Sort([](const auto& A,const auto& B){ IC_TRACE_FUNCTION();return static_cast<uint8>(A.Stat)<static_cast<uint8>(B.Stat);});
    return Result;
}
