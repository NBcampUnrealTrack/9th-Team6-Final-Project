// 캐릭터의 능력치와 상태를 메뉴에서 보여 주는 위젯입니다.
// 게임 상태에서 실제 스탯을 읽어 표시를 갱신합니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICCharacterStatusWidget.generated.h"

class UTexture2D;
class UMaterialInterface;
class UBorder;
class UICDefinitionSubsystem;
struct FICWorldState;
struct FICCharacterState;

// Reusable player/companion presentation, supplied with the owning character's state.
UCLASS(Blueprintable)
class ISEKAICLASS_API UICCharacterStatusWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly, Category="Status") FName CharacterID;
    UPROPERTY(BlueprintReadOnly, Category="Status") bool bDowned=false;
    UPROPERTY(BlueprintReadOnly, Category="Status") bool bHasBuff=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Status") FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Status") TObjectPtr<UTexture2D> Portrait;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Status") TSoftObjectPtr<UTexture2D> ExhaustionIcon;
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Status|Layout", meta=(ClampMin="0", ClampMax="24"))
    int32 NameCharactersPerLine = 0;
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Status|Layout", meta=(ClampMin="0", ClampMax="24"))
    int32 StatusIconCapacity = 0;
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Status|Style")
    FLinearColor BuffFrameTint = FLinearColor(.31f,.42f,.59f,.94f);
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Status|Style")
    FLinearColor DebuffFrameTint = FLinearColor(.66f,.25f,.37f,.94f);
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Status|Style")
    TObjectPtr<UTexture2D> StatusEffectBuffWash;
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Status|Style")
    TObjectPtr<UTexture2D> StatusEffectDebuffWash;
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Status|Style")
    TObjectPtr<UMaterialInterface> StatusEffectInkMaterial;
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Status|Style")
    FLinearColor BuffIconInk = FLinearColor::White;
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Status|Style")
    FLinearColor DebuffIconInk = FLinearColor::White;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Status", meta=(ClampMin="0", ClampMax="1")) float HPPercent = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Status", meta=(ClampMin="0", ClampMax="1")) float MPPercent = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Status", meta=(ClampMin="0", ClampMax="1")) float SPPercent = 1.f;
    UFUNCTION(BlueprintCallable, Category="Status") void RefreshPresentation();
    static void BuildSkillCooldownOverlay(class UWidgetTree* Tree);
    UFUNCTION(BlueprintCallable, Category="Status") void UpdateSkillCooldown(bool bHasSkill, float Progress, double RemainingSeconds);
    void UpdateVitals(const FICCharacterState& State);
    void UpdateStatusEffects(const FICCharacterState& State, const FICWorldState& World, UICDefinitionSubsystem* Definitions, double Now);
    void UpdateEnemyStatusEffects(const FICCharacterState& State, UICDefinitionSubsystem* Definitions, double Now);
protected:
    virtual void NativePreConstruct() override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaSeconds) override;
private:
    TWeakObjectPtr<class UTextBlock> LastCooldownText;
    int64 LastCooldownTenths = INDEX_NONE;
    friend class UICBlueprintMaintenanceLibrary;
    float StatusRefreshAt=0;
    FName LastEnemyStatusOwner;
    double LastEnemyStatusRefresh = -1.0;
    int32 LastEnemyEffectCount = INDEX_NONE;
    void PresentStatusEffects(const FICCharacterState& State, const FICWorldState* World, UICDefinitionSubsystem& Definitions, double Now);
    UPROPERTY(Transient) TMap<FName, TObjectPtr<UUserWidget>> EffectWidgets;
};
