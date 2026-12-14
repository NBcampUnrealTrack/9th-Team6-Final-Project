// 검증된 무기 목록과 연결 데이터를 Unreal 데이터 표에 반영합니다.
// 수정 전 CSV·수정 후 CSV와 현재 에셋을 비교해 지정된 필드만 바꾸고 검증 모드로 다시 확인할 수 있습니다.

#include "ICWeaponRosterCommandlet.h"

#include "Engine/DataTable.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "UObject/SavePackage.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace
{
constexpr const TCHAR* EquipmentTable = TEXT("Equipment/DT_IC_Equipment");
const TCHAR* Tables[] = {
    EquipmentTable,
    TEXT("Items/DT_IC_Item"),
    TEXT("Recipes/DT_IC_Recipe"),
    TEXT("Life/DT_IC_Production"),
    TEXT("Life/DT_IC_LifeAchievement"),
    TEXT("Registry/DT_IC_IDRegistry"),
    TEXT("Settings/DT_IC_NewGame"),
    TEXT("Settings/DT_IC_CreationOptions"),
    TEXT("Settings/DT_IC_CreationResults"),
    TEXT("Character/DT_IC_RecruitCombat"),
};

struct FFieldEdit
{
    const FProperty* Property;
    uint8* Current;
    const uint8* Staged;
};

struct FTableEdit
{
    UDataTable* Current = nullptr;
    TStrongObjectPtr<UDataTable> Staged;
    TArray<FFieldEdit> Fields;
};

TStrongObjectPtr<UDataTable> ReadCSV(const FString& Filename, const UDataTable& Template)
{
    FString Text;
    if (!FFileHelper::LoadFileToString(Text, *Filename)) return {};
    TStrongObjectPtr<UDataTable> Result(NewObject<UDataTable>());
    Result->RowStruct = Template.RowStruct;
    // Both snapshots omit editor-only fields such as HUDIcon. Their defaults
    // compare equal, so the live fields are left intact by the field-level diff.
    Result->bIgnoreMissingFields = true;
    const TArray<FString> Problems = Result->CreateTableFromCSVString(Text);
    for (const FString& Problem : Problems)
        UE_LOG(LogTemp, Error, TEXT("%s: %s"), *Filename, *Problem);
    if (!Problems.IsEmpty()) return {};
    return Result;
}
}

UICWeaponRosterCommandlet::UICWeaponRosterCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

// 명령줄에서 받은 작업 폴더 안의 변경 전·후 CSV를 비교하는 진입점입니다.
// DataTable 전체를 덮지 않고 실제로 달라진 필드만 현재 에셋에 맞는지 점검한 뒤 반영합니다.
int32 UICWeaponRosterCommandlet::Main(const FString& Params)
{
    FString Work;
    if (!FParse::Value(*Params, TEXT("Work="), Work))
    {
        UE_LOG(LogTemp, Error, TEXT("Provide the weapon roster work directory via -Work."));
        return 1;
    }
    const bool bVerify = FParse::Param(*Params, TEXT("Verify"));
    const bool bEquipmentOnly = FParse::Param(*Params, TEXT("EquipmentOnly"));
    TArray<FTableEdit> Edits;
    int32 ChangedFields = 0;
    for (const TCHAR* Relative : Tables)
    {
        if (bEquipmentOnly && FCString::Strcmp(Relative, EquipmentTable) != 0) continue;
        const FString Asset = TEXT("/Game/IsekaiClass/Data/DataTable/") + FString(Relative);
        auto* Current = LoadObject<UDataTable>(nullptr, *(Asset + TEXT(".") + FPaths::GetCleanFilename(Asset)));
        if (!Current || !Current->GetRowStruct()) return 1;
        const FString CSV = FString(Relative) + TEXT(".csv");
        auto Before = ReadCSV(Work / TEXT("Before/Data") / CSV, *Current);
        auto Staged = ReadCSV(Work / TEXT("Staged") / CSV, *Current);
        if (!Before.IsValid() || !Staged.IsValid() || Before->GetRowMap().Num() != Staged->GetRowMap().Num())
        {
            UE_LOG(LogTemp, Error, TEXT("Could not compare the source and staged table %s."), Relative);
            return 1;
        }
        auto& Edit = Edits.AddDefaulted_GetRef();
        Edit.Current = Current;
        Edit.Staged = MoveTemp(Staged);
        for (const auto& Row : Edit.Staged->GetRowMap())
        {
            const uint8* Old = Before->FindRowUnchecked(Row.Key);
            uint8* Live = Current->FindRowUnchecked(Row.Key);
            if (!Old || !Live)
            {
                UE_LOG(LogTemp, Error, TEXT("Unexpected added or missing row %s in %s."), *Row.Key.ToString(), Relative);
                return 1;
            }
            for (TFieldIterator<FProperty> Field(Current->GetRowStruct()); Field; ++Field)
            {
                if (Field->Identical_InContainer(Old, Row.Value)) continue;
                ++ChangedFields;
                if (Field->Identical_InContainer(Live, Row.Value)) continue;
                if (bVerify || !Field->Identical_InContainer(Live, Old))
                {
                    UE_LOG(LogTemp, Error, TEXT("Unmatched live value %s.%s in %s."), *Row.Key.ToString(), *Field->GetName(), Relative);
                    return 1;
                }
                Edit.Fields.Add({*Field, Live, Row.Value});
            }
        }
    }
    // All incoming rows and changed fields are checked before any asset is saved.
    for (const auto& Edit : Edits)
    {
        if (Edit.Fields.IsEmpty()) continue;
        for (const auto& Field : Edit.Fields)
            Field.Property->CopyCompleteValue_InContainer(Field.Current, Field.Staged);
        Edit.Current->HandleDataTableChanged();
        UPackage* Package = Edit.Current->GetOutermost();
        const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        if (!UPackage::SavePackage(Package, Edit.Current, *File, Args))
        {
            UE_LOG(LogTemp, Error, TEXT("Could not save %s."), *File);
            return 1;
        }
    }
    UE_LOG(LogTemp, Display, TEXT("IC_WEAPON_ROSTER %s %d tables %d fields"), bVerify ? TEXT("verified") : TEXT("applied"), Edits.Num(), ChangedFields);
    return 0;
}
