// 번역 자료의 키와 문구를 검사하거나 내보내는 에디터용 명령입니다.
// 게임을 직접 플레이하지 않고 커맨드렛으로 실행해 한국어 원문과 번역 연결을 확인합니다.

#include "ICLocalizationAuditCommandlet.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Internationalization/Regex.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
struct FExactTextKeys : DefaultKeyFuncs<FString>
{
    static bool Matches(const FString& Left, const FString& Right)
    {
        return Left.Equals(Right, ESearchCase::CaseSensitive);
    }
};

template<class ValueType>
struct TExactTextMapKeys : TDefaultMapHashableKeyFuncs<FString, ValueType, false>
{
    static bool Matches(const FString& Left, const FString& Right)
    {
        return FExactTextKeys::Matches(Left, Right);
    }
};

template<class ValueType>
using TExactTextMap = TMap<FString, ValueType, FDefaultSetAllocator, TExactTextMapKeys<ValueType>>;

using FTranslations = TExactTextMap<FString>;

struct FNativeString
{
    FString Namespace;
    FString Key;
    FString Source;

    bool operator==(const FNativeString& Other) const
    {
        return FExactTextKeys::Matches(Namespace, Other.Namespace) && FExactTextKeys::Matches(Key, Other.Key) &&
            FExactTextKeys::Matches(Source, Other.Source);
    }

    friend uint32 GetTypeHash(const FNativeString& Value)
    {
        return HashCombineFast(HashCombineFast(GetTypeHash(Value.Namespace), GetTypeHash(Value.Key)), GetTypeHash(Value.Source));
    }
};

struct FSourceCatalogue
{
    TExactTextMap<TArray<FString>> Text;
    TSet<FNativeString> NativeStrings;
};

void SortText(TArray<FString>& Values)
{
    Values.Sort([](const FString& A, const FString& B) { return A.Compare(B, ESearchCase::CaseSensitive) < 0; });
}

bool HasHangul(const FString& Text)
{
    for (const TCHAR Letter : Text)
        if (Letter >= 0xAC00 && Letter <= 0xD7A3) return true;
    return false;
}

FString DecodeLiteral(const FString& Literal)
{
    TArray<TSharedPtr<FJsonValue>> Parsed;
    if (FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(TEXT("[") + Literal + TEXT("]")), Parsed) &&
        Parsed.Num() == 1 && Parsed[0]->Type == EJson::String)
    {
        return Parsed[0]->AsString();
    }
    return Literal.Mid(1, Literal.Len() - 2);
}

void AddKorean(FSourceCatalogue& Catalogue, const FString& Text, const FString& Location)
{
    if (HasHangul(Text)) Catalogue.Text.FindOrAdd(Text).AddUnique(Location);
}

void AddNativeText(FSourceCatalogue& Catalogue, const FString& Text, const FString& Location)
{
    static const FRegexPattern Literal(TEXT(R"ic("(?:\\.|[^"\\])*")ic"));
    static const FRegexPattern Namespace(TEXT(R"ic(#define\s+LOCTEXT_NAMESPACE\s+("(?:\\.|[^"\\])*"))ic"));
    static const FRegexPattern Macros(TEXT(R"ic(\b(NSLOCTEXT|LOCTEXT)\s*\(\s*("(?:\\.|[^"\\])*"(?:\s*,\s*"(?:\\.|[^"\\])*")+)\s*\))ic"));
    FRegexMatcher NamespaceMatch(Namespace, Text);
    const bool bHasNamespace = NamespaceMatch.FindNext();
    const FString LocalNamespace = bHasNamespace ? DecodeLiteral(NamespaceMatch.GetCaptureGroup(1)) : FString();
    FRegexMatcher Match(Macros, Text);
    while (Match.FindNext())
    {
        const FString Arguments = Match.GetCaptureGroup(2);
        FRegexMatcher Argument(Literal, Arguments);
        TArray<FString> Values;
        while (Argument.FindNext()) Values.Add(Argument.GetCaptureGroup(0));
        const bool bLocal = Match.GetCaptureGroup(1) == TEXT("LOCTEXT");
        if ((!bLocal && Values.Num() != 3) || (bLocal && (!bHasNamespace || Values.Num() != 2))) continue;
        FString Source = DecodeLiteral(Values.Last());
        if (!HasHangul(Source)) continue;
        AddKorean(Catalogue, Source, Location);
        Catalogue.NativeStrings.Add({bLocal ? LocalNamespace : DecodeLiteral(Values[0]),
            DecodeLiteral(Values[Values.Num() - 2]), MoveTemp(Source)});
    }
}

bool ReadFile(const FString& Path, FString& Text)
{
    if (!FFileHelper::LoadFileToString(Text, *Path))
    {
        UE_LOG(LogTemp, Error, TEXT("Could not read %s"), *Path);
        return false;
    }
    return true;
}

bool IsInFolder(const FString& Path, const TCHAR* Folder)
{
    return Path.Contains(FString(TEXT("/")) + Folder + TEXT("/"), ESearchCase::CaseSensitive);
}

bool GatherSources(FSourceCatalogue& Catalogue)
{
    static const FRegexPattern TextMacro(TEXT(R"ic(\bTEXT\s*\(\s*("(?:\\.|[^"\\])*")\s*\))ic"));
    auto& Files = IFileManager::Get();
    const FString Root = FPaths::ProjectDir();
    TArray<FString> Paths;
    Files.FindFilesRecursive(Paths, *(Root / TEXT("Source/IsekaiClass")), TEXT("*"), true, false);
    SortText(Paths);
    for (FString& Path : Paths)
    {
        FPaths::NormalizeFilename(Path);
        const FString Extension = FPaths::GetExtension(Path);
        if ((Extension != TEXT("h") && Extension != TEXT("cpp")) ||
            IsInFolder(Path, TEXT("Tests")) || IsInFolder(Path, TEXT("Debug"))) continue;
        FString Text;
        if (!ReadFile(Path, Text)) return false;
        const FString Location = FPaths::GetCleanFilename(Path);
        AddNativeText(Catalogue, Text, Location);
        FRegexMatcher Macro(TextMacro, Text);
        while (Macro.FindNext()) AddKorean(Catalogue, DecodeLiteral(Macro.GetCaptureGroup(1)), Location);
    }

    static const TSet<FString> TextColumns = {
        TEXT("DisplayName"), TEXT("PetName"), TEXT("PetBuffDescription"), TEXT("Hint"), TEXT("Text"),
        TEXT("Title"), TEXT("Description"), TEXT("Label"), TEXT("Prompt")
    };
    Paths.Reset();
    Files.FindFilesRecursive(Paths, *(Root / TEXT("Data")), TEXT("DT_IC_*.csv"), true, false);
    SortText(Paths);
    for (FString& Path : Paths)
    {
        FPaths::NormalizeFilename(Path);
        if (IsInFolder(Path, TEXT("Development")) || IsInFolder(Path, TEXT("Localization"))) continue;
        FString Text;
        if (!ReadFile(Path, Text)) return false;
        const FCsvParser CSV(MoveTemp(Text));
        const auto& Rows = CSV.GetRows();
        if (Rows.IsEmpty()) continue;
        const FString Location = FPaths::GetBaseFilename(Path);
        const auto& Header = Rows[0];
        for (int32 Index = 1; Index < Rows.Num(); ++Index)
        {
            const auto& Row = Rows[Index];
            for (int32 Column = 0; Column < FMath::Min(Row.Num(), Header.Num()); ++Column)
            {
                const FString Value(Row[Column]);
                if (!HasHangul(Value)) continue;
                if (TextColumns.Contains(Header[Column]) && !Value.Left(14).Contains(TEXT("(")))
                    AddKorean(Catalogue, Value, Location);
                AddNativeText(Catalogue, Value, Location);
            }
        }
    }

    const FString StringTables = Root / TEXT("Data/StringTables");
    Paths.Reset();
    Files.FindFiles(Paths, *(StringTables / TEXT("ST_IC_*.csv")), true, false);
    SortText(Paths);
    for (const FString& File : Paths)
    {
        FString Text;
        if (!ReadFile(StringTables / File, Text)) return false;
        const FCsvParser CSV(MoveTemp(Text));
        const auto& Rows = CSV.GetRows();
        if (Rows.IsEmpty()) continue;
        const int32 Column = Rows[0].IndexOfByPredicate([](const TCHAR* Key)
        {
            return FCString::Strcmp(Key, TEXT("SourceString")) == 0;
        });
        if (Column == INDEX_NONE)
        {
            UE_LOG(LogTemp, Error, TEXT("Missing SourceString column: %s"), *File);
            return false;
        }
        for (int32 Index = 1; Index < Rows.Num(); ++Index)
            if (Rows[Index].IsValidIndex(Column))
                AddKorean(Catalogue, FString(Rows[Index][Column]).Replace(TEXT("\\n"), TEXT("\n")), FPaths::GetBaseFilename(File));
    }
    return !Catalogue.Text.IsEmpty();
}

TArray<FString> FormatArguments(const FString& Value)
{
    static const FRegexPattern Format(TEXT(R"ic(\{[a-zA-Z_0-9]+\}|%(?:[-+0# ]*\d*(?:\.\d+)?)[sdfiuxXc](?![A-Za-z])|%%|</?(?:[a-zA-Z][^<>]*?)?>)ic"));
    FRegexMatcher Match(Format, Value);
    TArray<FString> Tokens;
    while (Match.FindNext()) Tokens.Add(Match.GetCaptureGroup(0));
    SortText(Tokens);
    return Tokens;
}

bool IsValidTranslation(const FString& Source, const FString& Target)
{
    if (Target.TrimStartAndEnd().IsEmpty() || HasHangul(Target)) return false;
    const auto SourceArguments = FormatArguments(Source);
    const auto TargetArguments = FormatArguments(Target);
    if (SourceArguments.Num() != TargetArguments.Num()) return false;
    for (int32 Index = 0; Index < SourceArguments.Num(); ++Index)
        if (!FExactTextKeys::Matches(SourceArguments[Index], TargetArguments[Index])) return false;
    return true;
}

bool LoadTranslations(const TCHAR* Language, FTranslations& Out)
{
    const FString Catalogue = FPaths::ProjectContentDir() / TEXT("IsekaiClass/Localization") / (FString(Language) + TEXT(".json"));
    FString Text;
    if (!ReadFile(Catalogue, Text)) return false;
    TSharedPtr<FJsonObject> Dictionary;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Dictionary) || !Dictionary)
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid catalogue: %s"), *Catalogue);
        return false;
    }
    for (const auto& Entry : Dictionary->Values)
        if (Entry.Value->Type == EJson::String) Out.Add(FString(*Entry.Key), Entry.Value->AsString());

    const FString Data = FPaths::ProjectDir() / TEXT("Data/Localization");
    TArray<FString> Overrides;
    IFileManager::Get().FindFiles(Overrides, *(Data / (FString(Language) + TEXT("_*.tsv"))), true, false);
    SortText(Overrides);
    for (const FString& File : Overrides)
    {
        if (!ReadFile(Data / File, Text)) return false;
        // FCsvParser handles escaped quotes and multiline fields. Route the TSV separators
        // through it after protecting literal commas, so the project uses one quote parser.
        constexpr TCHAR ProtectedComma = 0x1F;
        if (Text.Contains(FString::Chr(ProtectedComma))) return false;
        Text.ReplaceCharInline(TEXT(','), ProtectedComma);
        Text.ReplaceCharInline(TEXT('\t'), TEXT(','));
        const FCsvParser TSV(MoveTemp(Text));
        for (const auto& Row : TSV.GetRows())
        {
            if (Row.Num() != 2 || !*Row[0] || *Row[0] == TEXT('#')) continue;
            FString Source(Row[0]);
            FString Target(Row[1]);
            for (auto* Cell : {&Source, &Target})
            {
                Cell->ReplaceCharInline(TEXT(','), TEXT('\t'));
                Cell->ReplaceCharInline(ProtectedComma, TEXT(','));
                Cell->ReplaceInline(TEXT("\\n"), TEXT("\n"), ESearchCase::CaseSensitive);
            }
            if (!IsValidTranslation(Source, Target))
            {
                UE_LOG(LogTemp, Error, TEXT("Invalid override in %s: %s"), *File, *Source);
                return false;
            }
            Out.Add(MoveTemp(Source), MoveTemp(Target));
        }
    }
    return true;
}

bool SaveJson(const TSharedRef<FJsonObject>& Object, const FString& Path)
{
    FString Text;
    FJsonSerializer::Serialize(Object, TJsonWriterFactory<>::Create(&Text));
    return FFileHelper::SaveStringToFile(Text + TEXT("\n"), *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

TSharedRef<FJsonObject> MakeTranslationObject(const FTranslations& Translations)
{
    auto Object = MakeShared<FJsonObject>();
    TArray<FString> Keys;
    Translations.GetKeys(Keys);
    SortText(Keys);
    for (const FString& Key : Keys)
    {
        const FString& Target = Translations.FindChecked(Key);
        if (IsValidTranslation(Key, Target)) Object->SetStringField(Key, Target);
    }
    return Object;
}

FString EscapeCsv(const FString& Value)
{
    return Value.Contains(TEXT(",")) || Value.Contains(TEXT("\"")) || Value.Contains(TEXT("\n")) || Value.Contains(TEXT("\r"))
        ? TEXT("\"") + Value.Replace(TEXT("\""), TEXT("\"\"")) + TEXT("\"") : Value;
}

bool Export(const FSourceCatalogue& Catalogue, const FTranslations& English, const FTranslations& Japanese)
{
    const FString Directory = FPaths::ProjectSavedDir() / TEXT("ICLocalizationExport");
    if (!IFileManager::Get().MakeDirectory(*Directory, true) && !IFileManager::Get().DirectoryExists(*Directory)) return false;
    TArray<FString> Sources;
    Catalogue.Text.GetKeys(Sources);
    SortText(Sources);
    FString CSV = TEXT("Korean,English,Japanese,Source\r\n");
    auto Missing = MakeShared<FJsonObject>();
    for (const FString& Source : Sources)
    {
        const FString* EN = English.Find(Source);
        const FString* JA = Japanese.Find(Source);
        const bool bEnglish = EN && IsValidTranslation(Source, *EN);
        const bool bJapanese = JA && IsValidTranslation(Source, *JA);
        TArray<FString> Locations = Catalogue.Text.FindChecked(Source);
        SortText(Locations);
        CSV += EscapeCsv(Source) + TEXT(",") + (bEnglish ? EscapeCsv(*EN) : FString()) + TEXT(",") +
            (bJapanese ? EscapeCsv(*JA) : FString()) + TEXT(",") + EscapeCsv(FString::Join(Locations, TEXT(" / "))) + TEXT("\r\n");
        if (!bEnglish || !bJapanese)
        {
            TArray<TSharedPtr<FJsonValue>> Values;
            for (const FString& Location : Locations) Values.Add(MakeShared<FJsonValueString>(Location));
            Missing->SetArrayField(Source, MoveTemp(Values));
        }
    }

    TArray<TSharedPtr<FJsonValue>> NativeKeys;
    for (const FNativeString& Key : Catalogue.NativeStrings)
    {
        auto Value = MakeShared<FJsonObject>();
        Value->SetStringField(TEXT("namespace"), Key.Namespace);
        Value->SetStringField(TEXT("key"), Key.Key);
        Value->SetStringField(TEXT("source"), Key.Source);
        NativeKeys.Add(MakeShared<FJsonValueObject>(Value));
    }
    FString NativeJson;
    FJsonSerializer::Serialize(NativeKeys, TJsonWriterFactory<>::Create(&NativeJson));
    return SaveJson(MakeTranslationObject(English), Directory / TEXT("English.json")) &&
        SaveJson(MakeTranslationObject(Japanese), Directory / TEXT("Japanese.json")) &&
        SaveJson(Missing, Directory / TEXT("MissingGameText.json")) &&
        FFileHelper::SaveStringToFile(NativeJson + TEXT("\n"), *(Directory / TEXT("NativeKeys.json")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) &&
        FFileHelper::SaveStringToFile(CSV, *(Directory / TEXT("GameText.csv")), FFileHelper::EEncodingOptions::ForceUTF8);
}
}

UICLocalizationAuditCommandlet::UICLocalizationAuditCommandlet()
{
    IsEditor = true;
    IsClient = false;
    IsServer = false;
    LogToConsole = true;
}

int32 UICLocalizationAuditCommandlet::Main(const FString& Params)
{
    FSourceCatalogue Catalogue;
    FTranslations English;
    FTranslations Japanese;
    if (!GatherSources(Catalogue) || !LoadTranslations(TEXT("English"), English) || !LoadTranslations(TEXT("Japanese"), Japanese))
        return 1;

    int32 EnglishCount = 0;
    int32 JapaneseCount = 0;
    TArray<FString> Missing;
    for (const auto& Entry : Catalogue.Text)
    {
        const FString& Source = Entry.Key;
        const FString* EN = English.Find(Source);
        const FString* JA = Japanese.Find(Source);
        const bool bEnglish = EN && IsValidTranslation(Source, *EN);
        const bool bJapanese = JA && IsValidTranslation(Source, *JA);
        EnglishCount += bEnglish;
        JapaneseCount += bJapanese;
        if (!bEnglish || !bJapanese)
            Missing.Add(FString::Printf(TEXT("%s%s\t%s"), bEnglish ? TEXT("") : TEXT("en "),
                bJapanese ? TEXT("") : TEXT("ja"), *Source.Replace(TEXT("\n"), TEXT("\\n"))));
    }
    Missing.Sort();
    const FString Report = FPaths::ProjectLogDir() / TEXT("ICLocalizationAudit-Missing.tsv");
    UE_LOG(LogTemp, Display, TEXT("%d sources, en %d, ja %d. Missing or invalid translations: %d"),
        Catalogue.Text.Num(), EnglishCount, JapaneseCount, Missing.Num());
    if (!FFileHelper::SaveStringArrayToFile(Missing, *Report, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        return 1;
    if (FParse::Param(*Params, TEXT("Export")) && !Export(Catalogue, English, Japanese))
    {
        UE_LOG(LogTemp, Error, TEXT("Could not export catalogues to Saved/ICLocalizationExport."));
        return 1;
    }
    return Missing.IsEmpty() ? 0 : 1;
}
