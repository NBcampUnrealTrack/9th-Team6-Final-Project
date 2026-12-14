// 타이틀 메뉴의 선택을 게임 시작·이어하기·설정 경로로 연결합니다.
// 플레이 중인 화면과 구분하여 타이틀에서 필요한 요청을 처리합니다.

#include "Core/Controller/ICPlayerController.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "Core/ICGameMode.h"
#include "Core/ICGameState.h"
#include "Debug/ICLog.h"
#include "UI/MainMenu/ICMainMenuWidget.h"
#include "Time/ICTimeSubsystem.h"
#include "Save/ICSaveSubsystem.h"
#include "Engine/World.h"

bool AICPlayerController::IsMainMenuLevel() const
{
    IC_TRACE_FUNCTION();
    const AICGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AICGameMode>() : nullptr;
    return Mode && Mode->IsMainMenuLevel();
}

void AICPlayerController::InitializeMainMenu()
{
    IC_TRACE_FUNCTION();
    Menu = TEXT("MainMenu");
    if (UICTimeSubsystem* Time = GetTime())
    {
        Time->SetRunning(false);
        Time->SetMenuPaused(false);
    }
    if (UICSaveSubsystem* Saves = GetSaves()) Saves->SetAutoSaveSuspended(true);
    if (AICGameState* State = GetWorld()->GetGameState<AICGameState>()) State->SetPhase(EICGamePhase::Menu);
    bShowMouseCursor = true;
    if (!MainMenuWidgetClass)
    {
        UE_LOG(LogICUI, Error, TEXT("[MainMenu.WidgetMissing] Controller=%s: BP_ICPlayerController의 MainMenuWidgetClass를 지정하세요."), *GetNameSafe(this));
        return;
    }
    MainMenuWidget = CreateWidget<UICMainMenuWidget>(this, MainMenuWidgetClass);
    if (!MainMenuWidget)
    {
        UE_LOG(LogICUI, Error, TEXT("[MainMenu.WidgetFailed] Class=%s"), *GetNameSafe(MainMenuWidgetClass.Get()));
        return;
    }
    MainMenuWidget->SetIsFocusable(true);
    if(GetLocalPlayer())if(auto* UI=GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>()){UI->OpenScreen(MainMenuWidget,true,10);UI->SetMenuContext(this,MainMenuWidget,true);}
    MainMenuWidget->FocusDefaultAction();
    UE_LOG(LogICUI, Log, TEXT("[MainMenu.Opened] Controller=%s Widget=%s: 공통 컨트롤러에서 메인 메뉴 표시"), *GetNameSafe(this), *GetNameSafe(MainMenuWidget));
}
