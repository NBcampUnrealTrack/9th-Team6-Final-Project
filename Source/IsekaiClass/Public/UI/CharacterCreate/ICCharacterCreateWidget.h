// 새 게임에서 이름·외형 등 캐릭터 생성 질문을 보여 주고 입력을 받습니다.
// 유효한 답을 모아 생성 결과를 게임 시작 처리에 전달합니다.

#pragma once
#include "CoreMinimal.h"
#include "UI/Framework/ICScreenWidget.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "UI/CharacterCreate/ICNameComposer.h"
#include "ICCharacterCreateWidget.generated.h"
class UButton;
class UEditableTextBox;
class UICNameKeyButton;
class UWidgetTree;
UCLASS(Blueprintable)
class ISEKAICLASS_API UICCharacterCreateWidget : public UICScreenWidget
{
    GENERATED_BODY()
public:
    /** Builds the authored, editable gender/name and question screens. */
    static bool BuildLayout(UWidgetTree* Tree);
    /** Shared by runtime and the editor preview to keep each step's layout identical. */
    static void ApplyStepVisuals(UWidgetTree* Tree,int32 InStep,int32 Gender);
    UFUNCTION(BlueprintCallable) void RefreshState();
    UFUNCTION(BlueprintCallable) void SelectAnswer(int32 Index);
    UFUNCTION(BlueprintCallable) void Next();
    UFUNCTION(BlueprintCallable) void Back();
    UFUNCTION(BlueprintPure) int32 GetStep() const
    {
        return Step;
    }

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaSeconds) override;
    virtual UWidget* NativeGetDesiredFocusTarget() const override;
    virtual void GoBack() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;

private:
    friend struct FICKeyboardTestAccess;
    int32 Step = 0;
    bool bStartingNewGame = false;
    bool bKorean=true,bShift=false,bUpdatingName=false;
    int32 KeyboardIndex=0;
    FICNameComposer NameComposer;
    UPROPERTY(Transient) TArray<TObjectPtr<UICNameKeyButton>> NameKeys;
    void RefreshKeyboard();
    void RefreshNameKeyboardVisibility();
    UFUNCTION() void ChooseKey(int32 Index);
    UPROPERTY(Transient) TObjectPtr<UEditableTextBox> NameInput;
    UPROPERTY(Transient) TArray<TObjectPtr<UButton>> ChoiceButtons;
    UPROPERTY(Transient) TArray<TObjectPtr<UButton>> GenderButtons;
    void StoreName();
    void StartGame();
    UFUNCTION() void Choice0();
    UFUNCTION() void Choice1();
    UFUNCTION() void Choice2();
    UFUNCTION() void Choice3();
    UFUNCTION() void NameChanged(const FText& Value);
};
