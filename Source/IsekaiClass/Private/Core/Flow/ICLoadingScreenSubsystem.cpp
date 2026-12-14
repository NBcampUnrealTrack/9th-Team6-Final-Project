// 맵을 여는 동안 로딩 화면을 표시하고 전환을 끝냅니다.
// 데이터가 준비되는 시점과 실제로 플레이 화면을 보여 줄 시점을 조정합니다.

#include "Core/Flow/ICLoadingScreenSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Data/Text/ICLocalization.h"
#include "UI/Framework/ICText.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "MoviePlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "UI/Framework/ICFrontendLayout.h"

void UICLoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::AfterMap);
    if (GEngine)
        GEngine->OnTravelFailure().AddUObject(this, &ThisClass::TravelFailed);
}

void UICLoadingScreenSubsystem::Deinitialize()
{
    FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
    if (GEngine)
        GEngine->OnTravelFailure().RemoveAll(this);
    Super::Deinitialize();
}

void UICLoadingScreenSubsystem::Arm()
{
    bArmed = true;
    if (IsRunningDedicatedServer() || IsRunningCommandlet())
        return;
    if (!FSlateApplication::IsInitialized() || !IsMoviePlayerEnabled() ||
        (GetWorld() && GetWorld()->WorldType == EWorldType::PIE))
        return;
    // Configure this before OpenLevel so the MoviePlayer's PreLoadMap handler can start its Slate thread.
    auto* Type = LoadClass<UUserWidget>(nullptr, TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_LoadingMovie.WBP_IC_LoadingMovie_C"));
    if (!ensureMsgf(Type, TEXT("WBP_IC_LoadingMovie is required")))
        return;
    MovieWidget = CreateWidget<UUserWidget>(GetGameInstance(), Type);
    if (!MovieWidget)
        return;
    if (auto* Status = Cast<UTextBlock>(MovieWidget->GetWidgetFromName(TEXT("TXT_Loading"))))
        Status->SetText(ICLocalization::Localize(ICFrontendLayout::Text(TEXT("LoadingPleaseWait"))));

    FLoadingScreenAttributes Screen;
    Screen.bAutoCompleteWhenLoadingCompletes = true;
    Screen.bMoviesAreSkippable = false;
    Screen.MinimumLoadingScreenDisplayTime = .8f;
    Screen.WidgetLoadingScreen = MovieWidget->TakeWidget();
    GetMoviePlayer()->SetupLoadingScreen(Screen);
}

void UICLoadingScreenSubsystem::AfterMap(UWorld* World)
{
    if (!bArmed || !World || World->GetGameInstance() != GetGameInstance())
        return;
    bArmed = false;
    GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>()->BeginInitialization();
}

void UICLoadingScreenSubsystem::TravelFailed(UWorld* World, ETravelFailure::Type Failure, const FString& Reason)
{
    if (!bArmed || (World && World->GetGameInstance() != GetGameInstance()))
        return;
    bArmed = false;
    if (IsMoviePlayerEnabled())
        GetMoviePlayer()->StopMovie();
    GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>()->Fail(*ICText::Get(TEXT("Native_43628d6993c8")).ToString() + Reason);
}
