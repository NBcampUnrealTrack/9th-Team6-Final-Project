#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICStoryTextWidget.generated.h"

class UTextBlock;
class UScrollBox;
class UButton;
class UWidgetTree;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FICStoryTextAction);

/** Full-screen, explicitly advanced story pages using localized FText. */
UCLASS()
class ISEKAICLASS_API UICStoryTextWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    static void BuildLayout(UWidgetTree* Tree);
    void Present(const FText& Title, const FText& Speaker, const FText& Body,
        const FText& AdvanceLabel, int32 Page, int32 Total);
    UPROPERTY() FICStoryTextAction OnAdvance;
    UPROPERTY() FICStoryTextAction OnAbort;
    void SetAllowAbort(bool bAllowed);
protected:
    virtual void NativeOnInitialized() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry&, const FKeyEvent&) override;
private:
    UPROPERTY() TObjectPtr<UTextBlock> TitleText;
    UPROPERTY() TObjectPtr<UTextBlock> SpeakerText;
    UPROPERTY() TObjectPtr<UTextBlock> BodyText;
    UPROPERTY() TObjectPtr<UTextBlock> PageText;
    UPROPERTY() TObjectPtr<UTextBlock> AdvanceText;
    UPROPERTY() TObjectPtr<UScrollBox> BodyScroll;
    UPROPERTY() TObjectPtr<UButton> AbortButton;
    bool bAllowAbort = true;
    UFUNCTION() void Advance();
    UFUNCTION() void Abort();
};
