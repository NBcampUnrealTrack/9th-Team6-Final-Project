// 타이틀·새 게임·플레이 진입 사이의 흐름을 조정합니다.
// 화면 입력과 맵 전환·저장 상태 준비 사이의 순서를 관리합니다.

#include "Core/Flow/ICGameFlowSubsystem.h"
#include "Audio/ICBGMSubsystem.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICPrologueWidget.h"
#include "Quest/ICFinalTrial.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/Flow/ICLoadingScreenSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Save/ICSaveSubsystem.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/AssetManager.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

void UICGameFlowSubsystem::CancelPendingTravel()
{
    FTSTicker::GetCoreTicker().RemoveTicker(PendingTravel);
    PendingTravel.Reset();
}

void UICGameFlowSubsystem::Deinitialize()
{
    CancelPendingTravel();
    PrologueDataLoad.Reset();
    PrologueWidgetLoad.Reset();
    Super::Deinitialize();
}

bool FICCreationAnswers::IsNameValid(const FString& Value)
{
    const FString Clean = Value.TrimStartAndEnd();
    if (Clean.IsEmpty() || Clean.Len() > 12)
        return false;
    for (TCHAR Ch : Value)
        if (Ch < TEXT(' ') || Ch == 0x2028 || Ch == 0x2029)
            return false;
    return true;
}

bool FICCreationAnswers::IsComplete() const
{
    return IsNameValid(Name) && Gender >= 0 && Gender < 2 && Story >= 0 && Story < 4 && Music >= 0 && Music < 4 &&
           Happiness >= 0 && Happiness < 4;
}

UDataTable* UICGameFlowSubsystem::GetOptions() const
{
    auto* Self = const_cast<UICGameFlowSubsystem*>(this);
    if (!Self->Options)
        Self->Options = GetDefault<UICGameFlowSettings>()->CreationOptions.LoadSynchronous();
    return Self->Options;
}

const FICCreationOptionRow* UICGameFlowSubsystem::FindOption(int32 Question, int32 Option) const
{
    const UDataTable* Table = GetOptions();
    if (!Table || Table->GetRowStruct() != FICCreationOptionRow::StaticStruct())
        return nullptr;
    return Table->FindRow<FICCreationOptionRow>(FName(*FString::Printf(TEXT("Q%d_%d"), Question + 1, Option + 1)),
                                                TEXT("Creation"), false);
}

FICCreationOptionRow UICGameFlowSubsystem::GetOption(int32 Question, int32 Option) const
{
    const auto* Row = FindOption(Question, Option);
    return Row ? *Row : FICCreationOptionRow();
}

int32 UICGameFlowSubsystem::GetCorrectAnswerCount() const
{
    if (!Answers.IsComplete()) return INDEX_NONE;
    const int32 Selected[] = {Answers.Story, Answers.Music, Answers.Happiness};
    int32 Score = 0;
    for (int32 I = 0; I < UE_ARRAY_COUNT(Selected); ++I)
    {
        const auto* Row = FindOption(I + 2, Selected[I]);
        if (!Row) return INDEX_NONE;
        Score += Row->bCorrectAnswer ? 1 : 0;
    }
    return Score;
}

const FICCreationResultRow* UICGameFlowSubsystem::FindStartingResult() const
{
    const int32 Score = GetCorrectAnswerCount();
    if (Score < 0) return nullptr;
    auto* Self = const_cast<UICGameFlowSubsystem*>(this);
    if (!Self->Results) Self->Results = GetDefault<UICGameFlowSettings>()->CreationResults.LoadSynchronous();
    if (!Results || Results->GetRowStruct() != FICCreationResultRow::StaticStruct()) return nullptr;
    const auto* Row = Results->FindRow<FICCreationResultRow>(FName(*FString::Printf(TEXT("Score%d"), Score)), TEXT("Creation result"), false);
    return Row && Row->CorrectAnswers == Score && Row->JobIndex >= 0 && Row->JobIndex < 4 ? Row : nullptr;
}

int32 UICGameFlowSubsystem::GetStartingJob() const
{
    const auto* Result = FindStartingResult();
    return Result ? Result->JobIndex : INDEX_NONE;
}

void UICGameFlowSubsystem::BeginQuestions()
{
    CancelPendingTravel();
    Answers = FICCreationAnswers();
    LastError.Empty();
    bPendingNewGame = false;
    Phase = EICGameFlowPhase::Questions;
    if (GetDefault<UICGameFlowSettings>()->bUseScenarioPrologue)
        PreparePrologue();
    OnChanged.Broadcast();
}

void UICGameFlowSubsystem::SetAnswers(const FICCreationAnswers& Value)
{
    Answers = Value;
}

bool UICGameFlowSubsystem::BeginNewGame(AICPlayerController* Controller)
{
    if (!Controller || !Answers.IsComplete() || bPendingNewGame)
        return false;
    const auto* Reward = FindStartingResult();
    if (!Reward || Reward->WeaponItemID.IsNone() || Reward->SkillID.IsNone())
    {
        Fail(*ICText::Get(TEXT("Native_7cfd365c9376")).ToString());
        return false;
    }
    const FString Map = GetDefault<UICGameFlowSettings>()->PlayMap.GetLongPackageName();
    if (!FPackageName::DoesPackageExist(Map))
    {
        Fail(*ICText::Get(TEXT("Native_490372b4bb9c")).ToString());
        return false;
    }
    auto* Saves = GetGameInstance()->GetSubsystem<UICSaveSubsystem>();
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    auto* Time = GetGameInstance()->GetSubsystem<UICTimeSubsystem>();
    if (!Saves || !State || !Time || Saves->bSaving)
    {
        Fail(*ICText::Get(TEXT("Native_2075ebc443b0")).ToString());
        return false;
    }
    if (!State->RestoreState(FICWorldState()))
    {
        Fail(*ICText::Get(TEXT("Native_e06970c5392f")).ToString());
        return false;
    }
    Saves->ResetSession();
    Saves->SetAutoSaveSuspended(true);
    Time->ResetClock();
    bPendingNewGame = true;
    if (Controller->GetLocalPlayer())
        if (auto* UI = Controller->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>())
            UI->CloseAllScreens();
    ShowLoadingThen(Controller, FSimpleDelegate::CreateWeakLambda(Controller, [this, Controller, Map]
    {
        GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->PrepareForTravel();
        GetGameInstance()->GetSubsystem<UICLoadingScreenSubsystem>()->Arm();
        UGameplayStatics::SetGamePaused(Controller, false);
        UGameplayStatics::OpenLevel(Controller, FName(*Map));
    }),1.2f);
    return true;
}

void UICGameFlowSubsystem::ShowLoadingThen(AICPlayerController* Controller, FSimpleDelegate Work, float Delay)
{
    ShowLoadingThen(Controller, MoveTemp(Work), Delay, {});
}

void UICGameFlowSubsystem::ShowPrologueAfterLoading(AICPlayerController* Controller)
{
    ShowLoadingThen(Controller, FSimpleDelegate::CreateWeakLambda(Controller, [this, Controller]
    {
        if (!UICPrologueWidget::Show(Controller))
            Fail(ICFrontendLayout::Text(TEXT("Retry")).ToString());
    }), 1.2f, [this] { return PreparePrologue(); });
}

bool UICGameFlowSubsystem::PreparePrologue()
{
    FStreamableManager& Assets = UAssetManager::GetStreamableManager();
    const auto& WidgetClass = UICPrologueWidget::GetWidgetClass();
    if (!PrologueWidgetLoad)
    {
        PrologueWidgetLoad = Assets.RequestAsyncLoad(TArray<FSoftObjectPath>{
            WidgetClass.ToSoftObjectPath(),
            FSoftObjectPath(TEXT("/Game/IsekaiClass/UI/Widget/WBP_Loading.WBP_Loading_C")),
            FSoftObjectPath(TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_LoadingMovie.WBP_IC_LoadingMovie_C"))});
    }
    if (PrologueWidgetLoad && !PrologueWidgetLoad->HasLoadCompleted())
        return false;

    if (!PrologueDataLoad && WidgetClass.Get())
    {
        const auto* Defaults = GetDefault<UICPrologueWidget>(WidgetClass.Get());
        TArray<FSoftObjectPath> Data;
        if (!Defaults->ScriptTable.IsNull())
            Data.Add(Defaults->ScriptTable.ToSoftObjectPath());
        if (!Defaults->PresentationTable.IsNull())
            Data.AddUnique(Defaults->PresentationTable.ToSoftObjectPath());
        if (!Data.IsEmpty())
            PrologueDataLoad = Assets.RequestAsyncLoad(MoveTemp(Data));
    }
    return !PrologueDataLoad || PrologueDataLoad->HasLoadCompleted();
}

void UICGameFlowSubsystem::ShowLoadingThen(AICPlayerController* Controller, FSimpleDelegate Work, float Delay,
                                          TFunction<bool()> IsReady)
{
    CancelPendingTravel();
    LastError.Empty();
    Phase = EICGameFlowPhase::Loading;
    OnChanged.Broadcast();
    Controller->SetMenu(TEXT("Loading"));

    // Give Slate time to paint the cover before doing work or handing off to the next screen.
    const uint64 ShownFrame = GFrameCounter;
    const double StartAfter = FPlatformTime::Seconds() + Delay;
    PendingTravel = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,
        [this, Work = MoveTemp(Work), IsReady = MoveTemp(IsReady), ShownFrame, StartAfter](float)
        {
            if (Phase == EICGameFlowPhase::Loading)
            {
                const bool bReady = !IsReady || IsReady();
                if (!bReady || GFrameCounter - ShownFrame < 2 || FPlatformTime::Seconds() < StartAfter)
                    return true;
            }
            PendingTravel.Reset();
            if (Phase == EICGameFlowPhase::Loading) Work.ExecuteIfBound();
            return false;
        }));
}

void UICGameFlowSubsystem::BeginInitialization(bool bRetry)
{
    if (Phase != EICGameFlowPhase::Loading && Phase != EICGameFlowPhase::Initializing && !(bRetry && bPendingNewGame))
        return;
    LastError.Empty();
    Phase = EICGameFlowPhase::Initializing;
    OnChanged.Broadcast();
}

void UICGameFlowSubsystem::CompleteNewGame()
{
    bPendingNewGame = false;
    Phase = EICGameFlowPhase::Playing;
    LastError.Empty();
    OnChanged.Broadcast();
}

void UICGameFlowSubsystem::CompleteWorldReveal(AICPlayerController* Controller)
{
    Controller->SetMenu(TEXT(""));
    CompleteNewGame();
    if (auto* Music = Controller->GetWorld()->GetSubsystem<UICBGMSubsystem>())
        Music->OnWorldRevealed();
}

void UICGameFlowSubsystem::Fail(const FString& Reason)
{
    CancelPendingTravel();
    LastError = Reason;
    Phase = EICGameFlowPhase::Failed;
    OnChanged.Broadcast();
}

void UICGameFlowSubsystem::ReturnToTitle(AICPlayerController* Controller)
{
    if (auto* Trial = GetGameInstance()->GetSubsystem<UICFinalTrialSubsystem>(); Trial && !Trial->CanLeaveSession())
    { if (Controller) Controller->ShowLocalized(ICText::Get(TEXT("FinalTrialNoSave"))); return; }
    if (!Controller)
        return;
    auto* Saves = GetGameInstance()->GetSubsystem<UICSaveSubsystem>();
    if (Saves && Saves->bSaving)
        return;
    CancelPendingTravel();
    bPendingNewGame = false;
    Phase = EICGameFlowPhase::Title;
    LastError.Empty();
    if (Controller->IsMainMenuLevel())
        Controller->SetMenu(TEXT("MainMenu"));
    else
    {
        if (Controller->GetLocalPlayer())
            if (auto* UI = Controller->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>())
                UI->CloseAllScreens();
        GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->PrepareForTravel();
        UGameplayStatics::OpenLevelBySoftObjectPtr(Controller, GetDefault<UICGameFlowSettings>()->TitleMap);
    }
    OnChanged.Broadcast();
}
