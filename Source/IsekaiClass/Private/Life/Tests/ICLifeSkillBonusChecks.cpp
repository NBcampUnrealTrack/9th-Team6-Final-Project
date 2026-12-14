// 생활 관련 스킬이 활동의 시간이나 보너스에 적용되는지 검사합니다.
// 스킬을 적용하기 전후의 실제 결과를 비교합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Life/Production/ICLifeSkillBonuses.h"
#include "Data/Rows/Combat/ICStatusEffectRow.h"
#include "Data/Rows/Life/ICRecipeRow.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICLifeSkillBonusCheck,"IC.Life.SkillBonusBoundaries",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICLifeSkillBonusCheck::RunTest(const FString&)
{
    FICLifeSkillBonuses B;FICStatusEffectRow A,C;
    A.LifeDurationMultipliers.Add(TEXT("cook"),.8);C.LifeDurationMultipliers.Add(TEXT("smoke"),.7);
    A.LifeQualityUpgradeChances.Add(TEXT("cook"),.2);C.LifeQualityUpgradeChances.Add(TEXT("cook"),.15);
    A.LifeExtraYieldChances.Add(TEXT("fish"),1.);A.ShopSellMultiplier=1.15;A.ShopBuyMultiplier=.85;
    B.Include(A);B.Include(C);B.Include(A);
    FICRecipeRow Recipe;Recipe.MasteryTrack=TEXT("cook");Recipe.StationType=TEXT("SMOKE");
    TestEqual(TEXT("Station and mastery discounts use best single value"),B.RecipeDuration(Recipe),.7);
    TestEqual(TEXT("Repeated quality statuses do not add or compound"),B.RecipeQuality(Recipe),.2);
    TestEqual(TEXT("Grade upgrades by one"),B.UpgradeGrade(1,TEXT("cook"),.19),2);
    TestEqual(TEXT("Exact boundary does not win"),B.UpgradeGrade(1,TEXT("cook"),.2),1);
    TestEqual(TEXT("R remains the grade ceiling"),B.UpgradeGrade(4,TEXT("cook"),0),4);
    TestEqual(TEXT("Yield one means one extra, never one extra per effect"),B.BonusYield(TEXT("fish"),.999),1);
    TestEqual(TEXT("No cross-track bonus"),B.BonusYield(TEXT("farm"),0),0);
    TestEqual(TEXT("Skill discount applies"),B.PurchasePrice(100,20,0),85);
    TestEqual(TEXT("Affinity wins without stacking"),B.PurchasePrice(100,20,.2),80);
    TestTrue(TEXT("Buy/sell cannot mint gold even at full affinity"),B.PurchasePrice(100,80,1)>FMath::FloorToInt(80*B.Sell));
    FICActiveEffectState Food;Food.CapturedMagnitudes.Add(TEXT("ItemPotency"),1.2);
    TestTrue(TEXT("Food buffs amplify the bonus rather than the whole stat"),FMath::IsNearlyEqual(Food.ScaleMultiplier(1.25),1.3));
    TestTrue(TEXT("Food protection amplifies the reduction"),FMath::IsNearlyEqual(Food.ScaleMultiplier(.8),.76));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICLifeSkillExpiryCheck,"IC.Life.SkillBonusExpiry",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICLifeSkillExpiryCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();auto* Catalog=NewObject<UICDefinitionCatalog>(GI);
    auto* Table=NewObject<UDataTable>(GI);Table->RowStruct=FICStatusEffectRow::StaticStruct();
    FICStatusEffectRow Rule;Rule.ID=TEXT("STE_TEST_LIFE");Rule.MasteryXPBonus.Add(TEXT("cook"),.25);Rule.FoodDurationMultiplier=1.25;
    Table->AddRow(Rule.ID,Rule);FICDefinitionBinding Binding;Binding.Type=EICDefinitionType::StatusEffect;Binding.RowStruct=FICStatusEffectRow::StaticStruct();Binding.Table=Table;Catalog->Tables.Add(Binding);Definitions->ConfigureCatalog(Catalog);
    FICWorldState State;FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;P.HP=50;
    FICActiveEffectState E;E.InstanceID=FGuid::NewGuid();E.EffectID=Rule.ID;E.ExpiresAtPlaySecond=60;P.Combat.Effects.Add(E);State.Characters.Add(P.CharacterId,P);
    TestEqual(TEXT("Active mastery buff applies"),FICLifeSkillBonuses::Resolve(State,Definitions,59).MasteryXP.FindRef(TEXT("cook")),.25);
    const auto Captured=FICLifeSkillBonuses::Resolve(State,Definitions,59);
    TestEqual(TEXT("Expiry inclusive boundary removes bonus"),FICLifeSkillBonuses::Resolve(State,Definitions,60).FoodDuration,1.);
    TestEqual(TEXT("Already captured food duration is stable"),Captured.FoodDuration,1.25);
    State.Characters.FindChecked(P.CharacterId).Combat.Effects[0].bHarmful=true;
    TestEqual(TEXT("Harmful effect cannot grant life bonus"),FICLifeSkillBonuses::Resolve(State,Definitions,10).FoodDuration,1.);
    State.Characters.FindChecked(P.CharacterId).Combat.Effects[0].bHarmful=false;State.Characters.FindChecked(P.CharacterId).HP=0;
    TestEqual(TEXT("Dead character cannot grant life bonus"),FICLifeSkillBonuses::Resolve(State,Definitions,10).FoodDuration,1.);
    GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
