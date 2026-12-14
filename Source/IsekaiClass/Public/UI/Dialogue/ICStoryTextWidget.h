// 스크립트 순서대로 스토리 문장과 진행 안내를 보여 주는 위젯입니다.
// 입력에 따라 다음 페이지로 넘기거나 화면을 닫는 흐름을 구성합니다.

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
