// NPC 대사와 선택지를 화면에 표시합니다.
// 선택을 대화 시스템에 전달하고 다음 문장이나 다른 상호작용 화면으로 연결합니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Containers/Ticker.h"
#include "Data/Rows/NPC/ICDialogueRow.h"
#include "ICNPCDialogueWidget.generated.h"

class AICNPCBase;
class UICDialogueEntryWidget;
class UStringTable;
class UTextBlock;
class UVerticalBox;
class UImage;
class UProgressBar;
class UMaterialInstanceDynamic;
class UICWorldStateSubsystem;
class UICNPCGiftWidget;
class UICNPCVillagePaymentWidget;
class UICFacialAnimationComponent;
class ULevelSequencePlayer;
class ALevelSequenceActor;
class UICStoryTextWidget;

UCLASS(Blueprintable)
class ISEKAICLASS_API UICNPCDialogueWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void OpenForNPC(AICNPCBase* InNPC);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;
    virtual FReply NativeOnKeyUp(const FGeometry& Geometry,const FKeyEvent& KeyEvent) override;

private:
    friend class FICNPCGiftPickerCheck;
    friend class FICCampaignTextStoryCheck;
    friend class FICFirstDialogueExpressionCheck;
    friend class FICNPCDialogueFaceCheck;
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UTextBlock> SpeakerText;

    UPROPERTY(meta=(BindWidgetOptional))
    TObjectPtr<UProgressBar> AffinityBar;

    UPROPERTY(meta=(BindWidgetOptional))
    TObjectPtr<UImage> DialogueBloom;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> DialogueBloomMaterial;

    UPROPERTY(Transient)
    TObjectPtr<UICWorldStateSubsystem> BoundState;

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UTextBlock> DialogueText;

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UVerticalBox> Entries;

    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue")
    TSubclassOf<UICDialogueEntryWidget> EntryWidgetClass;

    /** 상점, 동료, 주택 등 긴 서비스 메뉴용 버튼. 디자이너에서 EntryLabelScale을 편집한다. */
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue")
    TSoftClassPtr<UICDialogueEntryWidget> ServiceEntryWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text")
    TObjectPtr<UStringTable> NPCStringTable;

    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text")
    TObjectPtr<UStringTable> QuestStringTable;

    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text")
    TObjectPtr<UStringTable> DialogueStringTable;

    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText QuestPromptText;
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText QuestEntryFormatText;
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText CloseText;
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText BackText;
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText NextText;
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText QuestsText;
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText AcceptText;
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText TurnInText;
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText ReadyStatusText;
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText ActiveStatusText;
    UPROPERTY(EditDefaultsOnly, Category="IC|Dialogue|Text") FText OfferStatusText;

    UPROPERTY(Transient)
    TObjectPtr<AICNPCBase> NPC;

    FName SelectedQuestID;
    FName SelectedDialogueID;
    FName SelectedNodeID;
    FGuid DialogueEventID;
    bool bShowingInteractionOptions = false;
    bool bRecruitEntryShown = false;
    bool bDismissEntryShown = false;
    bool bUpdatingOptions = false;
    bool bEntryFocusPending = false;
    float BloomElapsed = 0.f;
    TWeakObjectPtr<UICDialogueEntryWidget> SelectedEntry;
    TArray<TWeakObjectPtr<UICFacialAnimationComponent>> DialogueFaces;
    FTSTicker::FDelegateHandle DialogueFaceTicker;
    UPROPERTY(Transient) TObjectPtr<UICNPCGiftWidget> GiftPicker;
    UPROPERTY(Transient) TObjectPtr<UICNPCVillagePaymentWidget> VillagePaymentPopup;
    UPROPERTY(Transient) TObjectPtr<ULevelSequencePlayer> CinematicPlayer;
    UPROPERTY(Transient) TObjectPtr<ALevelSequenceActor> CinematicActor;
    FName PendingCinematicDialogueID;
    FName FinishedCinematicDialogueID;
    bool bCinematicPending = false;
    UPROPERTY(Transient) TObjectPtr<UICStoryTextWidget> StoryTextScreen;
    FName StoryAdvanceEntry;
    void StopTextStory();
    UFUNCTION() void AdvanceTextStory();
    UFUNCTION() void AbortTextStory();
    UFUNCTION() void CinematicFinished();
    void StopCinematic();

    void ShowInteractionOptions();
    void ShowInitialDialogue();
    void SetSpokenLine(const FText& Line, FName SpeakerID, EICDialogueExpression Expression, float Strength);
    void StopSpeaking();
    void ResetDialogue();
    bool TryShowNode(FName DialogueID, FName NodeID = NAME_None);
    void ShowGiftPicker();
    void ShowVillagePayment(bool bRepayLoan);
    void SetInteractionPopupBackdrop(bool bActive);
    UFUNCTION() void GiftPickerClosed(const FText& Message);
    UFUNCTION() void VillagePaymentClosed(const FText& Message);
    void ShowQuestList();
    TArray<TPair<FName, FText>> GetQuestEntries() const;
    void ShowQuest(FName QuestID);
    void ShowNode(FName DialogueID, FName NodeID = NAME_None);
    void AddEntry(FName EntryID, const FText& Label, bool IsEnabled = true);
    void PositionEntries(bool bBottomAction);
    void ClearEntries();
    void SelectEntry(UICDialogueEntryWidget* Entry, bool RequestFocus = true, bool bUserNavigated = false);
    void MoveSelection(int32 Direction);
    void CloseDialogue();
    void CompleteDialogue(bool IsTerminalChoice = false);

    UFUNCTION() void RefreshAffinity();
    UFUNCTION() void CharacterChanged(FName CharacterID);

    UFUNCTION()
    void HandleEntry(FName EntryID);
    UFUNCTION() void HandleEntryFocused(FName EntryID);
};
