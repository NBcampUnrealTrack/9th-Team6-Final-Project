// 성장 작업대에서 사용할 성장책과 효과를 보여 줍니다.
// 선택한 항목과 수치를 확인한 뒤 사용 요청을 성장 시스템에 넘깁니다.

#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Framework/ICActionButtonWidget.h"
#include "ICGrowthDeskWidget.generated.h"
class AICGrowthDesk;
class UWidgetTree;
class UICGrowthDeskWidget;

UCLASS()
class UICGrowthBookButton : public UButton
{
    GENERATED_BODY()
public:
    explicit UICGrowthBookButton(const FObjectInitializer& Initializer) : Super(Initializer) { InitIsFocusable(false); }
};

UCLASS(Blueprintable)
class ISEKAICLASS_API UICGrowthBookChoice : public UICActionButtonWidget
{
    GENERATED_BODY()
public:
    FName BookID;
    TWeakObjectPtr<UICGrowthDeskWidget> DeskUI;
    UFUNCTION() void Choose();
    static void BuildLayout(UWidgetTree* Tree);
protected:
    virtual void NativeOnInitialized() override;
};

UCLASS(Blueprintable)
class ISEKAICLASS_API UICGrowthDeskWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UICGrowthDeskWidget(const FObjectInitializer& Initializer);
    UPROPERTY(EditDefaultsOnly, Category="IC|GrowthDesk") TSubclassOf<UICGrowthBookChoice> BookChoiceClass;
    static void BuildLayout(UWidgetTree* Tree);
    bool OpenDesk(AICGrowthDesk* Desk);
    bool IsOpenFor(const AICGrowthDesk* Desk) const;
    UFUNCTION(BlueprintCallable) void CloseDesk();
    void SelectBook(FName BookID);
protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
private:
    UPROPERTY(Transient) TObjectPtr<AICGrowthDesk> WorkDesk;
    FName SelectedTarget;
    FName SelectedBook;
    TArray<FName> Members;
    TArray<FName> Books;
    int32 TargetIndex=0;
    bool bOpen=false;
    float RefreshAt=0;
    void RefreshBooks();
    void RefreshPreview();
    void SetNotice(FText Text);
    UFUNCTION() void PickTarget(int32 Index);
    UFUNCTION() void BackToTargets();
    UFUNCTION() void ApplySelectedBook();
};
