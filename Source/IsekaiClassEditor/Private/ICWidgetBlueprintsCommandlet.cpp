// UI 화면의 위젯 블루프린트 에셋을 준비하거나 검사합니다.
// 게임 코드를 불러 화면을 사용하는 방식과 에디터에서 위젯 배치를 고치는 작업을 연결하는 도구입니다.

#include "ICWidgetBlueprintsCommandlet.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/PanelWidget.h"
#include "Debug/ICBlueprintMaintenanceLibrary.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "IAssetTools.h"
#include "Internationalization/Regex.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "UI/Gameplay/ICHungerBubble.h"
#include "UObject/SavePackage.h"
#include "UObject/UnrealType.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"

namespace
{
const TCHAR* WidgetDirectory = TEXT("/Game/IsekaiClass/UI/Widget");

struct FWidgetTemplate
{
    const TCHAR* Name;
    const TCHAR* Layout;
    const TCHAR* RequiredWidget;
    const TCHAR* Source = nullptr;
    UClass* Parent = nullptr;
};

FString WidgetPackage(const TCHAR* Name)
{
    return FString::Printf(TEXT("%s/%s"), WidgetDirectory, Name);
}

UWidgetBlueprint* LoadWidget(const TCHAR* Name)
{
    const FString Package = WidgetPackage(Name);
    if (!FPackageName::DoesPackageExist(Package)) return nullptr;
    return LoadObject<UWidgetBlueprint>(nullptr, *(Package + TEXT(".") + Name));
}

bool CompileAndSave(UWidgetBlueprint& Blueprint)
{
    FKismetEditorUtilities::CompileBlueprint(&Blueprint);
    if (Blueprint.Status == BS_Error || !Blueprint.GeneratedClass) return false;
    UPackage* Package = Blueprint.GetOutermost();
    const FString Filename = FPackageName::LongPackageNameToFilename(
        Package->GetName(), FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    return UPackage::SavePackage(Package, &Blueprint, *Filename, Args);
}

bool EnsureTemplate(const FWidgetTemplate& Spec, bool bApply)
{
    UWidgetBlueprint* Blueprint = LoadWidget(Spec.Name);
    if (!Blueprint)
    {
        if (!bApply) return false;
        IAssetTools& Assets = FAssetToolsModule::GetModule().Get();
        if (Spec.Source)
        {
            UWidgetBlueprint* Source = LoadWidget(Spec.Source);
            if (!Source) return false;
            Blueprint = Cast<UWidgetBlueprint>(Assets.DuplicateAsset(Spec.Name, WidgetDirectory, Source));
        }
        else
        {
            auto* Factory = NewObject<UWidgetBlueprintFactory>();
            Factory->ParentClass = Spec.Parent ? Spec.Parent : UUserWidget::StaticClass();
            Blueprint = Cast<UWidgetBlueprint>(Assets.CreateAsset(
                Spec.Name, WidgetDirectory, UWidgetBlueprint::StaticClass(), Factory));
        }
        if (!Blueprint || !UICBlueprintMaintenanceLibrary::BuildFrontendWidget(Blueprint, Spec.Layout) ||
            !Blueprint->WidgetTree->FindWidget(Spec.RequiredWidget) || !CompileAndSave(*Blueprint))
        {
            return false;
        }
    }
    return Blueprint->GeneratedClass && Blueprint->WidgetTree && Blueprint->WidgetTree->FindWidget(Spec.RequiredWidget);
}

bool EnsureInventorySlots(bool bApply)
{
    auto* Inventory = LoadWidget(TEXT("WBP_IC_InventoryMenu"));
    auto* Template = LoadWidget(TEXT("WBP_IC_InventoryBagSlot"));
    if (!Inventory || !Inventory->WidgetTree || !Template || !Template->GeneratedClass) return false;

    // Keep the original slots, anchors, padding, and variable names in the inventory designer.
    TArray<UWidget*> OldCells;
    for (int32 Index = 0; Index < 10; ++Index)
    {
        const FName Name(*FString::Printf(TEXT("VisibleSlot%d"), Index));
        UWidget* Cell = Inventory->WidgetTree->FindWidget(Name);
        if (!Cell || !Cell->GetParent()) return false;
        if (!Cell->IsA(Template->GeneratedClass)) OldCells.Add(Cell);
    }
    if (OldCells.IsEmpty()) return true;
    if (!bApply) return false;
    for (UWidget* Cell : OldCells)
    {
        const FName Name = Cell->GetFName();
        UPanelWidget* Parent = Cell->GetParent();
        if (!Cell->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional)) return false;
        auto* Replacement = Inventory->WidgetTree->ConstructWidget<UUserWidget>(Template->GeneratedClass.Get(), Name);
        Replacement->SetVisibility(Cell->GetVisibility());
        Replacement->SetRenderTransform(Cell->GetRenderTransform());
        Replacement->SetRenderTransformPivot(Cell->GetRenderTransformPivot());
        Replacement->SetRenderOpacity(Cell->GetRenderOpacity());
        if (!Parent->ReplaceChild(Cell, Replacement)) return false;
        Cell->Slot = nullptr;
    }
    return UICBlueprintMaintenanceLibrary::BuildFrontendWidget(Inventory, TEXT("ExistingWidgetTree")) &&
        CompileAndSave(*Inventory);
}

bool EnsureReticle(bool bApply)
{
    auto* HUD = LoadWidget(TEXT("WBP_GameHUD"));
    if (!HUD || !HUD->WidgetTree) return false;
    if (HUD->WidgetTree->FindWidget(TEXT("HUD_AimReticle"))) return true;
    if (!bApply) return false;
    auto* Reticle = LoadWidget(TEXT("WBP_IC_Crosshair"));
    auto* Canvas = Cast<UCanvasPanel>(HUD->WidgetTree->RootWidget);
    if (!Canvas || !Reticle || !Reticle->GeneratedClass) return false;
    auto* Widget = HUD->WidgetTree->ConstructWidget<UUserWidget>(Reticle->GeneratedClass.Get(), TEXT("HUD_AimReticle"));
    Widget->SetVisibility(ESlateVisibility::Collapsed);
    auto* Slot = Canvas->AddChildToCanvas(Widget);
    Slot->SetAnchors(FAnchors(.5f));
    Slot->SetAlignment(FVector2D(.5f, .5f));
    Slot->SetSize(FVector2D(64.f, 64.f));
    return UICBlueprintMaintenanceLibrary::BuildFrontendWidget(HUD, TEXT("ExistingWidgetTree")) && CompileAndSave(*HUD);
}

bool ReportWidgets()
{
    auto& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
    Registry.ScanPathsSynchronous({TEXT("/Game/IsekaiClass/UI/Widget"), TEXT("/Game/IsekaiClass/Life")});
    FARFilter Filter;
    Filter.PackagePaths = {FName(WidgetDirectory), TEXT("/Game/IsekaiClass/Life")};
    Filter.ClassPaths.Add(UWidgetBlueprint::StaticClass()->GetClassPathName());
    Filter.bRecursivePaths = true;
    TArray<FAssetData> Assets;
    Registry.GetAssets(Filter, Assets);
    Assets.Sort([](const FAssetData& A, const FAssetData& B) { return A.PackageName.LexicalLess(B.PackageName); });

    FString Report = TEXT("Widget Blueprint package\tParent\tDesigner widgets\n");
    int32 Invalid = 0;
    for (const FAssetData& Asset : Assets)
    {
        const auto* Blueprint = Cast<UWidgetBlueprint>(Asset.GetAsset());
        const UWidgetTree* Tree = Blueprint ? Blueprint->WidgetTree.Get() : nullptr;
        int32 WidgetCount = 0;
        if (Tree) Tree->ForEachWidget([&WidgetCount](UWidget*) { ++WidgetCount; });
        if (!Blueprint || !Blueprint->GeneratedClass || !Tree || !Tree->RootWidget || Blueprint->Status == BS_Error)
        {
            ++Invalid;
            UE_LOG(LogTemp, Error, TEXT("Missing or invalid widget tree: %s"), *Asset.PackageName.ToString());
        }
        Report += FString::Printf(TEXT("%s\t%s\t%d\n"), *Asset.PackageName.ToString(),
            Blueprint ? *GetNameSafe(Blueprint->ParentClass) : TEXT("-"), WidgetCount);
    }
    const FString Path = FPaths::ProjectLogDir() / TEXT("ICWidgetBlueprints.tsv");
    UE_LOG(LogTemp, Display, TEXT("Inspected %d Widget Blueprints (%d invalid). Report: %s"), Assets.Num(), Invalid, *Path);
    return !Assets.IsEmpty() && FFileHelper::SaveStringToFile(Report, *Path) && Invalid == 0;
}

using FJsonEntries = TArray<TSharedPtr<FJsonValue>>;

FJsonEntries NameList(const TArray<FName>& Names)
{
    FJsonEntries Result;
    for (const FName Name : Names) Result.Add(MakeShared<FJsonValueString>(Name.ToString()));
    return Result;
}

TMap<FName, FJsonEntries> FindSourceReferences(const TArray<FAssetData>& Assets)
{
    TMap<FName, FJsonEntries> References;
    TMap<FName, FName> Tokens;
    for (const FAssetData& Asset : Assets)
    {
        Tokens.Add(Asset.AssetName, Asset.AssetName);
        Tokens.Add(FName(Asset.AssetName.ToString() + TEXT("_C")), Asset.AssetName);
    }

    // Index identifier tokens once across the source folders. This matches whole asset names
    // and generated class names without scanning each source file once per widget.
    static const FRegexPattern Identifier(TEXT("[A-Za-z0-9_]+"));
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
    TArray<FString> Paths;
    for (const TCHAR* Folder : {TEXT("Source"), TEXT("Config"), TEXT("Tools")})
        IFileManager::Get().FindFilesRecursive(Paths, *(Root / Folder), TEXT("*"), true, false, false);
    Paths.Sort();
    for (FString& Path : Paths)
    {
        FPaths::NormalizeFilename(Path);
        const FString Extension = FPaths::GetExtension(Path);
        if (Extension != TEXT("cpp") && Extension != TEXT("h") && Extension != TEXT("ini") &&
            Extension != TEXT("py") && Extension != TEXT("ps1") && Extension != TEXT("js") && Extension != TEXT("cjs")) continue;
        if (Path.EndsWith(TEXT("/Tools/UI/audit_widget_usage.py"))) continue;
        FString Text;
        if (!FFileHelper::LoadFileToString(Text, *Path)) continue;
        FString Relative = Path;
        FPaths::MakePathRelativeTo(Relative, *Root);
        TArray<FString> Lines;
        Text.ParseIntoArrayLines(Lines, false);
        for (int32 Index = 0; Index < Lines.Num(); ++Index)
        {
            const FString& Line = Lines[Index];
            FRegexMatcher Match(Identifier, Line);
            TSet<FName> SeenOnLine;
            while (Match.FindNext())
            {
                const FString Candidate = Match.GetCaptureGroup(0);
                const FName* AssetName = Tokens.Find(FName(*Candidate, FNAME_Find));
                if (!AssetName || SeenOnLine.Contains(*AssetName)) continue;
                SeenOnLine.Add(*AssetName);
                auto Reference = MakeShared<FJsonObject>();
                Reference->SetStringField(TEXT("file"), Relative);
                Reference->SetNumberField(TEXT("line"), Index + 1);
                Reference->SetStringField(TEXT("text"), Line.TrimStartAndEnd());
                References.FindOrAdd(*AssetName).Add(MakeShared<FJsonValueObject>(Reference));
            }
        }
    }
    return References;
}

FString ClassDefault(const UBlueprint& Blueprint, const TCHAR* Name)
{
    auto* Defaults = Blueprint.GeneratedClass ? Blueprint.GeneratedClass->GetDefaultObject() : nullptr;
    const auto* Property = Defaults ? FindFProperty<FProperty>(Defaults->GetClass(), Name) : nullptr;
    FString Value;
    if (Property) Property->ExportText_InContainer(0, Value, Defaults, nullptr, Defaults, PPF_None);
    return Value;
}

bool ReportReferences()
{
    auto& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
    Registry.ScanPathsSynchronous({TEXT("/Game")});
    FARFilter Filter;
    Filter.PackagePaths.Add(TEXT("/Game"));
    Filter.ClassPaths.Add(UWidgetBlueprint::StaticClass()->GetClassPathName());
    Filter.bRecursivePaths = true;
    Filter.bRecursiveClasses = true;
    TArray<FAssetData> Assets;
    Registry.GetAssets(Filter, Assets);
    Assets.Sort([](const FAssetData& A, const FAssetData& B) { return A.PackageName.LexicalLess(B.PackageName); });
    const auto SourceReferences = FindSourceReferences(Assets);
    const FAssetRegistryDependencyOptions DependencyOptions;
    FJsonEntries Widgets;
    for (const FAssetData& Asset : Assets)
    {
        auto Entry = MakeShared<FJsonObject>();
        const FString Package = Asset.PackageName.ToString();
        Entry->SetStringField(TEXT("asset"), Package);
        Entry->SetStringField(TEXT("name"), Asset.AssetName.ToString());
        TArray<FName> Referencers;
        TArray<FName> Dependencies;
        Registry.K2_GetReferencers(Asset.PackageName, DependencyOptions, Referencers);
        Registry.K2_GetDependencies(Asset.PackageName, DependencyOptions, Dependencies);
        Referencers.Remove(Asset.PackageName);
        Referencers.Sort(FNameLexicalLess());
        Dependencies.Sort(FNameLexicalLess());
        Entry->SetArrayField(TEXT("referencers"), NameList(Referencers));
        Entry->SetArrayField(TEXT("dependencies"), NameList(Dependencies));
        Entry->SetArrayField(TEXT("source_references"), SourceReferences.FindRef(Asset.AssetName));
        if (Package.StartsWith(WidgetDirectory))
        {
            if (auto* Blueprint = Cast<UWidgetBlueprint>(Asset.GetAsset()); Blueprint && Blueprint->WidgetTree)
            {
                Entry->SetStringField(TEXT("parent"), GetPathNameSafe(Blueprint->ParentClass));
                Entry->SetArrayField(TEXT("widget_names"), NameList(UICBlueprintMaintenanceLibrary::GetFrontendWidgetNames(Blueprint)));
                if (Asset.AssetName == TEXT("WBP_IC_NPCDialogue"))
                    Entry->SetStringField(TEXT("entry_widget_class"), ClassDefault(*Blueprint, TEXT("EntryWidgetClass")));
            }
        }
        Widgets.Add(MakeShared<FJsonValueObject>(Entry));
    }

    const auto* Controller = LoadObject<UBlueprint>(nullptr,
        TEXT("/Game/IsekaiClass/Core/GameFramework/BP_ICPlayerController.BP_ICPlayerController"));
    if (!Controller) return false;
    auto Defaults = MakeShared<FJsonObject>();
    const TPair<const TCHAR*, const TCHAR*> ControllerFields[] = {
        {TEXT("main_menu_widget_class"), TEXT("MainMenuWidgetClass")},
        {TEXT("gameplay_widget_class"), TEXT("GameplayWidgetClass")},
        {TEXT("character_create_widget_class"), TEXT("CharacterCreateWidgetClass")},
        {TEXT("save_load_widget_class"), TEXT("SaveLoadWidgetClass")},
        {TEXT("quest_tracker_widget_class"), TEXT("QuestTrackerWidgetClass")},
        {TEXT("dialogue_widget_class"), TEXT("DialogueWidgetClass")},
    };
    for (const auto& Field : ControllerFields) Defaults->SetStringField(Field.Key, ClassDefault(*Controller, Field.Value));
    auto Report = MakeShared<FJsonObject>();
    Report->SetArrayField(TEXT("widgets"), MoveTemp(Widgets));
    Report->SetObjectField(TEXT("controller_defaults"), Defaults);
    FString Json;
    FJsonSerializer::Serialize(Report, TJsonWriterFactory<>::Create(&Json));
    const FString Directory = FPaths::ProjectSavedDir() / TEXT("WidgetUsageAudit");
    IFileManager::Get().MakeDirectory(*Directory, true);
    UE_LOG(LogTemp, Display, TEXT("Indexed %d Widget Blueprints for the reference report."), Assets.Num());
    return !Assets.IsEmpty() && FFileHelper::SaveStringToFile(Json, *(Directory / TEXT("References.json")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
}

UICWidgetBlueprintsCommandlet::UICWidgetBlueprintsCommandlet()
{
    IsEditor = true;
    IsClient = false;
    IsServer = false;
    LogToConsole = true;
}

// 에디터 명령으로 위젯 블루프린트 자산의 준비나 검증을 실행합니다.
// WBP는 UMG 위젯의 배치를 에디터에서 편집하고 저장하는 형식입니다.
int32 UICWidgetBlueprintsCommandlet::Main(const FString& Params)
{
    const bool bApply = FParse::Param(*Params, TEXT("Apply"));
    if (FParse::Param(*Params, TEXT("CheckTooltips")))
    {
        TArray<FString> Files;
        IFileManager::Get().FindFiles(Files, *(FPackageName::LongPackageNameToFilename(WidgetDirectory) / TEXT("WBP_*.uasset")), true, false);
        int32 Count = 0;
        for (const FString& File : Files)
        {
            auto* Blueprint = LoadWidget(*FPaths::GetBaseFilename(File));
            if (!Blueprint || !Blueprint->WidgetTree) return 1;
            const int32 Before = Count;
            Blueprint->WidgetTree->ForEachWidget([&](UWidget* Widget)
            {
                if (Widget->GetToolTipText().IsEmpty() && !Widget->GetToolTip()) return;
                ++Count;
                UE_LOG(LogTemp, Display, TEXT("Tooltip on %s"), *Widget->GetPathName());
                if (bApply)
                {
                    Widget->SetToolTipText(FText::GetEmpty());
                    Widget->SetToolTip(nullptr);
                }
            });
            if (bApply && Count != Before && !CompileAndSave(*Blueprint)) return 1;
        }
        UE_LOG(LogTemp, Display, TEXT("Checked %d widget blueprints, found %d tooltips"), Files.Num(), Count);
        return Files.IsEmpty() || (!bApply && Count > 0) ? 1 : 0;
    }
    const FWidgetTemplate Templates[] = {
        {TEXT("WBP_IC_HungerBubble"), TEXT("HungerBubble"), TEXT("IMG_HungerBubble"), nullptr, UICHungerBubble::StaticClass()},
        {TEXT("WBP_IC_ShopItemRow"), TEXT("ShopItemRow"), TEXT("TXT_Price"), TEXT("WBP_IC_LifeChoice")},
        {TEXT("WBP_IC_DialogueEntryService"), TEXT("DialogueEntryService"), TEXT("EntryLabelScale"), TEXT("WBP_IC_DialogueEntry")},
        {TEXT("WBP_IC_InventoryBagSlot"), TEXT("InventoryBagSlot"), TEXT("BagNamePanel"), TEXT("WBP_IC_InventorySlot")},
        {TEXT("WBP_IC_NPCFavoriteGift"), TEXT("NPCFavoriteGift"), TEXT("GiftCard")},
        {TEXT("WBP_IC_NPCDirectoryRegion"), TEXT("NPCDirectoryRegion"), TEXT("TXT_Label")},
        {TEXT("WBP_IC_NPCNoFavorites"), TEXT("NPCNoFavorites"), TEXT("TXT_Label")},
        {TEXT("WBP_IC_CraftingRegionOption"), TEXT("CraftingRegionOption"), TEXT("TXT_Label")},
        {TEXT("WBP_IC_PetOption"), TEXT("PetOption"), TEXT("TXT_Label")},
        {TEXT("WBP_IC_RanchOption"), TEXT("RanchOption"), TEXT("TXT_Label")},
    };
    bool bValid = true;
    for (const FWidgetTemplate& Spec : Templates)
    {
        if (EnsureTemplate(Spec, bApply)) continue;
        UE_LOG(LogTemp, Error, TEXT("Missing or invalid template: %s"), Spec.Name);
        bValid = false;
    }
    if (!EnsureInventorySlots(bApply))
    {
        UE_LOG(LogTemp, Error, TEXT("Inventory visible slots do not use WBP_IC_InventoryBagSlot."));
        bValid = false;
    }
    if (!EnsureReticle(bApply))
    {
        UE_LOG(LogTemp, Error, TEXT("HUD_AimReticle is missing from WBP_GameHUD."));
        bValid = false;
    }
    const bool bReportValid = ReportWidgets();
    const bool bReferencesValid = !FParse::Param(*Params, TEXT("References")) || ReportReferences();
    return bValid && bReportValid && bReferencesValid ? 0 : 1;
}
