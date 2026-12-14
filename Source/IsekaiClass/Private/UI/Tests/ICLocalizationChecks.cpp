// UI가 한국어 원문과 번역을 올바르게 읽는지 확인합니다.
// 언어를 바꿨을 때 화면 문구와 서식이 기대한 값으로 표시되는지 검사합니다.

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Font.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "UI/Framework/ICText.h"
#include "Data/Text/ICLocalization.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Misc/ScopeExit.h"
#include "World/ICAtlasCatalog.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICLanguageRoundTrip,"IC.Polish.LanguageRoundTrip",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::EngineFilter)
bool FICLanguageRoundTrip::RunTest(const FString&)
{
    auto& Internationalization=FInternationalization::Get();
    auto& Localization=FTextLocalizationManager::Get();
    const FString PreviousLanguage=Internationalization.GetCurrentLanguage()->GetName();
    const FString PreviousLocale=Internationalization.GetCurrentLocale()->GetName();
#if WITH_EDITOR
    const FString PreviousPreviewLanguage=Localization.GetConfiguredGameLocalizationPreviewLanguage();
    const bool WasPreviewEnabled=Localization.IsGameLocalizationPreviewEnabled();
#endif
    ON_SCOPE_EXIT
    {
        Internationalization.SetCurrentLanguage(PreviousLanguage);
        Internationalization.SetCurrentLocale(PreviousLocale);
#if WITH_EDITOR
        if(GIsEditor)
        {
            Localization.ConfigureGameLocalizationPreviewLanguage(PreviousPreviewLanguage);
            if(WasPreviewEnabled)Localization.EnableGameLocalizationPreview(PreviousPreviewLanguage);
            else Localization.DisableGameLocalizationPreview();
        }
#endif
        Localization.WaitForAsyncTasks();
    };
#if WITH_EDITOR
    if(GIsEditor)
    {
        Internationalization.SetCurrentLanguage(TEXT("en"));
        Internationalization.SetCurrentLocale(TEXT("ko-KR"));
        Localization.WaitForAsyncTasks();
    }
#endif
    auto CheckCulture=[&](const FString& GameCulture)
    {
        FString ExpectedLanguage=GameCulture,ExpectedLocale=GameCulture;
#if WITH_EDITOR
        if(GIsEditor){ExpectedLanguage=TEXT("en");ExpectedLocale=TEXT("ko-KR");}
#endif
        TestEqual(FString::Printf(TEXT("Language after selecting %s"),*GameCulture),Internationalization.GetCurrentLanguage()->GetName(),ExpectedLanguage);
        TestEqual(FString::Printf(TEXT("Locale after selecting %s"),*GameCulture),Internationalization.GetCurrentLocale()->GetName(),ExpectedLocale);
    };
    ICLocalization::ApplyLanguage(0);
    CheckCulture(TEXT("ko"));
    FText Label=ICLocalization::Localize(FText::FromString(TEXT("체력 포션")));
    const auto RegionIDs = ICAtlas::RegionIDs();
    TestEqual(TEXT("Atlas has seventeen region names"), RegionIDs.Num(), 17);
    TArray<FText> AtlasNames;
    for (const FName ID : RegionIDs) AtlasNames.Add(ICAtlas::Region(ID)->GetDisplayName());
    TestEqual(TEXT("Korean remains the source language"),Label.ToString(),FString(TEXT("체력 포션")));
    ICLocalization::ApplyLanguage(1);
    CheckCulture(TEXT("en"));
    TestEqual(TEXT("An existing label updates to English"),Label.ToString(),FString(TEXT("Health Potion")));
    TestEqual(TEXT("String table resolves in English"),ICText::Get(TEXT("Save_Complete")).ToString(),FString(TEXT("Save complete")));
    const FText Format=NSLOCTEXT("ICInventoryMenu","GoldBalance","보유 골드  {0} G");
    TestFalse(TEXT("Formatted native text translates before its arguments are applied"),FText::Format(ICLocalization::Localize(Format),42).ToString().Contains(TEXT("골드")));
    const auto CheckAtlas = [&](const TCHAR* Expected)
    {
        if (!AtlasNames.IsEmpty()) TestEqual(TEXT("Existing atlas label changes language"), AtlasNames[0].ToString(), FString(Expected));
        for (int32 Index = 0; Index < AtlasNames.Num(); ++Index)
        {
            const auto* Region = ICAtlas::Region(RegionIDs[Index]);
            TestFalse(*FString::Printf(TEXT("%s has a translated name"), *RegionIDs[Index].ToString()),
                AtlasNames[Index].ToString() == Region->DisplayName.ToString());
            TestEqual(TEXT("Warp identity is language independent"), ICAtlas::RegionForWarp(Region->WarpID)->RegionID, RegionIDs[Index]);
        }
    };
    CheckAtlas(TEXT("Country Village"));
    ICLocalization::ApplyLanguage(2);
    CheckCulture(TEXT("ja"));
    CheckAtlas(TEXT("のどかな村"));
    TestEqual(TEXT("An existing label updates to Japanese"),Label.ToString(),FString(TEXT("回復ポーション")));
    TestEqual(TEXT("An entered name keeps its spelling"), ICLocalization::Localize(FText::AsCultureInvariant(TEXT("시골마을"))).ToString(), FString(TEXT("시골마을")));
    ICLocalization::ApplyLanguage(0);TestEqual(TEXT("Switching back restores the Korean text"),Label.ToString(),FString(TEXT("체력 포션")));
    CheckCulture(TEXT("ko"));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICLocalizationAssetsCheck,"IC.UI.LocalizationAssets",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FICLocalizationAssetsCheck::RunTest(const FString& Parameters)
{
    auto* Table=LoadObject<UStringTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.ST_IC_UI"));
    auto* Font=LoadObject<UFont>(nullptr,TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_UI.FONT_IC_UI"));
    if (!TestNotNull(TEXT("UI String Table"),Table) || !TestNotNull(TEXT("UI Composite Font"),Font)) return false;

    for (const TCHAR* Key : {TEXT("Continue_NoSave"),TEXT("Save_InvalidSlot"),TEXT("Save_Region1"),TEXT("Interaction_NoBox")})
    {
        FString Source;
        TestTrue(FString::Printf(TEXT("String Table key %s"),Key),Table->GetStringTable()->GetSourceString(FTextKey(Key),Source));
        TestFalse(FString::Printf(TEXT("Source text for %s"),Key),Source.IsEmpty());
    }
    TestTrue(TEXT("Formatted save notice resolves"),!ICText::FormatText(TEXT("Save_ManualResult"),1,ICText::Get(TEXT("Save_Complete"))).IsEmpty());

    const auto& Composite=Font->GetInternalCompositeFont();
    TestTrue(TEXT("CJK fallback face is packaged"),Composite.FallbackTypeface.Typeface.Fonts.Num()>0);
    TestTrue(TEXT("Japanese culture face exists"),Composite.SubTypefaces.ContainsByPredicate([](const FCompositeSubFont& Face)
    { return Face.Cultures == TEXT("ja") && Face.Typeface.Fonts.Num()>0; }));
    return true;
}
#endif
