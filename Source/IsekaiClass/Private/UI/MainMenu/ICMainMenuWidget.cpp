#include "UI/MainMenu/ICMainMenuWidget.h"
#include "Settings/ICGameUserSettings.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Kismet/KismetSystemLibrary.h"
void UICMainMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);
    StartButton = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Start")));
    if (StartButton)
        StartButton->OnClicked.AddUniqueDynamic(this, &ThisClass::Start);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Continue"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Continue);
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()))
    {
        PC->OnNoticeChanged.AddUniqueDynamic(this, &ThisClass::RefreshNotice);
        PC->OnSaveSessionChanged.AddUniqueDynamic(this, &ThisClass::RefreshContinueAvailability);
    }
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_SaveList"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::SaveList);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Settings"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Settings);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Quit"))))
    {
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Quit);
        Button->OnHovered.AddUniqueDynamic(this, &ThisClass::HighlightQuitCorner);
        Button->OnUnhovered.AddUniqueDynamic(this, &ThisClass::RestoreQuitCorner);
    }
    RefreshContinueAvailability();
}
void UICMainMenuWidget::NativeOnActivated()
{
    Super::NativeOnActivated();
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer())) PC->RefreshSaveSlots();
}
void UICMainMenuWidget::RefreshContinueAvailability()
{
    const auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    const bool bHasSave = PC && PC->SaveSlots.ContainsByPredicate([](const FICSaveSlotInfo& SaveSlot) { return SaveSlot.bValid; });
    bool bMoveFocus = false;
    for (const auto* Name : {TEXT("BTN_Continue"), TEXT("BTN_SaveList")})
        if (auto* Button = Cast<UButton>(GetWidgetFromName(Name)))
        {
            bMoveFocus |= !bHasSave && Button->HasUserFocus(GetOwningPlayer());
            Button->SetIsEnabled(bHasSave);
        }
    if (bMoveFocus) FocusStartButton();
}
void UICMainMenuWidget::FocusStartButton()
{
    if (StartButton)
        StartButton->SetUserFocus(GetOwningPlayer());
}
void UICMainMenuWidget::FocusDefaultAction()
{
    if (auto* Action = NativeGetDesiredFocusTarget())
        Action->SetUserFocus(GetOwningPlayer());
}
void UICMainMenuWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    const TCHAR* Names[]={TEXT("BTN_Continue"),TEXT("BTN_Start"),TEXT("BTN_SaveList")};
    int32 Focused=INDEX_NONE,Hovered=INDEX_NONE;
    for(int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
        if(const auto* B=Cast<UButton>(GetWidgetFromName(Names[Index]));B&&B->GetIsEnabled())
        {if(B->HasUserFocus(GetOwningPlayer()))Focused=Index;if(B->IsHovered())Hovered=Index;}
    const auto* ContinueAction = GetWidgetFromName(TEXT("BTN_Continue"));
    int32 Active = ContinueAction && ContinueAction->GetIsEnabled() ? 0 : 1;
    if (Focused != INDEX_NONE) Active = Focused;
    for (const TCHAR* Name : {TEXT("BTN_Settings"), TEXT("BTN_Quit")})
        if (const auto* Corner = GetWidgetFromName(Name); Corner && (Corner->IsHovered() || Corner->HasUserFocus(GetOwningPlayer())))
            Active = INDEX_NONE;
    if (Hovered != INDEX_NONE) Active = Hovered;
    if (VisualSelection == Active) return;
    VisualSelection = Active;
    if (auto* Selection = GetWidgetFromName(TEXT("TitleSelection")))
    {
        Selection->SetVisibility(Active == INDEX_NONE ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
        if (Active != INDEX_NONE)
            if (auto* Placement = Cast<UCanvasPanelSlot>(Selection->Slot))
                Placement->SetPosition(FVector2D(83.f, 451.f + Active * 108.f));
    }
    for(int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
        if (auto* Rule = GetWidgetFromName(FName(*(FString(Names[Index]) + TEXT("_Rule")))))
            Rule->SetVisibility(Index == Active ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}
UWidget* UICMainMenuWidget::NativeGetDesiredFocusTarget() const
{
    if (auto* ContinueAction = GetWidgetFromName(TEXT("BTN_Continue")); ContinueAction && ContinueAction->GetIsEnabled())
        return ContinueAction;
    return StartButton;
}
FReply UICMainMenuWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    const FKey Key=UICGameUserSettings::MenuKey(Event.GetKey());
    const TCHAR* Names[]={TEXT("BTN_Continue"),TEXT("BTN_Start"),TEXT("BTN_SaveList"),TEXT("BTN_Settings"),TEXT("BTN_Quit")};
    TArray<UButton*> Choices;
    for(const auto* Name:Names)if(auto* Button=Cast<UButton>(GetWidgetFromName(Name));Button&&Button->IsVisible()&&Button->GetIsEnabled())Choices.Add(Button);
    for(int32 I=0;I<Choices.Num();++I)if(Choices[I]->HasUserFocus(GetOwningPlayer()))Selected=I;
    if(Choices.IsEmpty())return FReply::Handled();
    Selected=FMath::Clamp(Selected,0,Choices.Num()-1);
    if(Key==EKeys::W||Key==EKeys::Up||Key==EKeys::S||Key==EKeys::Down)
    {
        Selected=(Selected+(Key==EKeys::S||Key==EKeys::Down?1:-1)+Choices.Num())%Choices.Num();
        Choices[Selected]->SetUserFocus(GetOwningPlayer());return FReply::Handled();
    }
    if(Key==EKeys::Enter||Key==EKeys::SpaceBar)
    {if(!Event.IsRepeat())Choices[Selected]->OnClicked.Broadcast();return FReply::Handled();}
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
void UICMainMenuWidget::Start()
{
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()))
    {
        GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>()->BeginQuestions();
        PC->SetMenu(TEXT("Create"));
    }
}
void UICMainMenuWidget::Continue()
{
    const auto* Button = GetWidgetFromName(TEXT("BTN_Continue"));
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()); PC && Button && Button->GetIsEnabled())
        PC->ContinueLatestSave();
}
void UICMainMenuWidget::RefreshNotice(const FString& Notice)
{
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()); PC && PC->Menu == TEXT("MainMenu"))
        if (auto* Subtitle = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_Subtitle"))))
            Subtitle->SetText(PC->NoticeDisplayText);
}
void UICMainMenuWidget::Settings()
{
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()))
        PC->SetMenu(TEXT("Settings"));
}
void UICMainMenuWidget::SaveList()
{
    const auto* Button = GetWidgetFromName(TEXT("BTN_SaveList"));
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()); PC && Button && Button->GetIsEnabled())
        PC->OpenLoadMenu();
}
void UICMainMenuWidget::Quit()
{
    UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UICMainMenuWidget::HighlightQuitCorner()
{
    if (auto* Wash = Cast<UImage>(GetWidgetFromName(TEXT("IMG_TitleExitCorner"))))
        Wash->SetColorAndOpacity(FLinearColor(1.9f, .72f, 1.f));
}

void UICMainMenuWidget::RestoreQuitCorner()
{
    if (auto* Wash = Cast<UImage>(GetWidgetFromName(TEXT("IMG_TitleExitCorner"))))
        Wash->SetColorAndOpacity(FLinearColor::White);
}
