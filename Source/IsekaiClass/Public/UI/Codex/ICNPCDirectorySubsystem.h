// NPC 목록과 세부 정보를 화면에서 조회할 수 있게 정리합니다.
// 등록된 주민 정의와 플레이 중 알게 된 정보를 함께 제공하는 경로입니다.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICNPCDirectorySubsystem.generated.h"

class UTexture2D;
class UICCodexSubsystem;
class UICDefinitionSubsystem;

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICNPCDirectoryRegion
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FName ID;
    UPROPERTY(BlueprintReadOnly) FText Name;
    UPROPERTY(BlueprintReadOnly) int32 NPCCount = 0;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICNPCDirectoryGift
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) bool bDiscovered = false;
    UPROPERTY(BlueprintReadOnly) FText Name;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<UTexture2D> Icon = nullptr;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICNPCDirectoryEntry
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) bool bExists = false;
    UPROPERTY(BlueprintReadOnly) bool bDiscovered = false;
    UPROPERTY(BlueprintReadOnly) FText Name;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<UTexture2D> Portrait = nullptr;
    UPROPERTY(BlueprintReadOnly) FText Job;
    UPROPERTY(BlueprintReadOnly) int32 Affinity = 0;
    UPROPERTY(BlueprintReadOnly) int32 MaximumAffinity = 500;
    UPROPERTY(BlueprintReadOnly) FText SkillName;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<UTexture2D> SkillIcon = nullptr;
    UPROPERTY(BlueprintReadOnly) EICWeaponFamily SkillFamily = EICWeaponFamily::None;
    UPROPERTY(BlueprintReadOnly) bool bSkillLearned = false;
    UPROPERTY(BlueprintReadOnly) bool bSkillEquipped = false;
    UPROPERTY(BlueprintReadOnly) bool bCanTransfer = false;
    UPROPERTY(BlueprintReadOnly) TArray<FICNPCDirectoryGift> Gifts;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICNPCDirectorySkillSlot
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) EICWeaponFamily Family = EICWeaponFamily::None;
    UPROPERTY(BlueprintReadOnly) bool bMatchesTransfer = false;
    UPROPERTY(BlueprintReadOnly) FText CurrentSkill;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<UTexture2D> CurrentIcon = nullptr;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FICNPCDirectoryChanged);

/** Data and navigation for the separate NPC tab; it does not create or place UI. */
UCLASS()
class ISEKAICLASS_API UICNPCDirectorySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintAssignable, Category="NPC Directory") FICNPCDirectoryChanged OnChanged;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Call whenever the directory opens, including after dialogue or a save load. */
    UFUNCTION(BlueprintCallable, Category="NPC Directory") void Activate();
    UFUNCTION(BlueprintPure, Category="NPC Directory") TArray<FICNPCDirectoryRegion> GetRegions() const;
    UFUNCTION(BlueprintPure, Category="NPC Directory") FName GetRegion() const { return Region; }
    UFUNCTION(BlueprintPure, Category="NPC Directory") int32 GetSelectedIndex() const { return SelectedIndex; }
    UFUNCTION(BlueprintPure, Category="NPC Directory") int32 GetNPCCount() const;
    UFUNCTION(BlueprintCallable, Category="NPC Directory") bool SelectRegion(FName RegionID);
    UFUNCTION(BlueprintCallable, Category="NPC Directory") bool MoveRegion(int32 Direction);
    UFUNCTION(BlueprintCallable, Category="NPC Directory") bool SelectNPC(int32 Index);
    UFUNCTION(BlueprintCallable, Category="NPC Directory") bool MoveNPC(int32 Direction);
    UFUNCTION(BlueprintPure, Category="NPC Directory") FICNPCDirectoryEntry GetEntry(int32 Index) const;
    UFUNCTION(BlueprintPure, Category="NPC Directory") FICNPCDirectoryEntry GetSelectedEntry() const;

    UFUNCTION(BlueprintPure, Category="NPC Directory") bool IsTransferOpen() const { return bTransferOpen; }
    UFUNCTION(BlueprintPure, Category="NPC Directory") TArray<FICNPCDirectorySkillSlot> GetSkillSlots() const;
    UFUNCTION(BlueprintCallable, Category="NPC Directory") bool BeginTransfer();
    UFUNCTION(BlueprintCallable, Category="NPC Directory") bool ConfirmTransfer(FText& Error);
    UFUNCTION(BlueprintCallable, Category="NPC Directory") void CancelTransfer();

private:
    UPROPERTY(Transient) FName Region = TEXT("R01");
    UPROPERTY(Transient) int32 SelectedIndex = 0;
    UPROPERTY(Transient) bool bTransferOpen = false;
    UPROPERTY(Transient) FName PendingNPC;
    UPROPERTY(Transient) FName PendingSkill;

    UICCodexSubsystem* Codex() const;
    UICDefinitionSubsystem* Definitions() const;
    TArray<FName> NPCsInRegion(FName RegionID) const;
    FName SelectedNPC() const;
    UFUNCTION() void HandleStateChanged();
    UFUNCTION() void HandleCharacterChanged(FName CharacterID);
};
