// 게임 내 그래픽, 소리, 조작 등의 설정을 화면에서 변경합니다.
// 선택한 값을 실제 게임 설정 객체에 적용하고 화면 표시를 갱신합니다.

#include "UI/Settings/ICSettingsWidget.h"
#include "UI/Framework/ICInputPresentation.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "UI/Settings/ICSettingsLayout.h"
#include "UI/Settings/ICUnstuckWidget.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Framework/ICText.h"
#include "Components/Border.h"
#include "Components/ScrollBox.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Data/Text/ICLocalization.h"
#include "Core/Controller/ICPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Components/InputKeySelector.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Components/EditableTextBox.h"
#include "Data/Rows/Settings/ICCouponRow.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#define LOCTEXT_NAMESPACE "ICSettings"

namespace
{
void PresentSettingsTab(UButton* Button,bool Selected)
{
    ICUITheme::SetSelected(Button,Selected);
}
}

void UICSettingBinding::SliderChanged(float Value){if(Owner){Owner->SelectControl(Control);Owner->ChangeOption(ID,Value);}}
void UICSettingBinding::CheckChanged(bool Value){if(Owner){Owner->SelectControl(Control);Owner->ChangeOption(ID,Value?1:0);}}
void UICSettingBinding::ChoiceChanged(FString Value,ESelectInfo::Type Type){if(Owner){Owner->SelectControl(Control);Owner->ChangeChoice(ID,Value);}}
void UICSettingBinding::KeyChanged(FInputChord Value){if(Owner)Owner->ChangeKey(this,Value);}
void UICSettingBinding::Clicked()
{
    if(!Owner)return;
    if(ID==TEXT("Tab"))Owner->SelectTab(Tab);
    else if(ID==TEXT("CouponRow"))Owner->SelectControl(Control);
    else if(ID==TEXT("Apply"))Owner->ApplyOptions();
    else if(ID==TEXT("Reset"))Owner->ResetOptions();
    else if(ID==TEXT("KeepDisplay"))Owner->KeepDisplay();
    else if(ID==TEXT("RevertDisplay"))Owner->RevertDisplay();
    else if(ID==TEXT("Unstuck"))Owner->OpenUnstuck();
    else if(ID==TEXT("Close"))Owner->Close();
}
UICSettingBinding* UICSettingsWidget::Bind(UWidget* Control,FName ID)
{
    auto* Binding=NewObject<UICSettingBinding>(this);Binding->Owner=this;Binding->Control=Control;Binding->ID=ID;Bindings.Add(Binding);return Binding;
}
void UICSettingsWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetIsFocusable(true);

    for(const auto& Spec:ICSettingsLayout::Specs())
    {
        auto* Control=GetWidgetFromName(FName(*(TEXT("OPTION_")+Spec.ID.ToString())));if(!Control)continue;
        auto* Binding=Bind(Control,Spec.ID);
        if(auto* Slider=Cast<USlider>(Control))Slider->OnValueChanged.AddDynamic(Binding,&UICSettingBinding::SliderChanged);
        if(auto* Check=Cast<UCheckBox>(Control))Check->OnCheckStateChanged.AddDynamic(Binding,&UICSettingBinding::CheckChanged);
        if(auto* Choice=Cast<UComboBoxString>(Control))Choice->OnSelectionChanged.AddDynamic(Binding,&UICSettingBinding::ChoiceChanged);
    }
    for(int32 I=0;I<ICSettingsLayout::Tabs().Num();++I)
        if(auto* Button=Cast<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_SettingsTab_%d"),I)))))
        {auto* Binding=Bind(Button,TEXT("Tab"));Binding->Tab=I;Button->OnClicked.AddDynamic(Binding,&UICSettingBinding::Clicked);}
    for(const TCHAR* ID:{TEXT("Apply"),TEXT("Reset"),TEXT("KeepDisplay"),TEXT("RevertDisplay"),TEXT("Unstuck"),TEXT("Close")})
        if(auto* Button=Cast<UButton>(GetWidgetFromName(FName(*(FString(TEXT("BTN_"))+ID)))))
        {auto* Binding=Bind(Button,ID);Button->OnClicked.AddDynamic(Binding,&UICSettingBinding::Clicked);}
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Coupon"))))
        Button->OnClicked.AddUniqueDynamic(this,&ThisClass::RedeemCoupon);
    if(auto* Row=Cast<UButton>(GetWidgetFromName(TEXT("BTN_CouponRow"))))
    {auto* Binding=Bind(Row,TEXT("CouponRow"));Row->OnClicked.AddDynamic(Binding,&UICSettingBinding::Clicked);}
    if (auto* Cross = Cast<UButton>(GetWidgetFromName(TEXT("BTN_SettingsCloseX"))))
        Cross->OnClicked.AddUniqueDynamic(this, &ThisClass::Close);
    if (auto* Discard = Cast<UButton>(GetWidgetFromName(TEXT("BTN_DiscardSettings"))))
        Discard->OnClicked.AddUniqueDynamic(this, &ThisClass::DiscardAndClose);
    if (auto* Cancel = Cast<UButton>(GetWidgetFromName(TEXT("BTN_KeepEditingSettings"))))
        Cancel->OnClicked.AddUniqueDynamic(this, &ThisClass::KeepEditing);
}
void UICSettingsWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if(const auto* PC=Cast<AICPlayerController>(GetOwningPlayer());PC&&!PC->IsMainMenuLevel())
    {
        if(auto* Backdrop=Cast<UBorder>(GetWidgetFromName(TEXT("SettingsBackdrop"))))
        {
            Backdrop->SetBrush(ICUITheme::PanelBrush());
            Backdrop->SetBrushColor(FLinearColor(.034f,.042f,.094f,.74f));
        }
        if(auto* Paper=Cast<UBorder>(GetWidgetFromName(TEXT("WatercolorSettingsFrame"))))
        {
            Paper->SetBrush(ICUITheme::MenuPaperBrush());
            Paper->SetBrushColor(FLinearColor::White);
            Paper->SetPadding(FMargin(65,71,65,64));
        }
        for(const TCHAR* Label:{TEXT("TXT_SettingsTitle"),TEXT("TXT_SettingsDescription"),TEXT("TXT_SettingsStatus"),TEXT("TXT_SettingsKeys")})
            if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(Label)))Text->SetColorAndOpacity(FLinearColor(.08f,.06f,.15f));
    }
    ReadCurrent();BuildKeyBindings();RefreshControls();SelectTab(ActiveTab);
    Status(ICText::Get(TEXT("Settings_ApplyHelp")));
}
void UICSettingsWidget::ReadCurrent()
{
    auto* Settings=UICGameUserSettings::Get();Draft.Reset();
    for(const auto& Spec:ICSettingsLayout::Specs())Draft.Add(Spec.ID,Settings->ReadOption(Spec.ID));
    DraftKeys=Settings->KeyOverrides;BeforeKeys=DraftKeys;Before=Draft;
    WindowMode=int32(Settings->GetFullscreenMode());BeforeWindowMode=WindowMode;
    Resolution=Settings->GetScreenResolution();Displays=ICDisplaySettings::Monitors();
    MonitorIndex=Displays.IndexOfByPredicate([&](const FICMonitor& M){return M.Device==Settings->MonitorDevice;});
    if(MonitorIndex==INDEX_NONE){MonitorIndex=Displays.IndexOfByPredicate([](const FICMonitor& M){return M.bPrimary;});if(MonitorIndex==INDEX_NONE)MonitorIndex=0;}
    if(Resolution.X<=0||Resolution.Y<=0)Resolution=Displays.IsValidIndex(MonitorIndex)?FIntPoint(Displays[MonitorIndex].Current.Width,Displays[MonitorIndex].Current.Height):FIntPoint(1920,1080);
    BeforeResolution=Resolution;
    BeforeMonitor=Displays.IsValidIndex(MonitorIndex)?Displays[MonitorIndex].Device:Settings->MonitorDevice;
    RefreshHz=Settings->MonitorRefreshRate>0?Settings->MonitorRefreshRate:Displays.IsValidIndex(MonitorIndex)?Displays[MonitorIndex].Current.Hz:60;
    BeforeHz=RefreshHz;
}

void UICSettingsWidget::RedeemCoupon()
{
    auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    auto* Field = Cast<UEditableTextBox>(GetWidgetFromName(TEXT("Edit_Coupon")));
    if (!PC || !Field || bPreview || !PC->bCreated || PC->IsMainMenuLevel() || !PC->GetInventory() || !PC->GetWorldState())
    {
        Status(LOCTEXT("CouponPlayOnly","게임에 들어간 뒤 쿠폰을 사용할 수 있습니다."));
        return;
    }
    const FString Code = Field->GetText().ToString().TrimStartAndEnd();
    if (Code.IsEmpty() || Code.Len() > 40)
    {
        Status(LOCTEXT("CouponEnterCode","쿠폰 코드를 입력하세요."));
        return;
    }
    const auto* Table = LoadObject<UDataTable>(nullptr,
        TEXT("/Game/IsekaiClass/Data/DataTable/Settings/DT_IC_Coupon.DT_IC_Coupon"));
    if (!Table || Table->GetRowStruct() != FICCouponRow::StaticStruct()) return;
    auto* State = PC->GetWorldState();
    auto* Inventory = PC->GetInventory();
    if (!State->FlushParticipants()) return;
    auto Next = State->ExportState();
    for (const auto& Entry:Table->GetRowMap())
    {
        const auto* Rule = reinterpret_cast<const FICCouponRow*>(Entry.Value);
        if (!Rule || !Rule->bEnabled || !Rule->Code.Equals(Code,ESearchCase::IgnoreCase)) continue;
        const FString Expiration = Rule->ExpiresAtUtc.TrimStartAndEnd();
        if (!Expiration.IsEmpty())
        {
            FDateTime ExpiresAt;
            if (!Expiration.EndsWith(TEXT("Z"), ESearchCase::CaseSensitive) ||
                !FDateTime::ParseIso8601(*Expiration, ExpiresAt))
            {
                Status(ICText::Get(TEXT("CouponInvalidExpiry")));
                return;
            }
            if (FDateTime::UtcNow() >= ExpiresAt)
            {
                Status(ICText::Get(TEXT("CouponExpired")));
                return;
            }
        }
        const FName ClaimKey(*(TEXT("Coupon.") + Entry.Key.ToString()));
        if (Next.ProgressionStages.Contains(ClaimKey))
        {
            Status(LOCTEXT("CouponUsed","이미 받은 쿠폰입니다."));
            return;
        }
        auto* Staging = NewObject<UICInventoryComponent>();
        Staging->BeginStaging(Inventory->GetDefinitions(),Next.Job);
        if (!Staging->ApplySnapshot(Next.Inventory)) return;
        for (const auto& Item:Rule->Items)
            if (Item.Count <= 0 || !Staging->AddItem(Item.ItemID,Item.Count,false))
            {
                Status(LOCTEXT("CouponNoRoom","가방에 공간이 부족합니다."));
                return;
            }
        Next.Inventory = Staging->GetSnapshot();
        if (Rule->Gold < 0 || int64(Next.Gold)+Rule->Gold > MAX_int32) return;
        Next.Gold += Rule->Gold;
        Next.ProgressionStages.Add(ClaimKey,1);
        if (State->CommitGameplayTransaction(Next,FGuid::NewGuid()))
        {
            Field->SetText(FText::GetEmpty());
            State->OnItemsReceived.Broadcast(Rule->Items);
            Status(LOCTEXT("CouponSuccess","쿠폰 보상을 지급했습니다."));
        }
        return;
    }
    Status(LOCTEXT("CouponNotFound","사용 가능한 쿠폰을 찾지 못했습니다."));
}
void UICSettingsWidget::SelectTab(int32 Index)
{
    ActiveTab=FMath::Clamp(Index,0,ICSettingsLayout::Tabs().Num()-1);
    if(auto* Tabs=Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("SettingsTabSwitcher"))))Tabs->SetActiveWidgetIndex(ActiveTab);
    if(auto* Hint=GetWidgetFromName(TEXT("TXT_SettingsKeys")))Hint->SetVisibility(ESlateVisibility::Collapsed);
    for(int32 I=0;I<ICSettingsLayout::Tabs().Num();++I)
        if(auto* Button=Cast<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_SettingsTab_%d"),I)))))
            PresentSettingsTab(Button,I==ActiveTab);
    OptionIndex=0;RefreshNavigation();
}
void UICSettingsWidget::Status(const FText& Value)
{if(auto* Label=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SettingsStatus"))))Label->SetText(Value);}
void UICSettingsWidget::RefreshDisplays()
{
    auto* Monitor=Cast<UComboBoxString>(GetWidgetFromName(TEXT("OPTION_Monitor")));
    auto* ResolutionChoice=Cast<UComboBoxString>(GetWidgetFromName(TEXT("OPTION_Resolution")));
    auto* HzChoice=Cast<UComboBoxString>(GetWidgetFromName(TEXT("OPTION_RefreshRate")));
    if(Monitor){Monitor->ClearOptions();for(const auto& Display:Displays)Monitor->AddOption(Display.Label);Monitor->SetSelectedIndex(MonitorIndex);Monitor->SetIsEnabled(Displays.Num()>1);}
    Resolutions.Reset();RefreshRates.Reset();
    if(Displays.IsValidIndex(MonitorIndex))
    {
        const auto& Display=Displays[MonitorIndex];
        const auto Modes=ICDisplaySettings::Modes(Display.Device);
        for(const auto& Mode:Modes)Resolutions.AddUnique(FIntPoint(Mode.Width,Mode.Height));
        if(Resolutions.IsEmpty())Resolutions.Add(FIntPoint(Display.Current.Width,Display.Current.Height));
        if(!Resolutions.Contains(Resolution))Resolution=FIntPoint(Display.Current.Width,Display.Current.Height);
        const FIntPoint Actual=WindowMode==0?Resolution:FIntPoint(Display.Current.Width,Display.Current.Height);
        for(const auto& Mode:Modes)if(Mode.Width==Actual.X&&Mode.Height==Actual.Y)RefreshRates.AddUnique(Mode.Hz);
        if(RefreshRates.IsEmpty())RefreshRates.Add(Display.Current.Hz);
        if(!RefreshRates.Contains(RefreshHz))RefreshHz=RefreshRates.Contains(Display.Current.Hz)?Display.Current.Hz:RefreshRates.Last();
    }
    if(ResolutionChoice)
    {
        ResolutionChoice->ClearOptions();for(const auto& Value:Resolutions)ResolutionChoice->AddOption(FString::Printf(TEXT("%d × %d"),Value.X,Value.Y));
        const FIntPoint Displayed=WindowMode==1&&Displays.IsValidIndex(MonitorIndex)?FIntPoint(Displays[MonitorIndex].Current.Width,Displays[MonitorIndex].Current.Height):Resolution;
        ResolutionChoice->SetSelectedIndex(Resolutions.IndexOfByKey(Displayed));ResolutionChoice->SetIsEnabled(WindowMode!=1);
    }
    if(HzChoice){HzChoice->ClearOptions();for(int32 Hz:RefreshRates)HzChoice->AddOption(FString::Printf(TEXT("%d Hz"),Hz));HzChoice->SetSelectedIndex(RefreshRates.IndexOfByKey(RefreshHz));HzChoice->SetIsEnabled(RefreshRates.Num()>1);}
}
void UICSettingsWidget::RefreshControls()
{
    TGuardValue<bool> Guard(bRefreshing,true);
    for(const auto& Spec:ICSettingsLayout::Specs())
    {
        const double Value=Spec.ID==TEXT("WindowMode")?WindowMode:Draft.FindRef(Spec.ID);
        auto* Control=GetWidgetFromName(FName(*(TEXT("OPTION_")+Spec.ID.ToString())));if(!Control)continue;
        if(auto* Slider=Cast<USlider>(Control))
        {
            Slider->SetValue(Value);
            if(auto* Label=Cast<UTextBlock>(GetWidgetFromName(FName(*(TEXT("VALUE_")+Spec.ID.ToString())))))
            {
                if(Spec.ID.ToString().EndsWith(TEXT("Volume"))||Spec.ID==TEXT("UIScale"))Label->SetText(FText::AsPercent(Value));
                else Label->SetText(FText::AsNumber(Value,&FNumberFormattingOptions().SetMaximumFractionalDigits(2)));
            }
        }
        if(auto* Check=Cast<UCheckBox>(Control))Check->SetIsChecked(Value!=0);
        if(auto* Choice=Cast<UComboBoxString>(Control);Choice&&!Spec.Choices.IsEmpty())
        {
            bool Rebuild=Choice->GetOptionCount()!=Spec.Choices.Num();
            for(int32 I=0;!Rebuild&&I<Spec.Choices.Num();++I)Rebuild=Choice->GetOptionAtIndex(I)!=ICLocalization::Localize(Spec.Choices[I]).ToString();
            if(Rebuild){Choice->ClearOptions();for(const auto& Text:Spec.Choices)Choice->AddOption(ICLocalization::Localize(Text).ToString());}
            Choice->SetSelectedIndex(Spec.Values.IndexOfByPredicate([&](double Candidate){return FMath::IsNearlyEqual(Candidate,Value,.01);}));
        }
    }
    if(auto* Help=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_ControllerHelp"))))Help->SetText(ICSettingsLayout::ControllerHelp(FMath::RoundToInt(Draft.FindRef(TEXT("GamepadLayout")))));
    RefreshDisplays();
    if(auto* AA=GetWidgetFromName(TEXT("OPTION_AntiAliasing")))AA->SetIsEnabled(Draft.FindRef(TEXT("AntiAliasingMethod"))!=0);
    for(const auto& Binding:KeyBindings)if(auto* Key=Cast<UInputKeySelector>(Binding->Control))
    {const FString* Override=DraftKeys.Find(Binding->KeyID);Key->SetSelectedKey(FInputChord(Override?FKey(**Override):Binding->DefaultKey));}
    for(const TCHAR* Name:{TEXT("BTN_KeepDisplay"),TEXT("BTN_RevertDisplay")})if(auto* Button=GetWidgetFromName(Name))if(auto* Parent=Button->GetParent())Parent->SetVisibility(bPreview?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    for(const TCHAR* Name:{TEXT("BTN_Apply"),TEXT("BTN_Reset")})if(auto* Button=GetWidgetFromName(Name))Button->SetIsEnabled(!bPreview);
    if (auto* Button = GetWidgetFromName(TEXT("BTN_Unstuck")))
    {
        const auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
        const bool bInPlay = PC && PC->bCreated && PC->GetPawn() && !PC->IsMainMenuLevel() && !PC->IsDead();
        if (auto* Frame = Button->GetParent()) Frame->SetVisibility(bInPlay && !bPreview ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    }
    if(auto* Body=GetWidgetFromName(TEXT("SettingsBody")))Body->SetIsEnabled(!bPreview);
    RefreshNavigation();
}
void UICSettingsWidget::ChangeOption(FName ID,double Value)
{
    if(bRefreshing||bPreview)return;
    const auto* Spec=ICSettingsLayout::Specs().FindByPredicate([&](const FICSettingSpec& S){return S.ID==ID;});
    if(Spec&&Spec->Control==EICSettingControl::Slider)Value=FMath::Clamp(FMath::GridSnap(Value,Spec->Step),Spec->Min,Spec->Max);
    Draft.Add(ID,Value);
    if(ID==TEXT("Quality")&&Value>=0)
    {for(const TCHAR* Quality:{TEXT("ViewDistance"),TEXT("Texture"),TEXT("Shadow"),TEXT("GlobalIllumination"),TEXT("Reflection"),TEXT("AntiAliasing"),TEXT("VisualEffect"),TEXT("PostProcessing"),TEXT("Foliage"),TEXT("Shading"),TEXT("Landscape")})Draft.Add(Quality,Value);}
    else if(ID==TEXT("ViewDistance")||ID==TEXT("Texture")||ID==TEXT("Shadow")||ID==TEXT("GlobalIllumination")||ID==TEXT("Reflection")||ID==TEXT("AntiAliasing")||ID==TEXT("VisualEffect")||ID==TEXT("PostProcessing")||ID==TEXT("Foliage")||ID==TEXT("Shading")||ID==TEXT("Landscape"))Draft.Add(TEXT("Quality"),-1);
    RefreshControls();Status(LOCTEXT("Changed","변경 사항이 있습니다. 적용 · 저장을 눌러 반영하세요."));
}
void UICSettingsWidget::ChangeChoice(FName ID,const FString& Value)
{
    if(bRefreshing||bPreview)return;
    auto* Choice=Cast<UComboBoxString>(GetWidgetFromName(FName(*(TEXT("OPTION_")+ID.ToString()))));if(!Choice)return;
    const int32 Index=Choice->FindOptionIndex(Value);
    if(ID==TEXT("Monitor")){MonitorIndex=Index;if(Displays.IsValidIndex(Index)){Resolution=FIntPoint(Displays[Index].Current.Width,Displays[Index].Current.Height);RefreshHz=Displays[Index].Current.Hz;}RefreshControls();}
    else if(ID==TEXT("Resolution")){if(Resolutions.IsValidIndex(Index))Resolution=Resolutions[Index];RefreshControls();}
    else if(ID==TEXT("RefreshRate")){if(RefreshRates.IsValidIndex(Index))RefreshHz=RefreshRates[Index];}
    else if(ID==TEXT("WindowMode")){WindowMode=Index;RefreshControls();}
    else if(const auto* Spec=ICSettingsLayout::Specs().FindByPredicate([&](const FICSettingSpec& S){return S.ID==ID;});Spec&&Spec->Values.IsValidIndex(Index))ChangeOption(ID,Spec->Values[Index]);
}
namespace
{
FText BindingName(AICPlayerController* PC,const UInputAction* Action,FKey Key)
{
    if(Action==PC->MoveAction)
    {
        if(Key==EKeys::W||Key==EKeys::Up)return LOCTEXT("Forward","이동 · 앞으로");
        if(Key==EKeys::S||Key==EKeys::Down)return LOCTEXT("Backward","이동 · 뒤로");
        if(Key==EKeys::A||Key==EKeys::Left)return LOCTEXT("Left","이동 · 왼쪽");
        return LOCTEXT("Right","이동 · 오른쪽");
    }
    for(const auto& Binding:PC->CommandActions)if(Binding.Action==Action)
    {
        switch(Binding.Command)
        {
#define IC_BINDING(Command,Label) case EICInputCommand::Command:return LOCTEXT(#Command,Label);
            IC_BINDING(Jump,"점프") IC_BINDING(Attack,"일반 공격") IC_BINDING(Dodge,"회피 / 질주")
            IC_BINDING(NextTarget,"대상 전환") IC_BINDING(ClearTarget,"대상 해제") IC_BINDING(Interact,"상호작용")
            IC_BINDING(Skill,"무기 스킬") IC_BINDING(Inventory,"인벤토리") IC_BINDING(Equipment,"장비")
            IC_BINDING(Quest,"퀘스트") IC_BINDING(Map,"지도") IC_BINDING(Party,"파티")
            IC_BINDING(Menu,"메뉴") IC_BINDING(Save,"저장") IC_BINDING(Load,"불러오기")
            IC_BINDING(Confirm,"확인") IC_BINDING(Stats,"능력치") IC_BINDING(Skills,"스킬")
            IC_BINDING(Codex,"도감") IC_BINDING(SwitchWeapon,"무기 전환") IC_BINDING(Settings,"설정")
            IC_BINDING(Fishing,"낚시") IC_BINDING(QuestFollow,"퀘스트 추적")
#undef IC_BINDING
            case EICInputCommand::CompanionSkill:return FText::Format(LOCTEXT("CompanionBinding","동료 스킬 {0}"),FText::AsNumber(Binding.Slot+1));
            case EICInputCommand::QuickSlot:return FText::Format(LOCTEXT("QuickBinding","퀵 슬롯 {0}"),FText::AsNumber(Binding.Slot+1));
            default:break;
        }
    }
    return LOCTEXT("GameBinding","게임 조작");
}
}
void UICSettingsWidget::BuildKeyBindings()
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());auto* List=Cast<UVerticalBox>(GetWidgetFromName(TEXT("LIST_KeyBindings")));
    if(!PC)if(auto* Type=LoadClass<AICPlayerController>(nullptr,TEXT("/Game/IsekaiClass/Core/GameFramework/BP_ICPlayerController.BP_ICPlayerController_C")))PC=Cast<AICPlayerController>(Type->GetDefaultObject());
    if(!PC||!PC->DefaultMappingContext||!List)return;
    List->ClearChildren();KeyBindings.Reset();
    for(const auto& Mapping:PC->DefaultMappingContext->GetMappings())
    {
        if(!Mapping.Action||Mapping.Key.IsGamepadKey()||Mapping.Key.IsAxis1D()||Mapping.Key.IsAxis2D()||Mapping.Key.IsAxis3D()||Mapping.Action==PC->LookAction)continue;
        bool Roll=false;for(const auto& Binding:PC->CommandActions)if(Binding.Action==Mapping.Action&&Binding.Command==EICInputCommand::Roll)Roll=true;
        if(Roll)continue;
        auto* Frame=ICWidgetTemplates::Create(this,TEXT("WBP_IC_KeyBindingRow"));if(!Frame)continue;
        List->AddChildToVerticalBox(Frame)->SetPadding(FMargin(0,0,22,10));
        auto* Label=CastChecked<UTextBlock>(Frame->GetWidgetFromName(TEXT("TXT_Label")));Label->SetText(BindingName(PC,Mapping.Action,Mapping.Key));
        auto* Selector=CastChecked<UInputKeySelector>(Frame->GetWidgetFromName(TEXT("SEL_Key")));
        Label->SetFont(ICFrontendLayout::StoryFont(18,true));
        auto KeyStyle=Selector->GetTextStyle();KeyStyle.SetFont(ICFrontendLayout::StoryFont(18,true));Selector->SetTextStyle(KeyStyle);
        auto* Binding=Bind(Selector,TEXT("Key"));Binding->KeyID=Mapping.Action->GetName()+TEXT(":")+Mapping.Key.GetFName().ToString();Binding->DefaultKey=Mapping.Key;
        Binding->Label=Label->GetText();
        Selector->SetIsEnabled(Mapping.Key!=EKeys::Escape);Selector->OnKeySelected.AddDynamic(Binding,&UICSettingBinding::KeyChanged);KeyBindings.Add(Binding);
    }
}
void UICSettingsWidget::ChangeKey(UICSettingBinding* Binding,FInputChord Value)
{
    if(bRefreshing||bPreview||!Value.Key.IsValid())return;
    if(Value.Key==EKeys::Escape||Value.Key.IsGamepadKey()||Value.Key.IsAxis1D()||Value.Key.IsAxis2D())
    {Status(LOCTEXT("ReservedKey","이 키는 사용할 수 없습니다. ESC는 메뉴 복귀용으로 유지됩니다."));RefreshControls();return;}
    const FString* Existing=DraftKeys.Find(Binding->KeyID);
    const FKey Previous=Existing?FKey(**Existing):Binding->DefaultKey;
    // Swapping conflicting bindings preserves access to both commands.
    for(const auto& Other:KeyBindings)if(Other.Get()!=Binding)
    {
        const FString* Saved=DraftKeys.Find(Other->KeyID);const FKey Current=Saved?FKey(**Saved):Other->DefaultKey;
        if(Current==Value.Key&&Other->DefaultKey!=Binding->DefaultKey)DraftKeys.Add(Other->KeyID,Previous.GetFName().ToString());
    }
    DraftKeys.Add(Binding->KeyID,Value.Key.GetFName().ToString());RefreshControls();Status(LOCTEXT("KeyChanged","키가 변경되었습니다. 중복 키는 기존 키와 교환됩니다. 적용 · 저장으로 반영하세요."));
}
void UICSettingsWidget::WriteDraft()
{
    auto* Settings=UICGameUserSettings::Get();Settings->WriteOption(TEXT("Quality"),Draft.FindRef(TEXT("Quality")));
    for(const auto& Pair:Draft)if(Pair.Key!=TEXT("Quality"))Settings->WriteOption(Pair.Key,Pair.Value);
    Settings->KeyOverrides=DraftKeys;Settings->SetFullscreenMode(EWindowMode::Type(WindowMode));Settings->SetScreenResolution(Resolution);
    Settings->MonitorDevice=Displays.IsValidIndex(MonitorIndex)?Displays[MonitorIndex].Device:FString();Settings->MonitorRefreshRate=RefreshHz;
    Settings->ValidateSettings();
}
void UICSettingsWidget::ApplyOptions()
{
    if(bPreview)return;
    auto* Settings=UICGameUserSettings::Get();
    const FString Device=Displays.IsValidIndex(MonitorIndex)?Displays[MonitorIndex].Device:BeforeMonitor;
    const bool DisplayChanged=WindowMode!=BeforeWindowMode||Resolution!=BeforeResolution||Device!=BeforeMonitor||RefreshHz!=BeforeHz;
    if(DisplayChanged&&GetWorld()&&GetWorld()->WorldType==EWorldType::PIE)
    {Status(LOCTEXT("PIEDisplay","모니터·화면 모드·주사율 변경은 독립 실행(Standalone)에서 적용하세요. 다른 옵션은 화면 설정을 유지하면 적용할 수 있습니다."));return;}
    OldDisplays=ICDisplaySettings::Monitors();
    if(DisplayChanged&&Displays.IsValidIndex(MonitorIndex))
    {
        const auto& Monitor=Displays[MonitorIndex];const auto Current=Monitor.Current;
        const FICDisplayMode Mode{WindowMode==0?Resolution.X:Current.Width,WindowMode==0?Resolution.Y:Current.Height,RefreshHz};
        FString Error;if(!ICDisplaySettings::Apply(Device,Mode,Error)){Status(FText::FromString(Error));return;}
        ICDisplaySettings::MoveGameWindow(Monitor);
    }
    WriteDraft();Settings->ApplyNonResolutionSettings();
    if(DisplayChanged)Settings->ApplyResolutionSettings(false);
    if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer())){Settings->ApplyRuntime(PC);PC->RefreshUserInputMapping();}
    if(DisplayChanged){bPreview=true;ConfirmDeadline=FPlatformTime::Seconds()+15;RefreshControls();}
    else SaveApplied();
}
void UICSettingsWidget::SaveApplied()
{
    auto* Settings=UICGameUserSettings::Get();Settings->ConfirmVideoMode();Settings->SaveSettings();bPreview=false;ReadCurrent();RefreshControls();Status(LOCTEXT("Saved","설정을 적용하고 저장했습니다."));
}
void UICSettingsWidget::KeepDisplay(){if(bPreview)SaveApplied();}
void UICSettingsWidget::RevertDisplay()
{
    if(!bPreview)return;bPreview=false;
    for(const auto& Display:OldDisplays){FString Error;ICDisplaySettings::Apply(Display.Device,Display.Current,Error);}
    auto* Settings=UICGameUserSettings::Get();
    for(const auto& Pair:Before)Settings->WriteOption(Pair.Key,Pair.Value);
    Settings->KeyOverrides=BeforeKeys;Settings->MonitorDevice=BeforeMonitor;Settings->MonitorRefreshRate=BeforeHz;
    Settings->SetFullscreenMode(EWindowMode::Type(BeforeWindowMode));Settings->SetScreenResolution(BeforeResolution);
    Settings->ApplyResolutionSettings(false);Settings->ApplyNonResolutionSettings();
    if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer())){Settings->ApplyRuntime(PC);PC->RefreshUserInputMapping();}
    const auto Monitors=ICDisplaySettings::Monitors();if(const auto* Previous=Monitors.FindByPredicate([&](const FICMonitor& M){return M.Device==BeforeMonitor;}))ICDisplaySettings::MoveGameWindow(*Previous);
    ReadCurrent();RefreshControls();Status(LOCTEXT("Reverted","화면 변경을 취소하고 이전 설정으로 돌아왔습니다."));
}
void UICSettingsWidget::ResetOptions()
{
    if(bPreview)return;
    auto* Defaults=NewObject<UICGameUserSettings>();Defaults->SetToDefaults();Defaults->SetOverallScalabilityLevel(2);Defaults->SetResolutionScaleValueEx(100);
    for(const auto& Spec:ICSettingsLayout::Specs())Draft.Add(Spec.ID,Defaults->ReadOption(Spec.ID));
    DraftKeys.Reset();RefreshControls();Status(LOCTEXT("Defaults","화면 모드와 해상도를 유지하고 옵션·키 설정을 기본값으로 되돌렸습니다. 적용 · 저장으로 반영하세요."));
}
void UICSettingsWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    if(bPreview)
    {
        const int32 Remaining=FMath::CeilToInt(ConfirmDeadline-FPlatformTime::Seconds());
        if(Remaining<=0)RevertDisplay();
        else Status(FText::Format(LOCTEXT("KeepCountdown","현재 화면 설정을 유지할까요? {0}초 후 이전 설정으로 돌아갑니다."),FText::AsNumber(Remaining)));
    }
}
void UICSettingsWidget::NativeDestruct(){if(bPreview)RevertDisplay();Super::NativeDestruct();}
void UICSettingsWidget::Close()
{
    if (auto* PC = Cast<AICPlayerController>(GetOwningPlayer())) PC->CloseSessionMenu();
}

bool UICSettingsWidget::HasUnappliedChanges() const
{
    const FString Monitor = Displays.IsValidIndex(MonitorIndex) ? Displays[MonitorIndex].Device : BeforeMonitor;
    if (bPreview || WindowMode != BeforeWindowMode || Resolution != BeforeResolution ||
        RefreshHz != BeforeHz || Monitor != BeforeMonitor || !DraftKeys.OrderIndependentCompareEqual(BeforeKeys)) return true;
    for (const auto& Pair : Draft)
        if (Pair.Key != TEXT("Quality") && !FMath::IsNearlyEqual(Pair.Value, Before.FindRef(Pair.Key))) return true;
    return false;
}

bool UICSettingsWidget::RequestClose()
{
    if (!HasUnappliedChanges()) return true;
    ShowDiscardConfirmation(true);
    return false;
}

void UICSettingsWidget::ShowDiscardConfirmation(bool bShow)
{
    bConfirmDiscard = bShow;
    if (auto* Dialog = GetWidgetFromName(TEXT("SettingsDiscardOverlay")))
        Dialog->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    for (const auto* Name : {TEXT("SettingsBackdrop"), TEXT("BTN_SettingsCloseX")})
        if (auto* Widget = GetWidgetFromName(Name)) Widget->SetIsEnabled(!bShow);
    if (auto* PC = GetOwningPlayer())
    {
        if (bShow)
        {
            if (auto* Cancel = GetWidgetFromName(TEXT("BTN_KeepEditingSettings"))) Cancel->SetUserFocus(PC);
        }
        else SetUserFocus(PC);
    }
}

void UICSettingsWidget::DiscardAndClose()
{
    if (!bConfirmDiscard) return;
    if (bPreview) RevertDisplay();
    ReadCurrent();
    ShowDiscardConfirmation(false);
    Close();
}

void UICSettingsWidget::KeepEditing()
{
    ShowDiscardConfirmation(false);
}

void UICSettingsWidget::OpenUnstuck()
{
    auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    if (bPreview || !PC || PC->Menu != TEXT("Settings") || !PC->bCreated || !PC->GetPawn() ||
        PC->IsMainMenuLevel() || PC->IsDead() || PC->bInEvent || (UnstuckScreen.IsValid() && UnstuckScreen->GetParent())) return;

    auto* LocalPlayer = GetOwningLocalPlayer();
    auto* UI = LocalPlayer ? LocalPlayer->GetSubsystem<UICUIManagerSubsystem>() : nullptr;
    if (!UI) return;
    if (auto* Screen = ICWidgetTemplates::Create<UICUnstuckWidget>(this, TEXT("WBP_IC_Unstuck")); Screen && UI->OpenScreen(Screen, true, 1050))
        UnstuckScreen = Screen;
}

FReply UICSettingsWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    if (bConfirmDiscard)
    {
        const FKey Key = UICGameUserSettings::MenuKey(Event.GetKey());
        if (Key == EKeys::Escape)
        {
            if (!Event.IsRepeat()) KeepEditing();
            return FReply::Handled();
        }
        if (Key == EKeys::Left || Key == EKeys::Right)
        {
            if (auto* Target = GetWidgetFromName(Key == EKeys::Left ? TEXT("BTN_DiscardSettings") : TEXT("BTN_KeepEditingSettings")))
                Target->SetUserFocus(GetOwningPlayer());
            return FReply::Handled();
        }
        if (Key == EKeys::Enter)
        {
            if (!Event.IsRepeat())
            {
                const auto* Discard = GetWidgetFromName(TEXT("BTN_DiscardSettings"));
                if (Discard && Discard->HasUserFocus(GetOwningPlayer())) DiscardAndClose();
                else KeepEditing();
            }
            return FReply::Handled();
        }
        return FReply::Handled();
    }
    for(const auto& Binding:KeyBindings)if(const auto* Key=Cast<UInputKeySelector>(Binding->Control);Key&&Key->GetIsSelectingKey())return Super::NativeOnPreviewKeyDown(Geometry,Event);
    if(Event.GetKey()==EKeys::Escape||UICGameUserSettings::IsGamepadBackKey(Event.GetKey())){if(!Event.IsRepeat())Close();return FReply::Handled();}
    if(const auto* Coupon=Cast<UEditableTextBox>(GetWidgetFromName(TEXT("Edit_Coupon")));Coupon&&(Coupon->HasKeyboardFocus()||Coupon->HasFocusedDescendants()))
        return Super::NativeOnPreviewKeyDown(Geometry,Event);
    if(const auto* PC=Cast<AICPlayerController>(GetOwningPlayer());PC&&PC->DefaultMappingContext)
        for(const auto& Mapping:PC->DefaultMappingContext->GetMappings())for(const auto& Binding:PC->CommandActions)
            if(Binding.Action==Mapping.Action&&Binding.Command==EICInputCommand::Settings)
            {
                const FString ID=Mapping.Action->GetName()+TEXT(":")+Mapping.Key.GetFName().ToString();
                const FString* Override=UICGameUserSettings::Get()->KeyOverrides.Find(ID);
                if(Event.GetKey()==(Override?FKey(**Override):Mapping.Key)){if(!Event.IsRepeat())Close();return FReply::Handled();}
            }
    if(HandleNavigationKey(Event.GetKey(),Event.IsRepeat()))return FReply::Handled();
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}

namespace
{
TArray<UButton*> SettingsFooter(UICSettingsWidget* Widget)
{
    TArray<UButton*> Out;
    for(const auto* Name:{TEXT("BTN_Reset"),TEXT("BTN_Apply"),TEXT("BTN_KeepDisplay"),TEXT("BTN_RevertDisplay"),TEXT("BTN_Unstuck"),TEXT("BTN_SettingsCloseX")})
        if(auto* Button=Cast<UButton>(Widget->GetWidgetFromName(Name));Button&&Button->IsVisible()&&Button->GetIsEnabled()&&(!Button->GetParent()||Button->GetParent()->IsVisible()))Out.Add(Button);
    return Out;
}
}
TArray<UWidget*> UICSettingsWidget::NavigationOptions() const
{
    TArray<UWidget*> Out;
    for(const auto& Spec:ICSettingsLayout::Specs())if(Spec.Tab==ActiveTab)
    {
        if(auto* Control=GetWidgetFromName(FName(*(TEXT("OPTION_")+Spec.ID.ToString())));Control&&Control->GetIsEnabled())Out.Add(Control);
        if(ActiveTab==ICSettingsLayout::Tabs().Num()-1&&Spec.ID==TEXT("LanguageIndex"))
            if(auto* Coupon=GetWidgetFromName(TEXT("BTN_CouponRow"));Coupon&&Coupon->GetIsEnabled())Out.Add(Coupon);
    }
    if(ActiveTab==1)for(const auto& Binding:KeyBindings)if(Binding->Control&&Binding->Control->GetIsEnabled())Out.Add(Binding->Control);
    return Out;
}
void UICSettingsWidget::SelectControl(UWidget* Control)
{
    if(bRefreshing||bPreview||!Control)return;const auto Options=NavigationOptions();const int32 Index=Options.IndexOfByKey(Control);
    if(Index==INDEX_NONE)return;NavigationArea=1;OptionIndex=Index;RefreshNavigation();
}
void UICSettingsWidget::RefreshNavigation()
{
    ICInputPresentation::SetHint(Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SettingsKeys"))),Cast<AICPlayerController>(GetOwningPlayer()),
        NSLOCTEXT("ICSettings","MouseKeyboardHelp","클릭으로 선택 / 변경   ·   W/S 이동   ·   A/D 변경   ·   F/Enter 선택   ·   Esc 뒤로"),
        NSLOCTEXT("ICSettings","GamepadHelp","LB/RB 분류   ·   ↑/↓ 이동   ·   ←/→ 변경   ·   {Accept} 선택   ·   {Back} 뒤로   ·   마우스 클릭 가능"));
    const auto Options=NavigationOptions();OptionIndex=FMath::Clamp(OptionIndex,0,FMath::Max(0,Options.Num()-1));
    UWidget* Selected=Options.IsValidIndex(OptionIndex)?Options[OptionIndex]:nullptr;
    const bool bCouponSelected=ActiveTab==ICSettingsLayout::Tabs().Num()-1&&NavigationArea==1&&Selected==GetWidgetFromName(TEXT("BTN_CouponRow"));
    for(const TCHAR* Name:{TEXT("Edit_Coupon"),TEXT("BTN_Coupon")})
        if(auto* Widget=GetWidgetFromName(Name))Widget->SetVisibility(bCouponSelected?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(auto* CouponRow=Cast<UButton>(GetWidgetFromName(TEXT("BTN_CouponRow"))))ICUITheme::SetSelected(CouponRow,bCouponSelected);
    if(bCouponSelected)
    {
        if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SelectedSetting"))))Text->SetText(LOCTEXT("CouponRedeem","쿠폰 입력"));
        if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SelectedSettingHelp"))))Text->SetText(LOCTEXT("CouponHint","쿠폰 코드"));
    }
    for(const auto& Spec:ICSettingsLayout::Specs())
    {
        auto* Control=GetWidgetFromName(FName(*(TEXT("OPTION_")+Spec.ID.ToString())));
        const bool Active=NavigationArea==1&&Selected==Control;
        if(auto* Row=Cast<UBorder>(GetWidgetFromName(FName(*(TEXT("ROW_")+Spec.ID.ToString())))))
            Row->SetBrushColor(Active?FLinearColor(1.f,.91f,.72f,1.f):FLinearColor(.90f,.88f,.91f,.95f));
        if(Selected==Control)
        {
            if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SelectedSetting"))))Text->SetText(Spec.Label);
            if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SelectedSettingHelp"))))Text->SetText(Spec.Help);
        }
    }
    for(int32 I=0;I<ICSettingsLayout::Tabs().Num();++I)
        PresentSettingsTab(Cast<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_SettingsTab_%d"),I)))),I==ActiveTab);
    for(int32 I=0;I<KeyBindings.Num();++I)
    {
        const bool Active=NavigationArea==1&&Selected==KeyBindings[I]->Control;
        if(auto* Row=Cast<UBorder>(GetWidgetFromName(FName(*FString::Printf(TEXT("KeyRow_%d"),I)))))
            Row->SetBrushColor(Active?FLinearColor(1.f,.91f,.72f,1.f):FLinearColor(.80f,.82f,.91f,.88f));
        if(Selected==KeyBindings[I]->Control)
        {
            if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SelectedSetting"))))Text->SetText(KeyBindings[I]->Label);
            if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SelectedSettingHelp"))))Text->SetText(NSLOCTEXT("ICSettings","KeyHelp","F로 선택한 뒤 새 키를 누르세요. ESC로 취소할 수 있습니다. 다른 조작과 중복되면 두 키를 서로 바꿉니다."));
        }
    }
    const auto Actions=SettingsFooter(this);FooterIndex=FMath::Clamp(FooterIndex,0,FMath::Max(0,Actions.Num()-1));
    for(int32 I=0;I<Actions.Num();++I)ICUITheme::SetSelected(Actions[I],NavigationArea==2&&I==FooterIndex);
}
void UICSettingsWidget::AdjustSelected(int32 Direction)
{
    const auto Options=NavigationOptions();if(!Options.IsValidIndex(OptionIndex))return;
    auto* Control=Options[OptionIndex];const FString Name=Control->GetName();
    const FName ID(*Name.RightChop(7));
    if(auto* Check=Cast<UCheckBox>(Control))ChangeOption(ID,Direction==0?!Check->IsChecked():Direction>0);
    else if(auto* Slider=Cast<USlider>(Control))ChangeOption(ID,Slider->GetValue()+(Direction==0?1:Direction)*Slider->GetStepSize());
    else if(auto* Choice=Cast<UComboBoxString>(Control);Choice&&Choice->GetOptionCount()>0)
    {
        const int32 Index=(Choice->GetSelectedIndex()+(Direction<0?-1:1)+Choice->GetOptionCount())%Choice->GetOptionCount();
        const FString Value=Choice->GetOptionAtIndex(Index);Choice->SetSelectedIndex(Index);ChangeChoice(ID,Value);
    }
    else if(auto* Selector=Cast<UInputKeySelector>(Control);Selector&&Direction==0)
    {PendingKeySelector=Selector;}
    else if(Control==GetWidgetFromName(TEXT("BTN_CouponRow"))&&Direction==0)
    {if(auto* Coupon=GetWidgetFromName(TEXT("Edit_Coupon"));Coupon&&Coupon->IsVisible())Coupon->SetKeyboardFocus();}
    RefreshNavigation();
}
bool UICSettingsWidget::HandleNavigationKey(FKey Raw,bool Repeat)
{
    if(Raw==EKeys::Gamepad_LeftShoulder||Raw==EKeys::Gamepad_RightShoulder)
    {
        if(!bPreview&&!Repeat)SelectTab((ActiveTab+(Raw==EKeys::Gamepad_RightShoulder?1:ICSettingsLayout::Tabs().Num()-1))%ICSettingsLayout::Tabs().Num());
        return true;
    }
    const FKey Key=UICGameUserSettings::MenuKey(Raw);
    const bool Up=Key==EKeys::W||Key==EKeys::Up,Down=Key==EKeys::S||Key==EKeys::Down;
    const bool Left=Key==EKeys::A||Key==EKeys::Left,Right=Key==EKeys::D||Key==EKeys::Right;
    const bool Accept=Key==EKeys::Enter||Key==EKeys::SpaceBar;
    if(!Up&&!Down&&!Left&&!Right&&!Accept&&Key!=EKeys::Tab)return false;
    if(bPreview)NavigationArea=2;
    if(Key==EKeys::Tab){NavigationArea=(NavigationArea+1)%3;RefreshNavigation();return true;}
    const auto Options=NavigationOptions();
    if(NavigationArea==0)
    {
        if((Left||Right)&&!Repeat)SelectTab((ActiveTab+(Right?1:ICSettingsLayout::Tabs().Num()-1))%ICSettingsLayout::Tabs().Num());
        if(Down||Accept){NavigationArea=1;OptionIndex=0;}
    }
    else if(NavigationArea==1)
    {
        if(Up){if(OptionIndex==0)NavigationArea=0;else --OptionIndex;}
        if(Down){if(OptionIndex+1>=Options.Num())NavigationArea=2;else ++OptionIndex;}
        if(Left||Right)AdjustSelected(Right?1:-1);
        if(Accept&&!Repeat)AdjustSelected(0);
        if(Options.IsValidIndex(OptionIndex))if(auto* Scroll=Cast<UScrollBox>(GetWidgetFromName(FName(*FString::Printf(TEXT("SettingsScroll_%d"),ActiveTab)))))Scroll->ScrollWidgetIntoView(Options[OptionIndex],true);
    }
    else
    {
        const auto Actions=SettingsFooter(this);
        if(Up&&!bPreview)NavigationArea=1;
        if(Left||Right)FooterIndex=FMath::Clamp(FooterIndex+(Right?1:-1),0,FMath::Max(0,Actions.Num()-1));
        if(Accept&&!Repeat&&Actions.IsValidIndex(FooterIndex))Actions[FooterIndex]->OnClicked.Broadcast();
    }
    RefreshNavigation();return true;
}
FReply UICSettingsWidget::NativeOnKeyUp(const FGeometry& Geometry,const FKeyEvent& Event)
{
    if(PendingKeySelector&&(UICGameUserSettings::MenuKey(Event.GetKey())==EKeys::Enter||Event.GetKey()==EKeys::SpaceBar))
    {
        auto* Selector=PendingKeySelector.Get();PendingKeySelector=nullptr;
        // Begin capture after releasing the confirm key, so it cannot bind F/G by accident.
        if(GetOwningPlayer())Selector->SetUserFocus(GetOwningPlayer());
        if(auto Slate=Selector->GetCachedWidget();Slate.IsValid())
        {
            Slate->OnKeyDown(Selector->GetCachedGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),Event.GetUserIndex(),false,0,0));
            Slate->OnKeyUp(Selector->GetCachedGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),Event.GetUserIndex(),false,0,0));
        }
        return FReply::Handled();
    }
    return Super::NativeOnKeyUp(Geometry,Event);
}

#undef LOCTEXT_NAMESPACE
