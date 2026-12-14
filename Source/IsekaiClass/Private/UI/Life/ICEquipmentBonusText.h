// 장비가 주는 스탯 보너스를 읽기 쉬운 UI 문구로 바꿉니다.
// 같은 효과가 가방과 장비 화면에서 같은 이름과 표시 방식으로 나타나게 합니다.

#pragma once

#include "Data/Rows/Common/ICDefinitionTypes.h"

namespace ICEquipmentBonusText
{
inline FText Label(EICStat Stat)
{
    switch(Stat)
    {
        case EICStat::PhysicalAttack: return NSLOCTEXT("ICEquipment", "PhysicalAttack", "물리 공격력");
        case EICStat::MagicAttack: return NSLOCTEXT("ICEquipment", "MagicAttack", "마법 공격력");
        case EICStat::Defense: return NSLOCTEXT("ICEquipment", "Defense", "방어력");
        case EICStat::MaxHP: return NSLOCTEXT("ICEquipment", "MaxHP", "최대 HP");
        case EICStat::MaxMP: return NSLOCTEXT("ICEquipment", "MaxMP", "최대 MP");
        case EICStat::CriticalChance: return NSLOCTEXT("ICEquipment", "CriticalChance", "치명타 확률");
        default: return FText::FromName(StaticEnum<EICStat>()->GetNameByValue(static_cast<int64>(Stat)));
    }
}

inline FText Describe(const TArray<FICStatModifier>& Modifiers)
{
    FNumberFormattingOptions Format;
    Format.SetAlwaysSign(true).SetMaximumFractionalDigits(2);
    TArray<FText> Parts;
    for(const auto& Modifier:Modifiers)
    {
        if(!FMath::IsNearlyZero(Modifier.Flat))
        {
            const FText Value=Modifier.Stat==EICStat::CriticalChance
                ?FText::Format(NSLOCTEXT("ICEquipment", "ChancePoints", "{0}%p"),FText::AsNumber(Modifier.Flat*100,&Format))
                :FText::AsNumber(Modifier.Flat,&Format);
            Parts.Add(FText::Format(NSLOCTEXT("ICEquipment", "FlatModifier", "{0} {1}"),Label(Modifier.Stat),Value));
        }
        if(!FMath::IsNearlyZero(Modifier.Percent))
            Parts.Add(FText::Format(NSLOCTEXT("ICEquipment", "RateModifier", "{0} {1}"),Label(Modifier.Stat),FText::AsPercent(Modifier.Percent,&Format)));
    }
    return FText::Join(FText::FromString(TEXT(" · ")),Parts);
}
}
