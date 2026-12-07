#pragma once
#include "CoreMinimal.h"

class UICDefinitionSubsystem;
struct FICWorldState;
struct FICCharacterState;
struct FICStatusEffectRow;
struct FICRecipeRow;

/** Resolved from a transaction snapshot. Expired/downed/hostile sources never contribute. */
struct ISEKAICLASS_API FICLifeSkillBonuses
{
    TMap<FName,double> Duration, Quality, ExtraYield, RareYield, MasteryXP;
    double FoodDuration=1, FoodPotency=1, Sell=1, Buy=1, Loot=1;
    void Include(const FICStatusEffectRow& Row);
    double WorkDuration(FName Track) const;
    double RecipeDuration(const FICRecipeRow& Recipe) const;
    double RecipeQuality(const FICRecipeRow& Recipe) const;
    int32 UpgradeGrade(int32 Grade,FName Track,double Roll) const;
    int32 BonusYield(FName Track,double Roll) const;
    int32 PurchasePrice(int32 BasePrice,int32 BaseSellPrice,double AffinityDiscount) const;
    static FICLifeSkillBonuses Resolve(const FICWorldState& State,UICDefinitionSubsystem* Definitions,double Now);
    static FICLifeSkillBonuses ResolveCharacter(const FICCharacterState& Character,UICDefinitionSubsystem* Definitions,double Now);
};
