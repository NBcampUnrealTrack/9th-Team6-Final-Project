// 플레이어가 쓰러졌을 때 표시되는 화면과 선택 버튼입니다.
// 복귀, 이어하기 등 사용자가 고른 요청을 컨트롤러에 전달합니다.

#include "UI/Gameplay/ICDeathWidget.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "Engine/GameInstance.h"

void UICDeathWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);
    if(auto* Button=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Load"))))Button->OnClicked.AddUniqueDynamic(this,&ThisClass::LoadGame);
    if(auto* Button=Cast<UButton>(GetWidgetFromName(TEXT("BTN_MainMenu"))))Button->OnClicked.AddUniqueDynamic(this,&ThisClass::MainMenu);
    if(auto* Button=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Quit"))))Button->OnClicked.AddUniqueDynamic(this,&ThisClass::QuitGame);
}
UWidget* UICDeathWidget::NativeGetDesiredFocusTarget() const
{return GetWidgetFromName(TEXT("BTN_Load"));}
FReply UICDeathWidget::NativeOnKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    if(Event.GetKey()==EKeys::Escape||Event.GetKey()==EKeys::Equals||UICGameUserSettings::IsGamepadBackKey(Event.GetKey()))return FReply::Handled();
    return Super::NativeOnKeyDown(Geometry,Event);
}
void UICDeathWidget::GoBack() {}
void UICDeathWidget::LoadGame()
{
    if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer());PC&&PC->IsDead()&&PC->Menu==TEXT("Death"))PC->OpenLoadMenu();
}
void UICDeathWidget::MainMenu()
{
    if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer());PC&&PC->IsDead()&&PC->Menu==TEXT("Death"))
        if(auto* Flow=GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>())Flow->ReturnToTitle(PC);
}
void UICDeathWidget::QuitGame()
{
    if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer());PC&&PC->IsDead()&&PC->Menu==TEXT("Death"))PC->RequestQuit();
}
