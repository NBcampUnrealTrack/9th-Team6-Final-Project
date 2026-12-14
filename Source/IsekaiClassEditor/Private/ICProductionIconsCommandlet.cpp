// 그림 원본을 Unreal 텍스처로 가져오고 아이템 아이콘에 연결합니다.
// 아이콘 파일과 아이템 ID를 연결한 목록을 받아 에셋이나 데이터가 맞는지 검사하는 실행 경로도 있습니다.

#include "ICProductionIconsCommandlet.h"

#include "AssetImportTask.h"
#include "AssetToolsModule.h"
#include "Blueprint/WidgetTree.h"
#include "Data/Rows/Items/ICItemRows.h"
#include "Dom/JsonObject.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Factories/TextureFactory.h"
#include "HAL/FileManager.h"
#include "IAssetTools.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "UI/Life/ICCraftingStationWidget.h"
#include "UI/Life/ICPlayerHouseWidget.h"
#include "UObject/SavePackage.h"
#include "WidgetBlueprint.h"

namespace
{
constexpr const TCHAR* ItemTablePath = TEXT("/Game/IsekaiClass/Data/DataTable/Items/DT_IC_Item.DT_IC_Item");
constexpr const TCHAR* IconDirectory = TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Icons");
constexpr const TCHAR* ConstructionWidgetPath = TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerHouse.WBP_IC_PlayerHouse");

const TCHAR* RecipeWidgets[] = {
    TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_RecipeChoice.WBP_IC_RecipeChoice"),
    TEXT("/Game/IsekaiClass/Life/Crafting/WBP_IC_CraftingStation.WBP_IC_CraftingStation"),
    TEXT("/Game/IsekaiClass/Life/Cooking/WBP_IC_CookingStation.WBP_IC_CookingStation")
};

struct FIconImport
{
    FString Filename;
    FString Name;
    FString ObjectPath;
    FICItemRow* Row = nullptr;
    UTexture2D* Texture = nullptr;
};

bool ReadIconManifest(const FString& Filename, TMap<FString, FString>& Bindings)
{
    FString Json;
    TSharedPtr<FJsonObject> Manifest;
    if (!FFileHelper::LoadFileToString(Json, *Filename) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Manifest) || !Manifest)
        return false;
    for (const auto& Pair : Manifest->Values)
    {
        FString Stem;
        if (Pair.Key.IsEmpty() || !Pair.Value->TryGetString(Stem) || Stem.IsEmpty() ||
            FPaths::GetCleanFilename(Stem) != Stem || Stem.Contains(TEXT(".")))
            return false;
        Bindings.Add(FString(*Pair.Key), MoveTemp(Stem));
    }
    return !Bindings.IsEmpty();
}

bool PrepareTexture(FIconImport& Entry, const FString& SourceDir, const FString& Stem, bool bVerify)
{
    Entry.Filename = SourceDir / (Stem + TEXT(".png"));
    Entry.Name = TEXT("T_IC_WC_Production_") + Stem;
    Entry.ObjectPath = FString(IconDirectory) / (Entry.Name + TEXT(".") + Entry.Name);
    if (!FPackageName::IsValidObjectPath(Entry.ObjectPath)) return false;
    Entry.Texture = LoadObject<UTexture2D>(nullptr, *Entry.ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
    if (bVerify) return Entry.Texture && Entry.Texture->SRGB && Entry.Texture->LODGroup == TEXTUREGROUP_UI;
    return Entry.Texture || IFileManager::Get().FileExists(*Entry.Filename);
}

bool SaveAsset(UObject& Asset)
{
    UPackage* Package = Asset.GetOutermost();
    const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    return UPackage::SavePackage(Package, &Asset, *Filename, Args);
}

bool PrepareWidgets(TArray<UWidgetBlueprint*>& Changed, bool bVerify)
{
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(RecipeWidgets); ++Index)
    {
        auto* Blueprint = LoadObject<UWidgetBlueprint>(nullptr, RecipeWidgets[Index]);
        auto* Tree = Blueprint ? Blueprint->WidgetTree.Get() : nullptr;
        if (!Tree) return false;
        bool bChanged = !Tree->FindWidget(TEXT("IMG_RecipeResult"));
        if (bChanged && (bVerify || !UICCraftingStationWidget::AddResultIcon(*Tree,
            Index == 0 ? TEXT("TXT_Label") : TEXT("TXT_RecipeName")))) return false;
        for (const FName Name : {FName(TEXT("RecipeResultHeading")), FName(TEXT("RecipeResultIconFrame")), FName(TEXT("IMG_RecipeResult"))})
        {
            if (!Tree->FindWidget(Name)) return false;
            if (Blueprint->WidgetVariableNameToGuidMap.Contains(Name)) continue;
            if (bVerify) return false;
            Blueprint->WidgetVariableNameToGuidMap.Add(Name, FGuid::NewGuid());
            bChanged = true;
        }
        if (!bChanged) continue;
        FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
        FKismetEditorUtilities::CompileBlueprint(Blueprint);
        if (Blueprint->Status == BS_Error || !Blueprint->GeneratedClass) return false;
        Changed.Add(Blueprint);
    }
    return true;
}
}

UICProductionIconsCommandlet::UICProductionIconsCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

int32 UICProductionIconsCommandlet::Main(const FString& Params)
{
    FString SourceDir;
    if (!FParse::Value(*Params, TEXT("SourceDir="), SourceDir))
    {
        UE_LOG(LogTemp, Error, TEXT("Set -SourceDir to a directory of PNGs named by item ID."));
        return 1;
    }
    const bool bVerify = FParse::Param(*Params, TEXT("Verify"));
    const auto Fail = [](const FString& Message)
    {
        UE_LOG(LogTemp, Error, TEXT("Production icons: %s"), *Message);
        return 1;
    };
    auto* Table = LoadObject<UDataTable>(nullptr, ItemTablePath);
    if (!Table || Table->GetRowStruct() != FICItemRow::StaticStruct()) return Fail(TEXT("Item DataTable unavailable."));
    TMap<FString, FString> ItemIcons;
    FString ManifestPath;
    if (FParse::Value(*Params, TEXT("Manifest="), ManifestPath))
    {
        // The optional manifest maps item IDs to PNG stems so related dishes can share a single texture.
        if (!ReadIconManifest(ManifestPath, ItemIcons)) return Fail(TEXT("Cannot read item icon manifest."));
    }
    else
    {
        TArray<FString> Files;
        IFileManager::Get().FindFiles(Files, *(SourceDir / TEXT("*.png")), true, false);
        for (const FString& File : Files)
        {
            const FString ID = FPaths::GetBaseFilename(File);
            ItemIcons.Add(ID, ID);
        }
    }
    if (ItemIcons.IsEmpty()) return Fail(TEXT("No item icon bindings supplied."));
    ItemIcons.KeySort(TLess<FString>());

    TMap<FString, FString> CatalogIcons;
    UWidgetBlueprint* ConstructionWidget = nullptr;
    UICPlayerHouseWidget* ConstructionDefaults = nullptr;
    FString BuildCatalogPath;
    if (FParse::Value(*Params, TEXT("BuildCatalog="), BuildCatalogPath))
    {
        if (!ReadIconManifest(BuildCatalogPath, CatalogIcons)) return Fail(TEXT("Cannot read construction icon manifest."));
        ConstructionWidget = LoadObject<UWidgetBlueprint>(nullptr, ConstructionWidgetPath);
        if (ConstructionWidget && ConstructionWidget->GeneratedClass)
            ConstructionDefaults = Cast<UICPlayerHouseWidget>(ConstructionWidget->GeneratedClass->GetDefaultObject());
        if (!ConstructionDefaults) return Fail(TEXT("Construction catalog widget unavailable."));
    }

    const FString CsvPath = FPaths::ProjectDir() / TEXT("Data/Items/DT_IC_Item.csv");
    TArray<uint8> CsvBytes;
    if (!FFileHelper::LoadFileToArray(CsvBytes, *CsvPath)) return Fail(TEXT("Cannot read the item CSV."));
    FString Csv;
    FFileHelper::BufferToString(Csv, CsvBytes.GetData(), CsvBytes.Num());
    const bool bHasBom = CsvBytes.Num() >= 3 && CsvBytes[0] == 0xef && CsvBytes[1] == 0xbb && CsvBytes[2] == 0xbf;
    if (!Csv.StartsWith(TEXT("---,Icon,"))) return Fail(TEXT("Unexpected item CSV header."));
    const FString OriginalCsv = Csv;
    TArray<FIconImport> Imports;
    TMap<FString, int32> TextureIndices;
    for (const auto& Pair : ItemIcons)
    {
        const FString& ID = Pair.Key;
        FIconImport Entry;
        Entry.Row = Table->FindRow<FICItemRow>(FName(ID), TEXT("Production icon import"), false);
        if (!Entry.Row || Entry.Row->bDeprecated || Entry.Row->bTestOnly)
            return Fail(TEXT("Invalid active item: ") + ID);
        if (!PrepareTexture(Entry, SourceDir, Pair.Value, bVerify))
            return Fail(TEXT("Missing or invalid item texture for ") + ID);
        const FString Prefix = TEXT("\n") + ID + TEXT(",");
        const int32 RowStart = Csv.Find(Prefix, ESearchCase::CaseSensitive);
        const int32 Start = RowStart + Prefix.Len();
        const int32 End = Csv.Find(TEXT(","), ESearchCase::CaseSensitive, ESearchDir::FromStart, Start);
        if (RowStart == INDEX_NONE || End == INDEX_NONE) return Fail(TEXT("Missing CSV row: ") + ID);
        FString Current = Csv.Mid(Start, End - Start);
        if (Current == TEXT("None")) Current.Reset();
        FString Live = Entry.Row->Icon.ToSoftObjectPath().ToString();
        if (Live == TEXT("None")) Live.Reset();
        if (Current != Live && Current != Entry.ObjectPath && Live != Entry.ObjectPath)
            return Fail(TEXT("CSV and DataTable icons differ for ") + ID);
        if (bVerify && (Current != Entry.ObjectPath || Live != Entry.ObjectPath))
            return Fail(TEXT("Icon binding did not persist for ") + ID);
        Csv = Csv.Left(Start) + Entry.ObjectPath + Csv.Mid(End);
        TextureIndices.Add(Pair.Value, Imports.Add(MoveTemp(Entry)));
    }
    for (const auto& Pair : CatalogIcons)
    {
        if (!TextureIndices.Contains(Pair.Value))
        {
            // Fixed furnishings have a catalog slot without a bag item or a DataTable item row.
            FIconImport Entry;
            if (!Pair.Value.StartsWith(TEXT("HOUSE_")) || !PrepareTexture(Entry, SourceDir, Pair.Value, bVerify))
                return Fail(TEXT("Missing or invalid construction texture for ") + Pair.Key);
            TextureIndices.Add(Pair.Value, Imports.Add(MoveTemp(Entry)));
        }
        if (bVerify)
        {
            const auto* Icon = ConstructionDefaults->CatalogIcons.Find(FName(Pair.Key));
            const auto& Entry = Imports[TextureIndices.FindChecked(Pair.Value)];
            if (!Icon || Icon->ToSoftObjectPath().ToString() != Entry.ObjectPath)
                return Fail(TEXT("Construction widget icon did not persist for ") + Pair.Key);
        }
    }

    TArray<UWidgetBlueprint*> ChangedWidgets;
    if (!PrepareWidgets(ChangedWidgets, bVerify)) return Fail(TEXT("Could not prepare recipe widget icons."));
    if (!bVerify)
    {
        auto& AssetTools = FAssetToolsModule::GetModule().Get();
        TMap<FString, UTexture2D*> ImportedTextures;
        for (FIconImport& Entry : Imports)
        {
            if (Entry.Texture) continue;
            if (auto* Imported = ImportedTextures.FindRef(Entry.ObjectPath))
            {
                Entry.Texture = Imported;
                continue;
            }
            auto* Task = NewObject<UAssetImportTask>();
            Task->Filename = Entry.Filename;
            Task->DestinationPath = IconDirectory;
            Task->DestinationName = Entry.Name;
            Task->Factory = NewObject<UTextureFactory>(Task);
            Task->bAutomated = true;
            AssetTools.ImportAssetTasks({Task});
            for (UObject* Object : Task->GetObjects())
                if (auto* Texture = Cast<UTexture2D>(Object); Texture && Texture->GetPathName() == Entry.ObjectPath)
                    Entry.Texture = Texture;
            if (!Entry.Texture) return Fail(TEXT("Import failed: ") + Entry.Filename);
            Entry.Texture->LODGroup = TEXTUREGROUP_UI;
            Entry.Texture->CompressionSettings = TC_EditorIcon;
            Entry.Texture->MipGenSettings = TMGS_NoMipmaps;
            Entry.Texture->SRGB = true;
            Entry.Texture->PostEditChange();
            if (!SaveAsset(*Entry.Texture)) return Fail(TEXT("Could not save texture: ") + Entry.ObjectPath);
            ImportedTextures.Add(Entry.ObjectPath, Entry.Texture);
        }
        for (auto* Widget : ChangedWidgets)
            if (!SaveAsset(*Widget)) return Fail(TEXT("Could not save widget: ") + Widget->GetPathName());
        if (ConstructionDefaults)
        {
            bool bChangedCatalog = false;
            for (const auto& Pair : CatalogIcons)
            {
                const FName Key(Pair.Key);
                const auto& Entry = Imports[TextureIndices.FindChecked(Pair.Value)];
                const auto* Current = ConstructionDefaults->CatalogIcons.Find(Key);
                if (Current && Current->ToSoftObjectPath().ToString() == Entry.ObjectPath) continue;
                ConstructionDefaults->CatalogIcons.Add(Key, Entry.Texture);
                bChangedCatalog = true;
            }
            if (bChangedCatalog && !SaveAsset(*ConstructionWidget))
                return Fail(TEXT("Could not save the construction catalog widget."));
        }
        bool bChangedTable = false;
        for (const FIconImport& Entry : Imports)
        {
            if (!Entry.Row || Entry.Row->Icon.ToSoftObjectPath().ToString() == Entry.ObjectPath) continue;
            Entry.Row->Icon = Entry.Texture;
            bChangedTable = true;
        }
        if (bChangedTable)
        {
            Table->HandleDataTableChanged();
            if (!SaveAsset(*Table)) return Fail(TEXT("Could not save item DataTable."));
        }
        if (Csv != OriginalCsv)
        {
            const FString StagedCsv = CsvPath + TEXT(".icon-update.tmp");
            const auto Encoding = bHasBom ? FFileHelper::EEncodingOptions::ForceUTF8 : FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
            if (!FFileHelper::SaveStringToFile(Csv, *StagedCsv, Encoding) || !IFileManager::Get().Move(*CsvPath, *StagedCsv))
                return Fail(TEXT("Could not publish the item CSV."));
        }
    }
    UE_LOG(LogTemp, Display, TEXT("IC_PRODUCTION_ICONS %s %d widgets=%d"),
        bVerify ? TEXT("verified") : TEXT("applied"), ItemIcons.Num(), UE_ARRAY_COUNT(RecipeWidgets));
    if (ConstructionDefaults)
        UE_LOG(LogTemp, Display, TEXT("IC_CONSTRUCTION_ICONS %s %d"), bVerify ? TEXT("verified") : TEXT("applied"), CatalogIcons.Num());
    return 0;
}
