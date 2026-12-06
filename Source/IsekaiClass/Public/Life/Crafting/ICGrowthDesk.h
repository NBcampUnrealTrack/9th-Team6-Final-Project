#pragma once
#include "CoreMinimal.h"
#include "Interaction/ICInteractionActor.h"
#include "World/State/ICWorldStateTypes.h"
#include "ICGrowthDesk.generated.h"

class UICGrowthDeskWidget;
class UICDefinitionSubsystem;
struct FICItemRow;

/** Growth books are used at this desk, on exactly one current party member. */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICGrowthDesk : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICGrowthDesk();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="IC|GrowthDesk") TSubclassOf<UICGrowthDeskWidget> DeskWidgetClass;
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
    UFUNCTION(BlueprintCallable, Category="IC|GrowthDesk") bool ApplyBook(AICPlayerController* Controller, FName TargetID, FName BookID, FText& Reason);
    bool CanAccess(const AICPlayerController* Controller) const;
    static bool IsEligibleTarget(const FICCharacterState& Target);
    static bool IsGrowthBook(const FICItemRow* Item);
    static FText StatName(EPlayerMainStat Stat);
    static FText BookName(const FICItemRow& Book);
    static bool Preview(const FICCharacterState& Target, const FICItemRow& Book, int32 Cap, int32& Before, int32& After);
private:
    UPROPERTY(Transient) TObjectPtr<UICGrowthDeskWidget> OpenWidget;
    bool bApplying=false;
};
