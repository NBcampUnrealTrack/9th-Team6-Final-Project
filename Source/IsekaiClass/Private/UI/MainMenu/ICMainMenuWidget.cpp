#include "UI/MainMenu/ICMainMenuWidget.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "Settings/ICGameUserSettings.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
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
        PC->OnNoticeChanged.AddUniqueDynamic(this, &ThisClass::RefreshNotice);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_SaveList"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::SaveList);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Settings"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Settings);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Quit"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Quit);
}
void UICMainMenuWidget::FocusStartButton()
{
    if (StartButton)
        StartButton->SetUserFocus(GetOwningPlayer());
}
void UICMainMenuWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    const TCHAR* Names[]={TEXT("BTN_Continue"),TEXT("BTN_Start"),TEXT("BTN_SaveList")};
    int32 Focused=INDEX_NONE,Hovered=INDEX_NONE;
    for(int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
        if(const auto* B=Cast<UButton>(GetWidgetFromName(Names[Index]));B&&B->GetIsEnabled())
        {if(B->HasUserFocus(GetOwningPlayer()))Focused=Index;if(B->IsHovered())Hovered=Index;}
    const int32 Active=Hovered!=INDEX_NONE?Hovered:Focused!=INDEX_NONE?Focused:0;
    if(VisualSelection==Active)return;
    VisualSelection=Active;
    auto* Ribbon=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_TitleRibbon.T_IC_TitleRibbon"));
    for(int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
        if(auto* B=Cast<UButton>(GetWidgetFromName(Names[Index])))
        {
            auto Style=B->GetStyle();
            Style.Normal.SetResourceObject(Index==Active?Ribbon:nullptr);
            Style.Normal.DrawAs=Index==Active&&Ribbon?ESlateBrushDrawType::Image:ESlateBrushDrawType::NoDrawType;
            Style.Normal.TintColor=FLinearColor::White;B->SetStyle(Style);
            if(auto* Caption=Cast<UTextBlock>(B->GetContent()))Caption->SetColorAndOpacity(Index==Active?FLinearColor(.025f,.04f,.11f):FLinearColor(.98f,.96f,.91f));
        }
}
UWidget* UICMainMenuWidget::NativeGetDesiredFocusTarget() const
{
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
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()))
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
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer()))
        PC->OpenLoadMenu();
}
void UICMainMenuWidget::Quit()
{
    UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
