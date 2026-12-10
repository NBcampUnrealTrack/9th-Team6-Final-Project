#include "UI/Settings/ICSettingsLayout.h"
#include "Components/EditableTextBox.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/InputKeySelector.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Components/BorderSlot.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Spacer.h"
#include "Engine/Texture2D.h"
#include "UI/Framework/ICUITheme.h"
#define LOCTEXT_NAMESPACE "ICSettings"

FText ICSettingsLayout::ControllerHelp(int32 Layout)
{
    if(Layout==1)return LOCTEXT("ControllerHelpXbox","L스틱 이동 · R스틱 시점 · RT 공격 · LT 달리기/회피 · RB 무기 변경 · LB 대상 지정\nX 상호작용/낚시 · A 점프/확인 · B 뒤로 · Start 메뉴 · View 인벤토리\nLT + X/Y/B/A: Q/E/R/T 스킬 · 십자키: 퀵슬롯 · 대상 선택 중 L스틱: 파티원 선택");
    return LOCTEXT("ControllerHelpNintendo","L스틱 이동 · R스틱 시점 · ZR 공격 · ZL 달리기/회피 · R 무기 변경 · L 대상 지정\nX 상호작용/낚시 · A 점프/확인 · B 뒤로 · + 메뉴 · - 인벤토리\nZL + X/Y/B/A: Q/E/R/T 스킬 · 십자키: 퀵슬롯 · 대상 선택 중 L스틱: 파티원 선택");
}

const TArray<FText>& ICSettingsLayout::Tabs()
{
    static const TArray<FText> Values={LOCTEXT("TabCombat","전투"),LOCTEXT("TabControls","조작 · 키 설정"),LOCTEXT("TabGraphics","그래픽 · 화면"),LOCTEXT("TabAudio","오디오"),LOCTEXT("TabOther","언어 · 기타")};return Values;
}
const TArray<FICSettingSpec>& ICSettingsLayout::Specs()
{
    static const TArray<FICSettingSpec> Result=[]()
    {
        TArray<FICSettingSpec> Out;
        auto Toggle=[&](FName ID,int32 Tab,FText Label,FText Help){Out.Add({ID,Tab,Label,Help,EICSettingControl::Toggle});};
        auto Slider=[&](FName ID,int32 Tab,FText Label,FText Help,double Min,double Max,double Step){Out.Add({ID,Tab,Label,Help,EICSettingControl::Slider,Min,Max,Step});};
        auto Choice=[&](FName ID,int32 Tab,FText Label,FText Help,TArray<FText> Names,TArray<double> Values){FICSettingSpec Spec{ID,Tab,Label,Help,EICSettingControl::Choice};Spec.Choices=MoveTemp(Names);Spec.Values=MoveTemp(Values);Out.Add(MoveTemp(Spec));};
        Toggle(TEXT("bAutoSelectTarget"),0,LOCTEXT("AutoTarget","공격 시 대상 자동 선택"),LOCTEXT("AutoTargetHelp","대상이 없을 때 카메라 앞의 적을 선택합니다. 끄면 바라보는 방향으로 자유롭게 공격합니다."));
        Toggle(TEXT("bCombatFacing"),0,LOCTEXT("CombatFacing","전투 중 조준 방향 유지"),LOCTEXT("CombatFacingHelp","전투 이동 중 근접 무기는 선택한 적, 원거리 무기는 화면 중앙을 바라봅니다. 끄면 이동 방향으로 회전합니다."));
        Toggle(TEXT("bProjectileAimAssist"),0,LOCTEXT("AimAssist","조준점 거리 보정"),LOCTEXT("AimAssistHelp","화면 중앙의 적이나 장애물까지 거리를 계산해 손과 카메라의 위치 차이를 보정합니다. 끄면 최대 사거리의 화면 중앙을 조준합니다."));
        Toggle(TEXT("bDamageNumbers"),0,LOCTEXT("DamageNumbers","피해량 숫자 표시"),LOCTEXT("DamageNumbersHelp","플레이어와 적에게 가한 피해량을 화면에 표시합니다."));
        Toggle(TEXT("bEnemyHealthBars"),0,LOCTEXT("EnemyHealth","적 체력 막대 표시"),LOCTEXT("EnemyHealthHelp","몬스터 머리 위 체력 막대를 표시합니다."));
        Slider(TEXT("CameraSensitivity"),1,LOCTEXT("Sensitivity","마우스 감도"),LOCTEXT("SensitivityHelp","마우스의 수평·수직 카메라 회전 속도입니다."),.1,3,.05);
        Toggle(TEXT("bInvertCameraX"),1,LOCTEXT("InvertX","카메라 좌우 반전"),LOCTEXT("InvertXHelp","마우스의 수평 회전 방향을 반대로 바꿉니다."));
        Toggle(TEXT("bInvertCameraY"),1,LOCTEXT("InvertY","카메라 상하 반전"),LOCTEXT("InvertYHelp","마우스의 수직 회전 방향을 반대로 바꿉니다."));
        Slider(TEXT("CameraFOV"),1,LOCTEXT("FOV","시야각"),LOCTEXT("FOVHelp","플레이어 카메라의 시야각입니다. 넓을수록 주변이 더 많이 보입니다."),60,110,1);
        Slider(TEXT("CameraZoomStep"),1,LOCTEXT("ZoomStep","휠 확대·축소 속도"),LOCTEXT("ZoomStepHelp","마우스 휠 한 칸으로 변경하는 카메라 거리입니다."),10,100,5);
        Choice(TEXT("Monitor"),2,LOCTEXT("Monitor","화면 / 모니터"),LOCTEXT("MonitorHelp","연결된 디스플레이 중 게임을 표시할 화면을 선택합니다."),{},{});
        Choice(TEXT("WindowMode"),2,LOCTEXT("DisplayMode","디스플레이 모드"),LOCTEXT("DisplayModeHelp","전체 화면, 전체 창, 창 모드를 선택합니다. 전체 창은 바탕 화면 해상도를 사용합니다."),{LOCTEXT("Fullscreen","전체 화면"),LOCTEXT("Borderless","전체 창"),LOCTEXT("Windowed","창 모드")},{0,1,2});
        Choice(TEXT("Resolution"),2,LOCTEXT("Resolution","해상도"),LOCTEXT("ResolutionHelp","선택한 모니터가 지원하는 해상도입니다. 전체 창 모드에서는 변경할 수 없습니다."),{},{});
        Choice(TEXT("RefreshRate"),2,LOCTEXT("RefreshRate","화면 주사율"),LOCTEXT("RefreshRateHelp","모니터의 실제 주사율(Hz)입니다. 프레임 제한과 별개이며 15초 내 유지 확인이 필요합니다."),{},{});
        Toggle(TEXT("VSync"),2,LOCTEXT("VSync","수직 동기화"),LOCTEXT("VSyncHelp","화면 찢어짐을 줄입니다. 모니터 주사율에 따라 프레임이 제한될 수 있습니다."));
        Choice(TEXT("FrameLimit"),2,LOCTEXT("FrameLimit","최대 프레임"),LOCTEXT("FrameLimitHelp","게임 렌더링의 초당 프레임 상한입니다. 실제 모니터 주사율은 변경하지 않습니다."),{LOCTEXT("Unlimited","제한 없음"),FText::AsNumber(30),FText::AsNumber(60),FText::AsNumber(90),FText::AsNumber(120),FText::AsNumber(144),FText::AsNumber(165),FText::AsNumber(180),FText::AsNumber(240),FText::AsNumber(360)},{0,30,60,90,120,144,165,180,240,360});
        const TArray<FText> Quality={LOCTEXT("Low","낮음"),LOCTEXT("Medium","보통"),LOCTEXT("High","높음"),LOCTEXT("Epic","매우 높음")};
        auto Presets=Quality;Presets.Add(LOCTEXT("Custom","사용자 지정"));
        Choice(TEXT("Quality"),2,LOCTEXT("Quality","그래픽 프리셋"),LOCTEXT("QualityHelp","아래 세부 품질을 한 번에 변경합니다. 개별 변경 시 사용자 지정으로 표시됩니다."),Presets,{0,1,2,3,-1});
        Slider(TEXT("ResolutionScale"),2,LOCTEXT("ResolutionScale","렌더링 비율 (%)"),LOCTEXT("ResolutionScaleHelp","3D 화면의 내부 해상도 비율입니다. 낮추면 성능이 개선되고 화면이 흐려집니다. UI 해상도는 유지됩니다."),50,100,1);
        Toggle(TEXT("DynamicResolution"),2,LOCTEXT("DynamicResolution","동적 해상도"),LOCTEXT("DynamicResolutionHelp","엔진과 그래픽 장치가 지원할 때 부하에 따라 내부 렌더링 해상도를 조절합니다."));
        Choice(TEXT("ViewDistance"),2,LOCTEXT("ViewDistance","시야 거리"),LOCTEXT("ViewDistanceHelp","멀리 있는 물체의 표시 거리입니다."),Quality,{0,1,2,3});
        Choice(TEXT("Texture"),2,LOCTEXT("Texture","텍스처 품질"),LOCTEXT("TextureHelp","표면 이미지의 선명도와 그래픽 메모리 사용량입니다."),Quality,{0,1,2,3});
        Choice(TEXT("Shadow"),2,LOCTEXT("Shadow","그림자 품질"),LOCTEXT("ShadowHelp","그림자 해상도와 표시 거리입니다."),Quality,{0,1,2,3});
        Choice(TEXT("GlobalIllumination"),2,LOCTEXT("GI","간접 조명 품질"),LOCTEXT("GIHelp","주변에서 반사되어 들어오는 빛의 품질입니다. 높은 단계는 성능에 영향을 줍니다."),Quality,{0,1,2,3});
        Choice(TEXT("Reflection"),2,LOCTEXT("Reflection","반사 품질"),LOCTEXT("ReflectionHelp","물과 금속 등 반사 표면의 품질입니다."),Quality,{0,1,2,3});
        Choice(TEXT("AntiAliasing"),2,LOCTEXT("AAQuality","안티앨리어싱 품질"),LOCTEXT("AAQualityHelp","물체 가장자리의 계단 현상을 줄이는 품질입니다."),Quality,{0,1,2,3});
        Choice(TEXT("AntiAliasingMethod"),2,LOCTEXT("AAMethod","안티앨리어싱 방식"),LOCTEXT("AAMethodHelp","TSR은 낮은 내부 해상도를 복원합니다. TAA는 시간 기반 보정, FXAA는 가벼운 화면 후처리입니다."),{LOCTEXT("Off","끄기"),FText::FromString(TEXT("FXAA")),FText::FromString(TEXT("TAA")),FText::FromString(TEXT("TSR"))},{0,1,2,4});
        Choice(TEXT("VisualEffect"),2,LOCTEXT("Effects","이펙트 품질"),LOCTEXT("EffectsHelp","파티클과 전투 효과의 세부 품질입니다."),Quality,{0,1,2,3});
        Choice(TEXT("PostProcessing"),2,LOCTEXT("PostProcessing","후처리 품질"),LOCTEXT("PostProcessingHelp","화면 보정과 피사계 심도 등 후처리 품질입니다."),Quality,{0,1,2,3});
        Choice(TEXT("Foliage"),2,LOCTEXT("Foliage","풀 · 수목 품질"),LOCTEXT("FoliageHelp","풀과 식생의 표시 밀도 및 거리입니다."),Quality,{0,1,2,3});
        Choice(TEXT("Shading"),2,LOCTEXT("Shading","셰이딩 품질"),LOCTEXT("ShadingHelp","표면 재질과 조명의 세부 표현입니다."),Quality,{0,1,2,3});
        Choice(TEXT("Landscape"),2,LOCTEXT("Landscape","지형 품질"),LOCTEXT("LandscapeHelp","지형의 세부 표현과 품질입니다."),Quality,{0,1,2,3});
        Toggle(TEXT("bMotionBlur"),2,LOCTEXT("MotionBlur","모션 블러"),LOCTEXT("MotionBlurHelp","빠르게 움직일 때의 잔상 효과입니다."));
        Toggle(TEXT("bBloom"),2,LOCTEXT("Bloom","빛 번짐"),LOCTEXT("BloomHelp","밝은 조명과 공격 이펙트의 빛 번짐 효과입니다."));
        Toggle(TEXT("bDepthOfField"),2,LOCTEXT("DOF","피사계 심도"),LOCTEXT("DOFHelp","초점 밖 영역의 흐림 효과를 허용합니다."));
        Toggle(TEXT("bAmbientOcclusion"),2,LOCTEXT("AO","주변광 차폐"),LOCTEXT("AOHelp","물체가 접하는 구석의 입체감을 강조합니다."));
        Slider(TEXT("DisplayGamma"),2,LOCTEXT("Gamma","화면 밝기 (감마)"),LOCTEXT("GammaHelp","게임 화면의 중간 밝기를 조절합니다."),1.8,2.6,.05);
        Slider(TEXT("MasterVolume"),3,LOCTEXT("MasterVolume","전체 음량"),LOCTEXT("MasterVolumeHelp","모든 소리의 전체 음량입니다."),0,1,.01);
        Slider(TEXT("MusicVolume"),3,LOCTEXT("MusicVolume","배경 음악"),LOCTEXT("MusicVolumeHelp","배경 음악 사운드 클래스의 음량입니다."),0,1,.01);
        Slider(TEXT("EffectsVolume"),3,LOCTEXT("EffectsVolume","효과음"),LOCTEXT("EffectsVolumeHelp","공격, 피격, 채집 등 게임 효과음의 음량입니다."),0,1,.01);
        Slider(TEXT("AmbientVolume"),3,LOCTEXT("AmbientVolume","환경음"),LOCTEXT("AmbientVolumeHelp","바람, 물소리 등 환경 사운드의 음량입니다."),0,1,.01);
        Slider(TEXT("VoiceVolume"),3,LOCTEXT("VoiceVolume","음성"),LOCTEXT("VoiceVolumeHelp","음성 사운드 클래스의 음량입니다."),0,1,.01);
        Slider(TEXT("UIVolume"),3,LOCTEXT("UIVolume","UI 효과음"),LOCTEXT("UIVolumeHelp","메뉴 선택과 버튼 사운드의 음량입니다."),0,1,.01);
        Toggle(TEXT("bMuteUnfocused"),3,LOCTEXT("MuteUnfocused","백그라운드에서 음소거"),LOCTEXT("MuteUnfocusedHelp","다른 창으로 전환하면 게임 소리를 끕니다."));
        Choice(TEXT("LanguageIndex"),4,LOCTEXT("Language","언어"),LOCTEXT("LanguageHelp","한국어, 영어, 일본어 표시를 전환합니다."),
            {FText::AsCultureInvariant(TEXT("한국어")),FText::AsCultureInvariant(TEXT("English")),FText::AsCultureInvariant(TEXT("日本語"))},{0,1,2});
        Slider(TEXT("UIScale"),4,LOCTEXT("UIScale","HUD · 메뉴 글자 크기"),LOCTEXT("UIScaleHelp","HUD와 메뉴 안내 문구를 75%~130% 크기로 조절합니다."),.75,1.3,.05);
        Toggle(TEXT("bShowFPS"),4,LOCTEXT("FPS","FPS 표시"),LOCTEXT("FPSHelp","현재 렌더링 프레임 수를 표시합니다."));
        Choice(TEXT("InputDeviceMode"),1,LOCTEXT("InputDevice","조작 장치 표시"),LOCTEXT("InputDeviceHelp","자동 전환 또는 키보드/컨트롤러 안내를 선택합니다."),{LOCTEXT("AutoInput","자동"),LOCTEXT("KeyboardMouse","키보드 / 마우스"),LOCTEXT("GamepadInput","컨트롤러")},{0,1,2});
        Choice(TEXT("GamepadLayout"),1,LOCTEXT("GamepadLayout","컨트롤러 버튼 배치"),LOCTEXT("GamepadLayoutHelpXbox","기본 Xbox 배치 또는 Nintendo 배치를 선택합니다."),{FText::FromString(TEXT("Xbox")),FText::FromString(TEXT("Nintendo"))},{1,0});
        return Out;
    }();return Result;
}

namespace
{
UTextBlock* SettingsText(UWidgetTree* Tree,FName Name,FText Text,int32 FontSize,FLinearColor Color=FLinearColor(.91f,.93f,.96f))
{
    auto* Label=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);Label->SetText(Text);Label->SetFont(ICFrontendLayout::StoryFont(FontSize,true));Label->SetColorAndOpacity(Color);Label->SetAutoWrapText(true);return Label;
}
UButton* SettingsButton(UWidgetTree* Tree,FName Name,FText Text,bool bTab=false)
{
    auto* Button=Tree->ConstructWidget<UButton>(UButton::StaticClass(),Name);
    auto Style=Button->GetStyle();
    if(auto* Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorButton.T_IC_WatercolorButton")))
    {
        for(auto* Brush:{&Style.Normal,&Style.Hovered,&Style.Pressed,&Style.Disabled})
        {Brush->SetResourceObject(Texture);Brush->DrawAs=ESlateBrushDrawType::Image;}
        Style.Normal.TintColor=bTab?FLinearColor(.10f,.14f,.36f,1):FLinearColor(.72f,.74f,.88f,1);Style.Hovered.TintColor=FLinearColor(1,1,1,1);
        Style.Pressed.TintColor=FLinearColor(.92f,.86f,.72f,1);Style.Disabled.TintColor=FLinearColor(.65f,.65f,.7f,.6f);
        Button->SetStyle(Style);
    }
    auto* Label=SettingsText(Tree,FName(*(Name.ToString()+TEXT("_Label"))),Text,18,bTab?FLinearColor(.99f,.97f,.93f):FLinearColor(.003f,.006f,.025f));Label->SetAutoWrapText(false);Button->AddChild(Label);return Button;
}
}
void ICSettingsLayout::Build(UWidgetTree* Tree)
{
    auto* Back=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("SettingsBackdrop"));
    if(auto* Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_SettingsScenery.T_IC_SettingsScenery")))
    {FSlateBrush Brush;Brush.SetResourceObject(Texture);Brush.DrawAs=ESlateBrushDrawType::Image;Back->SetBrush(Brush);Back->SetBrushColor(FLinearColor(.65f,.70f,.85f,1.f));}
    else Back->SetBrushColor(FLinearColor(.24f,.25f,.31f,.97f));
    Back->SetPadding(FMargin(52,34));Tree->RootWidget=Back;
    auto* Scale=Tree->ConstructWidget<UScaleBox>();Scale->SetStretch(EStretch::ScaleToFit);Scale->SetStretchDirection(EStretchDirection::DownOnly);Back->SetContent(Scale);
    auto* Size=Tree->ConstructWidget<USizeBox>();Size->SetWidthOverride(1450);Size->SetHeightOverride(750);
    auto* ScaleSlot=CastChecked<UScaleBoxSlot>(Scale->SetContent(Size));ScaleSlot->SetHorizontalAlignment(HAlign_Center);ScaleSlot->SetVerticalAlignment(VAlign_Center);
    auto* Frame=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("WatercolorSettingsFrame"));
    if(auto* Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorSettings.T_IC_WatercolorSettings")))
    {FSlateBrush Brush;Brush.SetResourceObject(Texture);Brush.DrawAs=ESlateBrushDrawType::Image;Frame->SetBrush(Brush);Frame->SetBrushColor(FLinearColor(.52f,.57f,.80f,1.f));}
    Frame->SetPadding(FMargin(65,48,65,45));Size->SetContent(Frame);
    auto* Main=Tree->ConstructWidget<UVerticalBox>();Frame->SetContent(Main);
    Main->AddChildToVerticalBox(SettingsText(Tree,TEXT("TXT_SettingsTitle"),LOCTEXT("Settings","설정"),38,FLinearColor(1.f,.98f,.92f)))->SetPadding(FMargin(0,0,0,10));
    Main->AddChildToVerticalBox(SettingsText(Tree,TEXT("TXT_SettingsDescription"),LOCTEXT("Description","당신의 모험에 맞춰 플레이 환경을 조정하세요."),18,FLinearColor(.98f,.97f,.99f)))->SetPadding(FMargin(0,0,0,24));
    auto* Nav=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("SettingsCategories"));Main->AddChildToVerticalBox(Nav)->SetPadding(FMargin(0,0,0,24));
    for(int32 I=0;I<Tabs().Num();++I)
    {
        auto* Height=Tree->ConstructWidget<USizeBox>();Height->SetHeightOverride(58);
        Height->SetContent(SettingsButton(Tree,FName(*FString::Printf(TEXT("BTN_SettingsTab_%d"),I)),Tabs()[I],true));
        auto* TabSlot=Nav->AddChildToHorizontalBox(Height);TabSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));TabSlot->SetPadding(FMargin(0,0,8,0));
    }
    auto* Body=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("SettingsBody"));Main->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* ListPanel=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("SettingsListPanel"));ListPanel->SetBrush(ICUITheme::PanelBrush());ListPanel->SetBrushColor(FLinearColor(.94f,.92f,.94f,.96f));ListPanel->SetPadding(FMargin(14));
    Body->AddChildToHorizontalBox(ListPanel)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Switcher=Tree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(),TEXT("SettingsTabSwitcher"));ListPanel->SetContent(Switcher);
    for(int32 Tab=0;Tab<Tabs().Num();++Tab)
    {
        auto* Scroll=Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),FName(*FString::Printf(TEXT("SettingsScroll_%d"),Tab)));
        Scroll->SetScrollbarThickness(FVector2D(3,3));Switcher->AddChild(Scroll);
        auto* Content=Tree->ConstructWidget<UVerticalBox>();Scroll->AddChild(Content);
        for(const auto& Spec:Specs())if(Spec.Tab==Tab)
        {
            auto* Card=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),FName(*(TEXT("ROW_")+Spec.ID.ToString())));
            Card->SetBrush(ICUITheme::PanelBrush());Card->SetBrushColor(FLinearColor(.90f,.88f,.91f,.95f));Card->SetPadding(FMargin(18,10));
            Content->AddChildToVerticalBox(Card)->SetPadding(FMargin(0,0,22,10));
            auto* Line=Tree->ConstructWidget<UHorizontalBox>();Card->SetContent(Line);
            auto* Caption=SettingsText(Tree,NAME_None,Spec.Label,20,FLinearColor(.003f,.006f,.025f));Line->AddChildToHorizontalBox(Caption)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
            auto* ControlSize=Tree->ConstructWidget<USizeBox>();ControlSize->SetWidthOverride(270);auto* Placement=Line->AddChildToHorizontalBox(ControlSize);Placement->SetVerticalAlignment(VAlign_Center);Placement->SetPadding(FMargin(18,0,0,0));
            const FName ControlName(*(FString(TEXT("OPTION_"))+Spec.ID.ToString()));
            if(Spec.Control==EICSettingControl::Toggle)
            {auto* Check=Tree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(),ControlName);ControlSize->SetContent(Check);}
            else if(Spec.Control==EICSettingControl::Choice)
            {
                auto* Choice=Tree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(),ControlName);Choice->SetEnableGamepadNavigationMode(true);
                PRAGMA_DISABLE_DEPRECATION_WARNINGS
                Choice->Font=ICFrontendLayout::StoryFont(18,true);
                PRAGMA_ENABLE_DEPRECATION_WARNINGS
                for(const auto& Option:Spec.Choices)Choice->AddOption(Option.ToString());ControlSize->SetContent(Choice);
            }
            else
            {
                auto* Controls=Tree->ConstructWidget<UHorizontalBox>();ControlSize->SetContent(Controls);
                auto* Slider=Tree->ConstructWidget<USlider>(USlider::StaticClass(),ControlName);Slider->SetMinValue(Spec.Min);Slider->SetMaxValue(Spec.Max);Slider->SetStepSize(Spec.Step);
                Slider->SetSliderBarColor(FLinearColor(.10f,.18f,.32f));Slider->SetSliderHandleColor(FLinearColor(.12f,.25f,.52f));Slider->RequiresControllerLock=false;
                Controls->AddChildToHorizontalBox(Slider)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
                auto* ValueSize=Tree->ConstructWidget<USizeBox>();ValueSize->SetWidthOverride(78);Controls->AddChildToHorizontalBox(ValueSize)->SetPadding(FMargin(16,0,0,0));
                ValueSize->SetContent(SettingsText(Tree,FName(*(TEXT("VALUE_")+Spec.ID.ToString())),FText::GetEmpty(),18,FLinearColor(.003f,.006f,.025f)));
            }
            if(Tab==Tabs().Num()-1&&Spec.ID==TEXT("LanguageIndex"))
            {
                auto* CouponRow=SettingsButton(Tree,TEXT("BTN_CouponRow"),LOCTEXT("CouponRedeem","쿠폰 입력"));
                if(auto* Text=Cast<UTextBlock>(CouponRow->GetContent()))Text->SetJustification(ETextJustify::Left);
                auto* RowSize=Tree->ConstructWidget<USizeBox>();RowSize->SetHeightOverride(58);RowSize->SetContent(CouponRow);
                Content->AddChildToVerticalBox(RowSize)->SetPadding(FMargin(0,0,22,8));
            }
        }
        if(Tab==1)
        {
            Content->AddChildToVerticalBox(SettingsText(Tree,TEXT("TXT_ControllerHelp"),ControllerHelp(1),16,FLinearColor(.003f,.006f,.025f)))->SetPadding(FMargin(4,20,24,20));
            Content->AddChildToVerticalBox(SettingsText(Tree,NAME_None,LOCTEXT("BindingsTitle","키 변경"),24,FLinearColor(.003f,.006f,.025f)))->SetPadding(FMargin(4,8,24,14));
            Content->AddChildToVerticalBox(Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("LIST_KeyBindings")));
        }
    }
    auto* Separator=Tree->ConstructWidget<UBorder>();Separator->SetBrushColor(FLinearColor(.17f,.48f,.58f,.5f));
    auto* Rule=Tree->ConstructWidget<USizeBox>();Rule->SetWidthOverride(1);Rule->SetContent(Separator);Body->AddChildToHorizontalBox(Rule)->SetPadding(FMargin(20,0,40,0));
    auto* HelpWidth=Tree->ConstructWidget<USizeBox>();HelpWidth->SetWidthOverride(530);Body->AddChildToHorizontalBox(HelpWidth);
    auto* HelpPanel=Tree->ConstructWidget<UBorder>();HelpPanel->SetBrush(ICUITheme::PanelBrush());HelpPanel->SetBrushColor(FLinearColor(.91f,.89f,.92f,.96f));HelpPanel->SetPadding(FMargin(25));HelpWidth->SetContent(HelpPanel);
    auto* Help=Tree->ConstructWidget<UVerticalBox>();HelpPanel->SetContent(Help);
    Help->AddChildToVerticalBox(SettingsText(Tree,TEXT("TXT_SelectedSetting"),LOCTEXT("SettingDetail","설정 안내"),29,FLinearColor(.003f,.006f,.025f)))->SetPadding(FMargin(0,8,0,24));
    auto* Explanation=SettingsText(Tree,TEXT("TXT_SelectedSettingHelp"),LOCTEXT("SelectedHelp","왼쪽에서 항목을 고르면 자세한 설명이 표시됩니다."),20,FLinearColor(.003f,.006f,.025f));Explanation->SetWrapTextAt(480);Help->AddChildToVerticalBox(Explanation);
    auto* Actions=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("SettingsPrimaryActions"));Help->AddChildToVerticalBox(Actions)->SetPadding(FMargin(0,22,0,18));
    const FName PrimaryNames[]={TEXT("BTN_Apply"),TEXT("BTN_Reset")};
    const FText PrimaryLabels[]={LOCTEXT("Apply","적용 · 저장"),LOCTEXT("Reset","기본값")};
    for(int32 I=0;I<UE_ARRAY_COUNT(PrimaryNames);++I)
    {
        auto* ActionSize=Tree->ConstructWidget<USizeBox>();ActionSize->SetHeightOverride(50);ActionSize->SetContent(SettingsButton(Tree,PrimaryNames[I],PrimaryLabels[I]));
        auto* Slot=Actions->AddChildToHorizontalBox(ActionSize);Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Slot->SetPadding(FMargin(0,0,10,0));
    }
    auto* Coupon=Tree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(),TEXT("Edit_Coupon"));
    Coupon->SetHintText(LOCTEXT("CouponHint","쿠폰 코드"));
    auto CouponStyle=Coupon->GetWidgetStyle();CouponStyle.SetFont(ICFrontendLayout::StoryFont(20,true));CouponStyle.SetForegroundColor(FSlateColor(FLinearColor(.003f,.006f,.025f)));CouponStyle.SetFocusedForegroundColor(FSlateColor(FLinearColor(.003f,.006f,.025f)));Coupon->SetWidgetStyle(CouponStyle);
    Help->AddChildToVerticalBox(Coupon)->SetPadding(FMargin(0,8,0,8));
    Help->AddChildToVerticalBox(SettingsButton(Tree,TEXT("BTN_Coupon"),LOCTEXT("CouponRedeem","쿠폰 입력")));
    auto* Space=Tree->ConstructWidget<USpacer>();Help->AddChildToVerticalBox(Space)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Main->AddChildToVerticalBox(SettingsText(Tree,TEXT("TXT_SettingsStatus"),FText::GetEmpty(),16,FLinearColor(.45f,.75f,.85f)))->SetPadding(FMargin(0,18,0,14));
    auto* FooterPanel=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("SettingsFooterPanel"));FooterPanel->SetBrushColor(FLinearColor::Transparent);FooterPanel->SetPadding(FMargin(18,12));FooterPanel->SetHorizontalAlignment(HAlign_Center);Main->AddChildToVerticalBox(FooterPanel);
    auto* Footer=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("SettingsFooter"));FooterPanel->SetContent(Footer);
    const FName Names[]={TEXT("BTN_KeepDisplay"),TEXT("BTN_RevertDisplay"),TEXT("BTN_Unstuck"),TEXT("BTN_Close")};
    const FText Labels[]={LOCTEXT("Keep","변경 유지"),LOCTEXT("Revert","되돌리기"),ICFrontendLayout::Text(TEXT("Unstuck")),LOCTEXT("Close","닫기")};
    for(int32 I=0;I<UE_ARRAY_COUNT(Names);++I)
    {
        auto* S=Tree->ConstructWidget<USizeBox>();S->SetHeightOverride(48);S->SetWidthOverride(160);
        auto* Button=SettingsButton(Tree,Names[I],Labels[I]);S->SetContent(Button);
        if(Names[I]==TEXT("BTN_Unstuck"))
        {
            Button->SetToolTipText(ICFrontendLayout::Text(TEXT("UnstuckHelp")));
            S->SetVisibility(ESlateVisibility::Collapsed);
        }
        Footer->AddChildToHorizontalBox(S)->SetPadding(FMargin(0,0,12,0));
    }
    Main->AddChildToVerticalBox(SettingsText(Tree,TEXT("TXT_SettingsKeys"),LOCTEXT("KeyboardHelpMorpheus","상단: A/D 분류   ·   목록: W/S 이동, A/D 변경   ·   하단: A/D 이동, F 확인"),14,FLinearColor(.38f,.6f,.69f)))->SetPadding(FMargin(0,12,0,0));
    ApplyWatercolorMenu(*Tree);
}

bool ICSettingsLayout::ApplyWatercolorMenu(UWidgetTree& Tree)
{
    auto* Settings = Tree.FindWidget(TEXT("SettingsBackdrop"));
    if (!Settings) return false;
    auto* Language = Tree.FindWidget(TEXT("ROW_LanguageIndex"));
    auto* Coupon = Tree.FindWidget(TEXT("BTN_CouponRow"));
    if (auto* Rows = Language ? Language->GetParent() : nullptr)
        if (auto* CouponEntry = Coupon ? Coupon->GetParent() : nullptr; CouponEntry && CouponEntry->GetParent() == Rows)
            Rows->ShiftChild(Rows->GetChildIndex(Language) + 1, CouponEntry);
    Tree.ForEachWidget([](UWidget* Widget)
    {
        if (auto* Button = Cast<UButton>(Widget); Button && Button->GetFName() != TEXT("BTN_SettingsCloseX"))
        {
            ICUITheme::PaintWashButton(*Button, Button->GetFName() == TEXT("BTN_Apply") ||
                Button->GetFName() == TEXT("BTN_KeepDisplay") || Button->GetFName() == TEXT("BTN_DiscardSettings"));
            if (auto* Text = Cast<UTextBlock>(Button->GetContent()))
                Text->SetColorAndOpacity(FLinearColor(.045f, .032f, .10f));
        }
        else if (auto* Choice = Cast<UComboBoxString>(Widget))
        {
            auto Style = Choice->GetWidgetStyle();
            Style.ComboButtonStyle.ButtonStyle = ICUITheme::WashButtonStyle();
            Choice->SetWidgetStyle(Style);
            PRAGMA_DISABLE_DEPRECATION_WARNINGS
            Choice->ForegroundColor = FLinearColor(.045f,.032f,.10f);
            PRAGMA_ENABLE_DEPRECATION_WARNINGS
        }
        else if (auto* Key = Cast<UInputKeySelector>(Widget))
            Key->SetButtonStyle(ICUITheme::WashButtonStyle());
    });
    if (Tree.FindWidget(TEXT("SettingsDiscardOverlay"))) return true;

    auto* Canvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("SettingsCanvas"));
    Tree.RootWidget = Canvas;
    const auto Fill = [Canvas](UWidget* Widget, int32 ZOrder)
    {
        auto* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetAnchors(FAnchors(0, 0, 1, 1));
        Slot->SetOffsets(FMargin(0));
        Slot->SetZOrder(ZOrder);
    };
    Fill(Settings, 0);
    ICGameplayLayout::AddMenuClose(Tree, *Canvas, TEXT("BTN_SettingsCloseX"));
    if (auto* OldClose = Tree.FindWidget(TEXT("BTN_Close")))
        if (auto* Parent = OldClose->GetParent()) Parent->SetVisibility(ESlateVisibility::Collapsed);

    auto* Dialog = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("SettingsDiscardOverlay"));
    Fill(Dialog, 3);
    Dialog->SetVisibility(ESlateVisibility::Collapsed);
    auto* Shade = Tree.ConstructWidget<UBorder>();
    Shade->SetBrushColor(FLinearColor(.019f, .012f, .032f, .66f));
    auto* ShadeSlot = Dialog->AddChildToOverlay(Shade);
    ShadeSlot->SetHorizontalAlignment(HAlign_Fill);
    ShadeSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Width = Tree.ConstructWidget<USizeBox>();
    Width->SetWidthOverride(580);
    auto* DialogSlot = Dialog->AddChildToOverlay(Width);
    DialogSlot->SetHorizontalAlignment(HAlign_Center);
    DialogSlot->SetVerticalAlignment(VAlign_Center);
    auto* Frame = Tree.ConstructWidget<UBorder>();
    if (auto* Paint = LoadObject<UTexture2D>(nullptr, TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Sleep/T_IC_SleepPaper.T_IC_SleepPaper")))
        Frame->SetBrushFromTexture(Paint);
    Frame->SetBrushColor(FLinearColor(.96f, .93f, .99f));
    Frame->SetPadding(FMargin(47, 38, 47, 40));
    Width->SetContent(Frame);
    auto* Column = Tree.ConstructWidget<UVerticalBox>();
    Frame->SetContent(Column);
    auto* Question = SettingsText(&Tree, TEXT("TXT_DiscardSettings"), ICText::Get(TEXT("Settings_DiscardQuestion")), 23, FLinearColor(.045f, .032f, .10f));
    Question->SetJustification(ETextJustify::Center);
    Column->AddChildToVerticalBox(Question)->SetPadding(FMargin(0, 0, 0, 20));
    auto* Actions = Tree.ConstructWidget<UHorizontalBox>();
    Column->AddChildToVerticalBox(Actions)->SetHorizontalAlignment(HAlign_Center);
    for (const auto* Name : {TEXT("BTN_DiscardSettings"), TEXT("BTN_KeepEditingSettings")})
    {
        const bool bDiscard = FCString::Strcmp(Name, TEXT("BTN_DiscardSettings")) == 0;
        auto* Action = SettingsButton(&Tree, Name, ICText::Get(bDiscard ? TEXT("Settings_DiscardAction") : TEXT("Save_Cancel")));
        ICUITheme::PaintWashButton(*Action, bDiscard);
        auto* Size = Tree.ConstructWidget<USizeBox>();
        Size->SetWidthOverride(180);
        Size->SetHeightOverride(52);
        Size->SetContent(Action);
        Actions->AddChildToHorizontalBox(Size)->SetPadding(FMargin(6, 0));
    }
    return true;
}
#undef LOCTEXT_NAMESPACE
