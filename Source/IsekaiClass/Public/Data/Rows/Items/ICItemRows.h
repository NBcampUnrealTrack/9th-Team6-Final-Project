// 아이템, 장비, 강화와 옵션을 게임에서 읽는 데이터 형식입니다.
// 아이콘·모델·착용 조건·수치와 같은 입력값을 게임 실행 코드에 전달합니다.

#pragma once
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "Inventory/Types/ICInventoryTypes.h"
#include "ICItemRows.generated.h"

class UTexture2D;
class AICWeaponActor;

UENUM(BlueprintType)
enum class EICItemTarget : uint8 { None , PlayerOnly , LivingParty , DownedCompanion , NonCompanionRecruit  };
UENUM(BlueprintType)
enum class EICItemEffect : uint8 { None , Recovery , GrowthElixir UMETA(Hidden), Revival , Dispel , Expansion , GrowthBook };
UENUM(BlueprintType)
enum class EICCodexProductCategory : uint8 { Automatic, Gathering, Farming, Fishing, Mining, Ranching };


USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICItemRow : public FPlayerItemDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gem") EICStat SocketStat = EICStat::None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gem") float SocketAmount = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UTexture2D> Icon;
    /** Optional icon for the gameplay quick slot. Missing or unavailable uses Icon. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") TSoftObjectPtr<UTexture2D> HUDIcon;
    /** Automatic reads resource/crop/fish/production DT yields. Explicit categories cover future items. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Codex") EICCodexProductCategory CodexProductCategory=EICCodexProductCategory::Automatic;
    /** World-drop appearance. Empty or unavailable meshes fall back to the basic cube. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") TSoftObjectPtr<UStaticMesh> WorldMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") FVector WorldMeshScale = FVector(.25f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EICItemTarget UseTarget = EICItemTarget::None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAllowNonCompanionRecruitUse = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EICItemEffect UseEffect = EICItemEffect::None;
    /** Shared by every stack/quick slot of this item; measured in unpaused play seconds. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Use", meta=(ClampMin="0")) double CooldownPlaySeconds = 5.0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> StatusEffectIDs;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FGameplayTagContainer DispelTags;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) double RestoreMP = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", ClampMax="1")) double RestoreHPRatio = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", ClampMax="1")) double RestoreMPRatio = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", ClampMax="1")) double RestoreSPRatio = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", ClampMax="1")) double RevivalHPRatio = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", ClampMax="1")) double RevivalMinimumMPRatio = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName EquipmentID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName CropID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName RecipeUnlockID;
    /** Unpacks into the house construction stock, without spawning a world actor. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ConstructionVariant;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAtlasFood = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FGameplayTagContainer ToolTags;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bConsumeAtGrowthCap = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bRejectWhenNoEffect = true;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICEquipmentRow : public FICDefinitionRow
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ItemID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EPlayerEquipSlot Slot = EPlayerEquipSlot::None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EICWeaponFamily WeaponFamily = EICWeaponFamily::None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EICCharacterClass RequiredClass = EICCharacterClass::None;
    /** Uses the character's permanent main stat, without equipment bonuses. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Requirements") EICStat RequiredMainStat=EICStat::None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Requirements", meta=(ClampMin="0")) int32 RequiredMainStatValue=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICStatModifier> BaseModifiers;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> WeaponMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weapon") TSoftClassPtr<AICWeaponActor> WeaponActorClass;
    // 무기를 어느 손 지점에 붙일지 지정합니다.
    // 바로 아래의 부착 보정값은 손 지점 기준이고, 무기 모델 보정은 모델 자체의 손잡이 기준입니다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName AttachSocket;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform AttachmentTransform;
    /** Leave false for existing weapon BPs; new meshes can calibrate their grip entirely in this DT. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weapon|Geometry") bool bOverrideWeaponGeometry=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weapon|Geometry") FTransform WeaponVisualTransform;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weapon|Geometry") FVector WeaponLengthAxis=FVector::UpVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName EnhancementID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName OptionPoolID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EPlayerItemGrade DefaultGrade = EPlayerItemGrade::Common;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAtlasBalance = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 WeaponTier = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double HealingDoneMultiplier = 1;
    /** Centre of the resting bowstring in mesh space. When set, the visual transform must place the handle at the grip origin. */
    // 활 모델 안에서 시위가 평소에 놓이는 기준 위치입니다.
    // 실제 모델 좌표를 사용하므로 같은 애니메이션에서도 활 종류에 맞는 방향을 계산할 수 있습니다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weapon|Geometry") FVector BowStringAnchor = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICEnhancementStep
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="1", ClampMax="10")) int32 TargetLevel = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) int32 GoldCost = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", ClampMax="1")) double SuccessProbability = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) double OriginalBaseBonusRatio = 0.05;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 StationTier = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> AllowedOreIDs;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 OreCount = 2;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double WorkSeconds = 900;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double SPCost = 5;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MasteryXP = 10;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICEnhancementRow : public FICDefinitionRow
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="1", ClampMax="10")) int32 MaximumLevel = 10;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<EICStat> EnhancedStats;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICEnhancementStep> Steps;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICOptionRow : public FICDefinitionRow
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EICStat Stat = EICStat::None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bPercentage = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double MinimumValue = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double MaximumValue = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<EPlayerEquipSlot> AllowedSlots;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<EICWeaponFamily> AllowedWeaponFamilies;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICWeightedOption
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName OptionID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) double Weight = 1;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICGradeOptionPool
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EPlayerItemGrade Grade = EPlayerItemGrade::Common;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", ClampMax="4")) int32 OptionCount = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICWeightedOption> Options;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICOptionPoolRow : public FICDefinitionRow
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICGradeOptionPool> Grades;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAllowDuplicateOptions = false;
};
