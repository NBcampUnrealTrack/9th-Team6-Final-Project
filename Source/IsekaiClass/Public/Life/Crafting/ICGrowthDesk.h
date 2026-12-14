// 성장책 등 성장 관련 기능을 여는 작업 오브젝트입니다.
// 플레이어의 상호작용을 성장 화면과 실제 적용 규칙에 연결합니다.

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
