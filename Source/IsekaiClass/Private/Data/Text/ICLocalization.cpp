// 같은 게임 문구를 선택한 언어에 맞게 찾도록 연결합니다.
// 문구의 원본 ID와 실행 중 사용하는 번역 자료를 분리해 관리합니다.

#include "Data/Text/ICLocalization.h"

#include "Dom/JsonObject.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/PolyglotTextData.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Serialization/JsonSerializer.h"

namespace ICLocalizationState
{
constexpr const TCHAR* Cultures[] = {TEXT("ko"), TEXT("en"), TEXT("ja")};
static_assert(UE_ARRAY_COUNT(Cultures) == ICLocalization::LanguageCount);
constexpr const TCHAR* CatalogueFiles[] = {TEXT("English.json"), TEXT("Japanese.json")};

struct FCatalogue
{
    TMap<FString, FString> Exact;
    TArray<FString> Phrases;
};

bool bLoaded = false;
FCatalogue Catalogues[UE_ARRAY_COUNT(CatalogueFiles)];
TMap<FString, FText> Cache;

void ReadCatalogue(FCatalogue& Catalogue, const FString& Path)
{
    FString Source;
    TSharedPtr<FJsonObject> Object;
    if (!FFileHelper::LoadFileToString(Source, *Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Source), Object) || !Object) return;

    for (const auto& Pair : Object->Values)
    {
        FString Value;
        if (Pair.Value->TryGetString(Value) && !Value.IsEmpty()) Catalogue.Exact.Add(FString(*Pair.Key), MoveTemp(Value));
    }
    Catalogue.Exact.GetKeys(Catalogue.Phrases);
    Catalogue.Phrases.Sort([](const FString& A, const FString& B)
    {
        return A.Len() == B.Len() ? A < B : A.Len() > B.Len();
    });
}

void Load()
{
    if (bLoaded) return;
    bLoaded = true;
    const FString Folder = FPaths::ProjectContentDir() / TEXT("IsekaiClass/Localization");
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(CatalogueFiles); ++Index)
        ReadCatalogue(Catalogues[Index], Folder / CatalogueFiles[Index]);

    TArray<FPolyglotTextData> Entries;
    const auto Register = [&Entries](const FString& Namespace, const FString& Key, const FString& Native)
    {
        if (Namespace.IsEmpty() || Key.IsEmpty() || Native.IsEmpty()) return;
        FPolyglotTextData Entry(ELocalizedTextSourceCategory::Game, Namespace, Key, Native, Cultures[0]);
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Catalogues); ++Index)
            if (const FString* Translation = Catalogues[Index].Exact.Find(Native))
                Entry.AddLocalizedString(Cultures[Index + 1], *Translation);
        if (Entry.GetLocalizedCultures().Num()) Entries.Add(MoveTemp(Entry));
    };
    for (const TCHAR* Name : {TEXT("ST_IC_UI"), TEXT("ST_IC_Definitions"), TEXT("ST_IC_Quest"), TEXT("ST_IC_Dialogue")})
    {
        const FString Path = FString::Printf(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/%s.%s"), Name, Name);
        if (auto* Table = LoadObject<UStringTable>(nullptr, *Path))
        {
            const auto Strings = Table->GetStringTable();
            Strings->EnumerateSourceStrings([&](const FString& Key, const FString& Native)
            {
                Register(Strings->GetNamespace(), Key, Native);
                return true;
            });
        }
    }
    FString KeySource;
    TArray<TSharedPtr<FJsonValue>> Keys;
    if (FFileHelper::LoadFileToString(KeySource, *(Folder / TEXT("NativeKeys.json"))) &&
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(KeySource), Keys))
    {
        for (const auto& Value : Keys)
            if (const auto Row = Value->AsObject())
                Register(Row->GetStringField(TEXT("namespace")), Row->GetStringField(TEXT("key")), Row->GetStringField(TEXT("source")));
    }
    FTextLocalizationManager::Get().RegisterPolyglotTextData(Entries, true);
}

FString Translate(const FCatalogue& Catalogue, const FString& Source)
{
    if (const FString* Exact = Catalogue.Exact.Find(Source)) return *Exact;

    // Legacy notices assembled as strings still use known phrases. Match against the original input only.
    struct FMatch { int32 Start; int32 Length; const FString* Translation; };
    TArray<FMatch, TInlineAllocator<8>> Matches;
    for (const FString& Phrase : Catalogue.Phrases)
    {
        if (Phrase.Len() < 2 || Phrase.Len() > Source.Len()) continue;
        int32 Start = Source.Find(Phrase, ESearchCase::CaseSensitive);
        while (Start != INDEX_NONE)
        {
            const int32 End = Start + Phrase.Len();
            if (!Matches.ContainsByPredicate([Start, End](const FMatch& Match)
                { return Start < Match.Start + Match.Length && Match.Start < End; }))
                Matches.Add({Start, Phrase.Len(), Catalogue.Exact.Find(Phrase)});
            if (End == Source.Len()) break;
            Start = Source.Find(Phrase, ESearchCase::CaseSensitive, ESearchDir::FromStart, End);
        }
    }
    Matches.Sort([](const FMatch& A, const FMatch& B) { return A.Start > B.Start; });
    FString Result = Source;
    for (const FMatch& Match : Matches)
        Result = Result.Left(Match.Start) + *Match.Translation + Result.Mid(Match.Start + Match.Length);
    return Result;
}

bool HasKorean(const FString& Value)
{
    for (TCHAR C : Value)
        if (C >= 0xAC00 && C <= 0xD7A3) return true;
    return false;
}
}

void ICLocalization::ApplyLanguage(int32 Language)
{
    ICLocalizationState::Load();
    const FString Culture = ICLocalizationState::Cultures[Language >= 0 && Language < LanguageCount ? Language : 0];
#if WITH_EDITOR
    if (GIsEditor)
    {
        // The game language must not change the editor's language or locale.
        FTextLocalizationManager::Get().ConfigureGameLocalizationPreviewLanguage(Culture);
        FTextLocalizationManager::Get().EnableGameLocalizationPreview(Culture);
    }
    else
#endif
    {
        FInternationalization::Get().SetCurrentCulture(Culture);
    }
    FTextLocalizationManager::Get().WaitForAsyncTasks();
}

FText ICLocalization::Localize(const FText& Text)
{
    using namespace ICLocalizationState;
    if (Text.IsCultureInvariant() && !Text.IsInitializedFromString()) return Text;
    const FString* Native = FTextInspector::GetSourceString(Text);
    const FString Source = Native ? *Native : Text.ToString();
    if (!HasKorean(Source)) return Text;
    Load();
    if (const FText* Existing = Cache.Find(Source)) return *Existing;

    const FTCHARToUTF8 Bytes(*Source);
    const FString Key = FMD5::HashBytes(reinterpret_cast<const uint8*>(Bytes.Get()), Bytes.Length());
    FPolyglotTextData Data(ELocalizedTextSourceCategory::Game, TEXT("IC.Runtime"), Key, Source, Cultures[0]);
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Catalogues); ++Index)
    {
        const FString Translation = Translate(Catalogues[Index], Source);
        if (Translation != Source) Data.AddLocalizedString(Cultures[Index + 1], Translation);
    }
    if (Data.GetLocalizedCultures().IsEmpty()) return Text;
    FTextLocalizationManager::Get().RegisterPolyglotTextData(Data, true);
    return Cache.Add(Source, Data.GetText());
}
