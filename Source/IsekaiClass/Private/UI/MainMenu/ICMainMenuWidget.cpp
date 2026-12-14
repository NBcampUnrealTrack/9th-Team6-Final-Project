// 타이틀의 새 게임, 이어하기, 설정 등 주요 버튼을 구성합니다.
// 시작 화면에서 누른 버튼을 플레이 시작이나 다른 메뉴 요청으로 전달합니다.

#include "UI/MainMenu/ICMainMenuWidget.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
const FName BrushProgressParameter(TEXT("RevealProgress"));
constexpr float BrushRevealDuration = .36f;
constexpr float BrushRevealStart = -.05f;
constexpr float BrushRevealEnd = 1.1f;
}

void UICMainMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);
    if (auto* Brush = Cast<UImage>(GetWidgetFromName(TEXT("IMG_TitleSelection"))))
        SelectionBrush = Brush->GetDynamicMaterial();
    SelectionArrow = GetWidgetFromName(TEXT("IMG_TitleSelectionArrow"));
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
    {
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Settings);
        Button->OnHovered.AddUniqueDynamic(this, &ThisClass::HighlightSettings);
        Button->OnUnhovered.AddUniqueDynamic(this, &ThisClass::RestoreSettings);
    }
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
    const TCHAR* Names[] = {TEXT("BTN_Continue"), TEXT("BTN_Start"), TEXT("BTN_SaveList")};
    int32 Active = INDEX_NONE;
    const UCanvasPanelSlot* ActiveSlot = nullptr;
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
    {
        const auto* Button = GetWidgetFromName(Names[Index]);
        if (Button && Button->GetIsEnabled() && Button->IsHovered())
        {
            Active = Index;
            ActiveSlot = Cast<UCanvasPanelSlot>(Button->Slot);
            break;
        }
    }
    if (VisualSelection != Active)
    {
        VisualSelection = Active;
        BrushElapsed = 0.f;
        if (SelectionBrush)
        {
            SelectionBrush->SetScalarParameterValue(BrushProgressParameter, BrushRevealStart);
            if (SelectionArrow)
                SelectionArrow->SetRenderOpacity(0.f);
        }
        if (auto* Selection = GetWidgetFromName(TEXT("TitleSelection")))
        {
            Selection->SetVisibility(Active == INDEX_NONE ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
            if (ActiveSlot)
                if (auto* Placement = Cast<UCanvasPanelSlot>(Selection->Slot))
                    Placement->SetPosition(ActiveSlot->GetPosition() + (ActiveSlot->GetSize() - Placement->GetSize()) * .5);
        }
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
            if (auto* Rule = GetWidgetFromName(FName(*(FString(Names[Index]) + TEXT("_Rule")))))
                Rule->SetVisibility(Index == Active ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
        return;
    }
    if (Active == INDEX_NONE || !SelectionBrush || BrushElapsed >= BrushRevealDuration)
        return;

    BrushElapsed = FMath::Min(BrushElapsed + DeltaSeconds, BrushRevealDuration);
    const float Edge = FMath::InterpEaseOut(BrushRevealStart, BrushRevealEnd, BrushElapsed / BrushRevealDuration, 1.6f);
    SelectionBrush->SetScalarParameterValue(BrushProgressParameter, Edge);
    if (SelectionArrow)
        SelectionArrow->SetRenderOpacity(FMath::GetMappedRangeValueClamped(FVector2f(.06f, .18f), FVector2f(0.f, 1.f), Edge));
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
        return FReply::Handled().SetUserFocus(Choices[Selected]->TakeWidget(), EFocusCause::Navigation);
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

void UICMainMenuWidget::HighlightSettings()
{
    if (auto* Icon = Cast<UImage>(GetWidgetFromName(TEXT("BTN_Settings_Icon"))))
        Icon->SetColorAndOpacity(FLinearColor(1.f, .58f, .23f));
}

void UICMainMenuWidget::RestoreSettings()
{
    if (auto* Icon = Cast<UImage>(GetWidgetFromName(TEXT("BTN_Settings_Icon"))))
        Icon->SetColorAndOpacity(FLinearColor::White);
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
