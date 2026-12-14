// 새 게임에서 이름·외형 등 캐릭터 생성 질문을 보여 주고 입력을 받습니다.
// 유효한 답을 모아 생성 결과를 게임 시작 처리에 전달합니다.

#include "UI/CharacterCreate/ICCharacterCreateWidget.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "Data/Text/ICLocalization.h"
#include "Core/Controller/ICPlayerController.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Blueprint/WidgetTree.h"
#include "CommonInputSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "UI/CharacterCreate/ICNameKeyButton.h"
#include "World/Warp/Settings/ICGameUserSettings.h"

namespace
{
UCanvasPanelSlot* CreationPlace(UCanvasPanel* Canvas,UWidget* Widget,FVector2D Pos,FVector2D Size)
{auto* Slot=Canvas->AddChildToCanvas(Widget);Slot->SetPosition(Pos);Slot->SetSize(Size);return Slot;}
UTextBlock* CreationText(UWidgetTree* Tree,FName Name,FText Value,int32 Size,FLinearColor Color)
{
    auto* Text=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);Text->SetText(Value);
    Text->SetFont(ICFrontendLayout::StoryFont(Size,true));Text->SetColorAndOpacity(Color);
    Text->SetVisibility(ESlateVisibility::HitTestInvisible);Text->SetAutoWrapText(true);return Text;
}
UImage* CreationImage(UWidgetTree* Tree, FName Name, const TCHAR* Asset, FBox2D Region = FBox2D(ForceInit))
{
    auto* Image = Tree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
    Image->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr, Asset));
    if (Region.bIsValid)
    {
        FSlateBrush Brush = Image->GetBrush();
        Brush.SetUVRegion(Region);
        Image->SetBrush(Brush);
    }
    Image->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Image;
}
void CreationButtonBrush(UButton* Button, UTexture2D* Texture, FBox2D Region = FBox2D(ForceInit))
{
    if (!Button) return;
    auto Style = Button->GetStyle();
    FSlateBrush Brush;
    Brush.SetResourceObject(Texture);
    Brush.DrawAs = Texture ? ESlateBrushDrawType::Image : ESlateBrushDrawType::NoDrawType;
    if (Region.bIsValid) Brush.SetUVRegion(Region);
    Style.Normal=Style.Hovered=Style.Pressed=Style.Disabled=Brush;
    Style.Hovered.TintColor=FLinearColor(1.f,.95f,.82f);Style.Pressed.TintColor=FLinearColor(.88f,.84f,.94f);
    Style.Disabled.TintColor=FLinearColor(.65f,.65f,.70f,.6f);Style.NormalPadding=Style.PressedPadding=FMargin(0);Button->SetStyle(Style);
}

void SetAnswerBrush(UButton* Button, UTexture2D* Texture)
{
    CreationButtonBrush(Button, Texture, FBox2D({0.f, .17f}, {1.f, .83f}));
    FButtonStyle Style = Button->GetStyle();
    Style.Hovered.TintColor = FLinearColor(1.f, .80f, .35f);
    Style.Pressed.TintColor = FLinearColor(.92f, .63f, .22f);
    Button->SetStyle(Style);
}
}

bool UICCharacterCreateWidget::BuildLayout(UWidgetTree* Tree)
{
    if(!Tree)return false;
    auto* Scale=Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(),TEXT("CreationScale"));
    Scale->SetStretch(EStretch::ScaleToFit);Scale->SetStretchDirection(EStretchDirection::Both);Tree->RootWidget=Scale;
    auto* Design=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("CreationDesign"));Design->SetWidthOverride(1920);Design->SetHeightOverride(1080);Scale->SetContent(Design);
    auto* Canvas=Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("CreationCanvas"));Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);Design->SetContent(Canvas);
    auto* Pages = Tree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("CreationPages"));
    CreationPlace(Canvas, Pages, {0, 0}, {1920, 1080});
    auto* Identity = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("IdentityPage"));
    auto* Math = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MathPage"));
    Pages->AddChild(Identity);
    Pages->AddChild(Math);
    auto* CreateBackground=CreationImage(Tree,TEXT("IMG_CreateBackground"),TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreateBackground.T_IC_CreateBackground"));
    CreationPlace(Identity,CreateBackground,{0,0},{1920,1080});
    auto* QuestionBackground=CreationImage(Tree,TEXT("IMG_QuestionBackground"),TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreateQuestionsBackground.T_IC_CreateQuestionsBackground"));
    CreationPlace(Math,QuestionBackground,{0,0},{1920,1080});
    const FLinearColor Ink(.025f,.04f,.11f),Ivory(.98f,.95f,.88f);
    auto* Heading=CreationText(Tree,TEXT("TXT_CreationTitle"),ICFrontendLayout::Text(TEXT("Creation_Title")),48,Ivory);
    Heading->SetShadowColorAndOpacity(FLinearColor(.03f,.05f,.13f,.8f));Heading->SetShadowOffset({1,2});CreationPlace(Canvas,Heading,{425,126},{750,68});
    auto* Step=CreationText(Tree,TEXT("TXT_Step"),ICFrontendLayout::Text(TEXT("Creation_SexName")),25,Ivory);
    Step->SetShadowColorAndOpacity(FLinearColor(.03f,.05f,.13f,.8f));Step->SetShadowOffset({1,1});CreationPlace(Canvas,Step,{435,211},{700,42});
    auto* Prompt=CreationText(Tree,TEXT("TXT_ProblemPrompt"),ICFrontendLayout::Text(TEXT("Creation_QuestionPrompt")),32,Ink);
    CreationPlace(Math,Prompt,{340,340},{1240,72});
    auto* QuestionFrame=CreationImage(Tree,TEXT("IMG_QuestionFrame"),TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreateQuestionFrame.T_IC_CreateQuestionFrame"));
    CreationPlace(Math,QuestionFrame,{310,367},{1300,266});
    auto* Question=CreationText(Tree,TEXT("TXT_Question"),FText::GetEmpty(),32,Ink);Question->SetJustification(ETextJustify::Center);
    // The selected IBM Plex typeface includes U+2212 (mathematical minus),
    // superscripts and prime; the UI font and CJK fallback lack U+2212.
    Question->SetFont(ICFrontendLayout::StoryFont(32,true));Question->SetWrapTextAt(930.f);
    auto* QuestionArea=Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(),TEXT("QuestionTextArea"));
    QuestionArea->SetVisibility(ESlateVisibility::SelfHitTestInvisible);CreationPlace(Math,QuestionArea,{485,423},{950,154});
    auto* QuestionSlot=QuestionArea->AddChildToOverlay(Question);QuestionSlot->SetHorizontalAlignment(HAlign_Fill);QuestionSlot->SetVerticalAlignment(VAlign_Center);
    const FLinearColor LabelInk = FLinearColor::FromSRGBColor(FColor(76, 83, 126));
    auto* NamePlate = CreationImage(Tree, TEXT("IMG_NamePlate"),
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreateNamePlate.T_IC_CreateNamePlate"),
        FBox2D({.077f, .093f}, {.906f, .850f}));
    CreationPlace(Identity, NamePlate, {489, 738}, {204, 84});
    auto* NameLabel = CreationText(Tree, TEXT("TXT_NameLabel"), ICFrontendLayout::Text(TEXT("Creation_Name")), 31, LabelInk);
    NameLabel->SetJustification(ETextJustify::Center);
    NameLabel->SetAutoWrapText(false);
    CreationPlace(Identity, NameLabel, {516, 752}, {152, 48});

    const FVector2D NamePosition(709, 740), NameSize(690, 82);
    auto* NameFrame = CreationImage(Tree, TEXT("IMG_NameFrame"),
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreateNameFrame.T_IC_CreateNameFrame"),
        FBox2D({.018f, .329f}, {.983f, .673f}));
    CreationPlace(Identity, NameFrame, NamePosition, NameSize);
    auto* Name = Tree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("EDIT_Name"));
    Name->SetHintText(ICFrontendLayout::Text(TEXT("NameHint")));
    FSlateBrush TransparentBackground;
    TransparentBackground.DrawAs = ESlateBrushDrawType::NoDrawType;
    auto NameStyle = Name->GetWidgetStyle();
    NameStyle.SetBackgroundImageNormal(TransparentBackground).SetBackgroundImageHovered(TransparentBackground)
        .SetBackgroundImageFocused(TransparentBackground).SetBackgroundImageReadOnly(TransparentBackground);
    NameStyle.SetPadding(FMargin(29, 0, 70, 0)).SetFont(ICFrontendLayout::StoryFont(34, true))
        .SetForegroundColor(LabelInk).SetFocusedForegroundColor(LabelInk);
    Name->SetWidgetStyle(NameStyle);
    CreationPlace(Identity, Name, NamePosition, NameSize);

    const TCHAR* Portraits[] = {
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreatePlayerMale.T_IC_CreatePlayerMale"),
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreatePlayerFemale.T_IC_CreatePlayerFemale")
    };
    // Match the 1140 x 1380 card textures at a height of 410 design units.
    const FVector2D CardSize(339.f, 410.f);
    constexpr float FrameBleed = 17.f;
    constexpr float BadgeSize = 83.f;
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Portraits); ++Index)
    {
        const float CenterX = 757.5f + Index * 380.f;
        const FVector2D Position(CenterX - CardSize.X * .5f, 295.f);
        auto* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), FName(*FString::Printf(TEXT("BTN_Gender%d"), Index)));
        CreationButtonBrush(Button, LoadObject<UTexture2D>(nullptr, Portraits[Index]));
        auto* Caption = CreationText(Tree, FName(*FString::Printf(TEXT("TXT_Gender%d"), Index)),
            ICFrontendLayout::Text(Index == 0 ? TEXT("Creation_MaleShort") : TEXT("Creation_FemaleShort")), 32, LabelInk);
        Caption->SetAutoWrapText(false);
        Caption->SetJustification(ETextJustify::Center);
        auto* CaptionSlot = CastChecked<UButtonSlot>(Button->SetContent(Caption));
        CaptionSlot->SetHorizontalAlignment(HAlign_Fill);
        CaptionSlot->SetVerticalAlignment(VAlign_Bottom);
        CaptionSlot->SetPadding(FMargin(20, 0, 20, 31));
        CreationPlace(Identity, Button, Position, CardSize);

        auto* Highlight = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName(*FString::Printf(TEXT("GenderSelected%d"), Index)));
        Highlight->SetVisibility(ESlateVisibility::Collapsed);
        CreationPlace(Identity, Highlight, Position, {CardSize.X, 440})->SetZOrder(1);
        auto* Frame = CreationImage(Tree, FName(*FString::Printf(TEXT("IMG_GenderSelection%d"), Index)),
            TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreateSelected.T_IC_CreateSelected"));
        CreationPlace(Highlight, Frame, {-FrameBleed, -FrameBleed}, {CardSize.X + 2.f * FrameBleed, 448});
        auto* Badge = CreationImage(Tree, FName(*FString::Printf(TEXT("IMG_GenderCheck%d"), Index)),
            TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreateGenderCheck.T_IC_CreateGenderCheck"),
            FBox2D({.063f, .068f}, {.922f, .927f}));
        CreationPlace(Highlight, Badge, {(CardSize.X - BadgeSize) * .5f, 359}, {BadgeSize, BadgeSize});
    }
    auto* OptionTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreateOption.T_IC_CreateOption"));
    for (int32 Index = 0; Index < 4; ++Index)
    {
        auto* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), FName(*FString::Printf(TEXT("BTN_Choice%d"), Index)));
        SetAnswerBrush(Button, OptionTexture);
        auto* Caption = CreationText(Tree, FName(*FString::Printf(TEXT("TXT_Choice%d"), Index)), FText::GetEmpty(), 27, Ink);
        Caption->SetAutoWrapText(false);
        auto* CaptionSlot = CastChecked<UButtonSlot>(Button->SetContent(Caption));
        CaptionSlot->SetHorizontalAlignment(HAlign_Fill);
        CaptionSlot->SetVerticalAlignment(VAlign_Center);
        CaptionSlot->SetPadding(FMargin(48, 4, 20, 4));
        CreationPlace(Math, Button, {406.f + (Index % 2) * 590.f, 604.f + (Index / 2) * 103.f}, {510, 82});
    }
    auto* Keyboard=Tree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(),TEXT("NameKeyboard"));Keyboard->SetMinDesiredSlotWidth(90);Keyboard->SetMinDesiredSlotHeight(48);Keyboard->SetSlotPadding(FMargin(2));
    const FString Jamo=TEXT("ㅂㅈㄷㄱㅅㅛㅕㅑㅐㅔㅁㄴㅇㄹㅎㅗㅓㅏㅣㅋㅌㅊㅍㅠㅜㅡ");
    for(int32 I=0;I<40;++I)
    {
        auto* Key=Tree->ConstructWidget<UICNameKeyButton>(UICNameKeyButton::StaticClass(),FName(*FString::Printf(TEXT("NameKey%d"),I)));Key->KeyIndex=I;
        const FString Caption=I<26?FString::Chr(Jamo[I]):I<36?FString::FromInt(I-26):I==36?TEXT("한/EN"):I==37?TEXT("Shift"):I==38?TEXT("지우기"):TEXT("공백");
        auto* Text=CreationText(Tree,NAME_None,FText::FromString(Caption),19,Ink);Text->SetJustification(ETextJustify::Center);Key->SetContent(Text);
        auto* Slot=Keyboard->AddChildToUniformGrid(Key,I/10,I%10);Slot->SetHorizontalAlignment(HAlign_Fill);Slot->SetVerticalAlignment(VAlign_Fill);
    }
    Keyboard->SetVisibility(ESlateVisibility::Collapsed);CreationPlace(Identity,Keyboard,{465,500},{990,220})->SetZOrder(2);
    auto* Help=CreationText(Tree,TEXT("TXT_CreationHelp"),NSLOCTEXT("ICCreation","Controls","방향키 / WASD / 패드 이동    G · F / 확인 버튼 선택    LB 한·영    RB Shift"),15,Ink);
    Help->SetVisibility(ESlateVisibility::Collapsed);CreationPlace(Identity,Help,{470,723},{990,24});
    auto* Error=CreationText(Tree,TEXT("TXT_Error"),FText::GetEmpty(),17,FLinearColor(.6f,.08f,.12f));Error->SetVisibility(ESlateVisibility::Collapsed);CreationPlace(Canvas,Error,{520,825},{880,35});
    auto* Next=Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("BTN_Next"));
    auto* NextCaption = CreationText(Tree, TEXT("BTN_Next_Text"), ICFrontendLayout::Text(TEXT("Next")), 35, LabelInk);
    NextCaption->SetJustification(ETextJustify::Center);
    NextCaption->SetAutoWrapText(false);
    auto* NextSlot = CastChecked<UButtonSlot>(Next->SetContent(NextCaption));
    NextSlot->SetHorizontalAlignment(HAlign_Fill);
    NextSlot->SetVerticalAlignment(VAlign_Center);
    NextSlot->SetPadding(FMargin(0, 0, 20, 2));
    CreationButtonBrush(Next, LoadObject<UTexture2D>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_CreateNextButton.T_IC_CreateNextButton")),
        FBox2D({.021f, .184f}, {.979f, .811f}));
    CreationPlace(Identity, Next, {787, 860}, {346, 88});
    ApplyStepVisuals(Tree,0,INDEX_NONE);return true;
}

void UICCharacterCreateWidget::ApplyStepVisuals(UWidgetTree* Tree,int32 InStep,int32 Gender)
{
    if(!Tree)return;const bool bGender=InStep==0;
    if (auto* Pages = Cast<UWidgetSwitcher>(Tree->FindWidget(TEXT("CreationPages"))))
        Pages->SetActiveWidgetIndex(bGender ? 0 : 1);
    if(auto* StepText=Cast<UTextBlock>(Tree->FindWidget(TEXT("TXT_Step"))))
    {
        StepText->SetText(bGender?ICFrontendLayout::Text(TEXT("Creation_SexName")):FText::Format(ICFrontendLayout::Text(TEXT("Creation_QuestionStep")),FText::AsNumber(InStep-1)));
        if(auto* Slot=Cast<UCanvasPanelSlot>(StepText->Slot))Slot->SetPosition(bGender?FVector2D(435,211):FVector2D(315,235));
    }
    if(auto* Title=Tree->FindWidget(TEXT("TXT_CreationTitle")))
        if(auto* Slot=Cast<UCanvasPanelSlot>(Title->Slot))Slot->SetPosition(bGender?FVector2D(425,126):FVector2D(310,154));
    for (int32 Index = 0; Index < 2; ++Index)
    {
        if (auto* Highlight = Tree->FindWidget(FName(*FString::Printf(TEXT("GenderSelected%d"), Index))))
            Highlight->SetVisibility(bGender && Gender == Index ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        if (auto* Button = Cast<UButton>(Tree->FindWidget(FName(*FString::Printf(TEXT("BTN_Gender%d"), Index)))))
            Button->SetBackgroundColor(bGender && Gender == 1 - Index ? FLinearColor(.88f, .88f, .94f) : FLinearColor::White);
    }
}
void UICCharacterCreateWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);
    NameInput = Cast<UEditableTextBox>(GetWidgetFromName(TEXT("EDIT_Name")));
    if (NameInput)
        NameInput->OnTextChanged.AddUniqueDynamic(this, &ThisClass::NameChanged);
    for (int32 I = 0; I < 4; ++I)
        ChoiceButtons.Add(Cast<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Choice%d"), I)))));
    for (int32 Index = 0; Index < 2; ++Index)
        GenderButtons.Add(Cast<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Gender%d"), Index)))));
    if (GenderButtons[0])
        GenderButtons[0]->OnClicked.AddUniqueDynamic(this, &ThisClass::Choice0);
    if (GenderButtons[1])
        GenderButtons[1]->OnClicked.AddUniqueDynamic(this, &ThisClass::Choice1);
    if (ChoiceButtons[0])
        ChoiceButtons[0]->OnClicked.AddUniqueDynamic(this, &ThisClass::Choice0);
    if (ChoiceButtons[1])
        ChoiceButtons[1]->OnClicked.AddUniqueDynamic(this, &ThisClass::Choice1);
    if (ChoiceButtons[2])
        ChoiceButtons[2]->OnClicked.AddUniqueDynamic(this, &ThisClass::Choice2);
    if (ChoiceButtons[3])
        ChoiceButtons[3]->OnClicked.AddUniqueDynamic(this, &ThisClass::Choice3);
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Next"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Next);
    for(int32 I=0;I<40;++I)
        if(auto* Key=Cast<UICNameKeyButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("NameKey%d"),I)))))
        {Key->KeyIndex=I;Key->BindKey();Key->OnKeyChosen.AddUniqueDynamic(this,&ThisClass::ChooseKey);NameKeys.Add(Key);}
    if (const auto* Player = GetOwningLocalPlayer())
        if (auto* Input = Player->GetSubsystem<UCommonInputSubsystem>())
            Input->OnInputMethodChangedNative.AddWeakLambda(this, [this](ECommonInputType) { RefreshNameKeyboardVisibility(); });
    RefreshKeyboard();
    RefreshState();
}
UWidget* UICCharacterCreateWidget::NativeGetDesiredFocusTarget() const
{
    if (Step == 0)
    {
        const auto* Keyboard = GetWidgetFromName(TEXT("NameKeyboard"));
        if (!Keyboard || !Keyboard->IsVisible())
            return NameInput.Get();
        // CommonUI asks again when switching between a pad and keyboard. Retain the selected key.
        for(const auto& Key:NameKeys)if(Key&&(Key->HasKeyboardFocus()||Key->HasUserFocus(GetOwningPlayer())))return Key.Get();
        if(auto* Done=GetWidgetFromName(TEXT("BTN_Next"));Done&&(Done->HasKeyboardFocus()||Done->HasUserFocus(GetOwningPlayer())))return Done;
        return NameKeys.IsValidIndex(KeyboardIndex)?NameKeys[KeyboardIndex].Get():GetWidgetFromName(TEXT("BTN_Next"));
    }
    if (!ChoiceButtons.IsEmpty())
        return ChoiceButtons[0];
    return GetWidgetFromName(TEXT("BTN_Next"));
}
void UICCharacterCreateWidget::StoreName()
{
    if (Step == 0 && NameInput)
    {
        auto* Flow = GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>();
        auto Draft = Flow->Answers;
        Draft.Name = NameInput->GetText().ToString();
        Flow->SetAnswers(Draft);
    }
}
void UICCharacterCreateWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    if(Step!=0)return;
    for(int32 I=0;I<NameKeys.Num();++I)if(NameKeys[I]->HasKeyboardFocus()||NameKeys[I]->HasUserFocus(GetOwningPlayer()))KeyboardIndex=I;
    if(auto* Done=GetWidgetFromName(TEXT("BTN_Next"));Done&&(Done->HasKeyboardFocus()||Done->HasUserFocus(GetOwningPlayer())))KeyboardIndex=40;
}
void UICCharacterCreateWidget::RefreshNameKeyboardVisibility()
{
    auto* Keyboard = GetWidgetFromName(TEXT("NameKeyboard"));
    if (!Keyboard)
        return;

    const auto* Player = GetOwningLocalPlayer();
    const auto* Input = Player ? Player->GetSubsystem<UCommonInputSubsystem>() : nullptr;
    const bool bShowKeyboard = Step == 0 && Input && Input->GetCurrentInputType() == ECommonInputType::Gamepad;
    const bool bVisibilityChanged = Keyboard->IsVisible() != bShowKeyboard;
    Keyboard->SetVisibility(bShowKeyboard ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (auto* Help = GetWidgetFromName(TEXT("TXT_CreationHelp")))
        Help->SetVisibility(bShowKeyboard ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (Step == 0 && IsActivated() && bVisibilityChanged)
        RequestRefreshFocus();
}
void UICCharacterCreateWidget::RefreshState()
{
    auto* Flow = GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>();
    auto SetText = [this](const TCHAR* Name, const FText& Value) {
        if (auto* Text = Cast<UTextBlock>(GetWidgetFromName(Name)))
            Text->SetText(Value);
    };
    // Hide obsolete controls as well if an older preview Blueprint is loaded.
    for (const auto* Name : {TEXT("TXT_Detail"), TEXT("BTN_Back")})
        if (auto* Widget = GetWidgetFromName(Name))
            Widget->SetVisibility(ESlateVisibility::Collapsed);
    SetText(TEXT("TXT_Question"), ICLocalization::Localize(ICFrontendLayout::Text(*FString::Printf(TEXT("Question%d"), Step + 1))));
    ApplyStepVisuals(WidgetTree,Step,Flow->Answers.Gender);
    if (Step == 0)
    {
        SetText(TEXT("TXT_NameLabel"), ICLocalization::Localize(ICFrontendLayout::Text(TEXT("Creation_Name"))));
        SetText(TEXT("TXT_Gender0"), ICLocalization::Localize(ICFrontendLayout::Text(TEXT("Creation_MaleShort"))));
        SetText(TEXT("TXT_Gender1"), ICLocalization::Localize(ICFrontendLayout::Text(TEXT("Creation_FemaleShort"))));
    }
    if (NameInput)
    {
        NameInput->SetVisibility(Step == 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        NameInput->SetHintText(ICLocalization::Localize(ICFrontendLayout::Text(TEXT("NameHint"))));
        if (Step == 0 && NameInput->GetText().ToString() != Flow->Answers.Name)
            NameInput->SetText(FText::FromString(Flow->Answers.Name));
    }
    for (int32 I = 0; I < 4; ++I)
    {
        auto* Button = ChoiceButtons[I].Get();
        if (!Button)
            continue;
        const bool bQuestion = Step >= 2 && Step < 5;
        Button->SetIsEnabled(!bStartingNewGame);
        if (bQuestion)
            if (auto* Text = Cast<UTextBlock>(Button->GetContent()))
                Text->SetText(Flow->GetOption(Step, I).Label);
    }
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Next"))))
    {
        Button->SetVisibility(Step == 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        Button->SetIsEnabled(!bStartingNewGame && FICCreationAnswers::IsNameValid(Flow->Answers.Name)
            && Flow->Answers.Gender >= 0 && Flow->Answers.Gender < 2);
        if (auto* Text = Cast<UTextBlock>(Button->GetContent()))
            Text->SetText(ICLocalization::Localize(ICFrontendLayout::Text(TEXT("Next"))));
    }
    SetText(TEXT("TXT_Error"), FText::FromString(Flow->LastError));
    if (auto* Error = GetWidgetFromName(TEXT("TXT_Error")))
        Error->SetVisibility(Flow->LastError.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    RefreshNameKeyboardVisibility();
}
void UICCharacterCreateWidget::NameChanged(const FText& Value)
{
    if (Step != 0)
        return;
    auto* Flow = GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>();
    auto Draft = Flow->Answers;
    Draft.Name = Value.ToString();
    if(!bUpdatingName){NameComposer.Clear();NameComposer.Text=Draft.Name;}
    Flow->SetAnswers(Draft);
    RefreshKeyboard();
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Next"))))
        Button->SetIsEnabled(!bStartingNewGame && FICCreationAnswers::IsNameValid(Draft.Name)
            && Draft.Gender >= 0 && Draft.Gender < 2);
}
void UICCharacterCreateWidget::SelectAnswer(int32 Index)
{
    if (bStartingNewGame || Step == 1 || Step < 0 || Step > 4 || Index < 0 || Index >= (Step == 0 ? 2 : 4))
        return;
    auto* Flow = GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>();
    auto Draft = Flow->Answers;
    if (Step == 0)
        Draft.Gender = Index;
    else if (Step == 2)
        Draft.Story = Index;
    else if (Step == 3)
        Draft.Music = Index;
    else
        Draft.Happiness = Index;
    Flow->SetAnswers(Draft);
    if (Step == 0)
    {
        RefreshState();
        return;
    }
    if (Step == 4)
    {
        StartGame();
        return;
    }
    ++Step;
    RefreshState();
    RequestRefreshFocus();
}
void UICCharacterCreateWidget::Choice0()
{
    SelectAnswer(0);
}
void UICCharacterCreateWidget::Choice1()
{
    SelectAnswer(1);
}
void UICCharacterCreateWidget::Choice2()
{
    SelectAnswer(2);
}
void UICCharacterCreateWidget::Choice3()
{
    SelectAnswer(3);
}
void UICCharacterCreateWidget::GoBack()
{
    Back();
}
void UICCharacterCreateWidget::Back()
{
    // Character creation advances only through the displayed answer buttons.
}
void UICCharacterCreateWidget::Next()
{
    StoreName();
    auto* Flow = GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>();
    if (Step == 0 && FICCreationAnswers::IsNameValid(Flow->Answers.Name)
        && Flow->Answers.Gender >= 0 && Flow->Answers.Gender < 2)
    {
        Step = 2;
        RefreshState();
        RequestRefreshFocus();
    }
}
void UICCharacterCreateWidget::StartGame()
{
    auto* Flow = GetGameInstance()->GetSubsystem<UICGameFlowSubsystem>();
    if (bStartingNewGame || !Flow->Answers.IsComplete())
        return;
    bStartingNewGame = true;
    RefreshState();
    auto* Controller = Cast<AICPlayerController>(GetOwningPlayer());
    const bool Started = Controller && (GetDefault<UICGameFlowSettings>()->bUseScenarioPrologue
        ? true : Flow->BeginNewGame(Controller));
    if (Started && GetDefault<UICGameFlowSettings>()->bUseScenarioPrologue)
        Flow->ShowPrologueAfterLoading(Controller);
    if (!Started)
    {
        bStartingNewGame = false;
        RefreshState();
        RequestRefreshFocus();
    }
}

void UICCharacterCreateWidget::RefreshKeyboard()
{
    const FString Letters=bKorean?(bShift?TEXT("ㅃㅉㄸㄲㅆㅛㅕㅑㅒㅖㅁㄴㅇㄹㅎㅗㅓㅏㅣㅋㅌㅊㅍㅠㅜㅡ"):TEXT("ㅂㅈㄷㄱㅅㅛㅕㅑㅐㅔㅁㄴㅇㄹㅎㅗㅓㅏㅣㅋㅌㅊㅍㅠㅜㅡ"))
        :(bShift?TEXT("QWERTYUIOPASDFGHJKLZXCVBNM"):TEXT("qwertyuiopasdfghjklzxcvbnm"));
    for(int32 I=0;I<NameKeys.Num();++I)
    {
        FString Caption;
        if(I<26)Caption=FString::Chr(Letters[I]);
        else if(I<36)Caption=FString::FromInt(I-26);
        else if(I==36)Caption=bKorean?TEXT("한/EN"):TEXT("EN/한");
        else if(I==37)Caption=bShift?TEXT("Shift ●"):TEXT("Shift");
        else if(I==39)Caption=TEXT("공백");
        else if(I==38)Caption=TEXT("지우기");
        if(auto* Label=Cast<UTextBlock>(NameKeys[I]->GetContent()))Label->SetText(FText::FromString(Caption));
        NameKeys[I]->SetIsEnabled(!bStartingNewGame);
    }
}
void UICCharacterCreateWidget::ChooseKey(int32 Index)
{
    if(Step!=0||bStartingNewGame)return;
    if(Index==36)bKorean=!bKorean;
    else if(Index==37)bShift=!bShift;
    else if(Index==38)NameComposer.Backspace();
    else if(Index==40){Next();return;}
    else
    {
        const FString Letters=bKorean?(bShift?TEXT("ㅃㅉㄸㄲㅆㅛㅕㅑㅒㅖㅁㄴㅇㄹㅎㅗㅓㅏㅣㅋㅌㅊㅍㅠㅜㅡ"):TEXT("ㅂㅈㄷㄱㅅㅛㅕㅑㅐㅔㅁㄴㅇㄹㅎㅗㅓㅏㅣㅋㅌㅊㅍㅠㅜㅡ"))
            :(bShift?TEXT("QWERTYUIOPASDFGHJKLZXCVBNM"):TEXT("qwertyuiopasdfghjklzxcvbnm"));
        if(Index>=0&&Index<26)NameComposer.Append(Letters[Index]);
        else if(Index>=26&&Index<36)NameComposer.Append(TEXT('0')+Index-26);
        else if(Index==39)NameComposer.Append(TEXT(' '));
    }
    TGuardValue<bool> Updating(bUpdatingName,true);
    const FText Value=FText::FromString(NameComposer.Text);
    if(NameInput)NameInput->SetText(Value);
    // SetText updates the UMG value without emitting the user-edit event in UE 5.8.
    NameChanged(Value);
}
FReply UICCharacterCreateWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    if(bStartingNewGame)return FReply::Handled();
    if(Step!=0)return Super::NativeOnPreviewKeyDown(Geometry,Event);
    // Gender buttons use normal CommonUI focus/activation, including for gamepads.
    for (const auto& Choice : GenderButtons)
        if (Choice && (Choice->HasKeyboardFocus() || Choice->HasUserFocus(GetOwningPlayer())))
            return Super::NativeOnPreviewKeyDown(Geometry, Event);
    if (!Event.GetKey().IsGamepadKey())
    {
        if(Event.GetKey()==EKeys::Enter){if(!Event.IsRepeat())Next();return FReply::Handled();}
        return Super::NativeOnPreviewKeyDown(Geometry,Event);
    }
    const auto* Keyboard = GetWidgetFromName(TEXT("NameKeyboard"));
    if (!Keyboard || !Keyboard->IsVisible())
        return Super::NativeOnPreviewKeyDown(Geometry, Event);
    for(int32 I=0;I<NameKeys.Num();++I)if(NameKeys[I]->HasKeyboardFocus()||NameKeys[I]->HasUserFocus(GetOwningPlayer()))KeyboardIndex=I;
    if(auto* Done=GetWidgetFromName(TEXT("BTN_Next"));Done&&(Done->HasKeyboardFocus()||Done->HasUserFocus(GetOwningPlayer())))KeyboardIndex=40;
    const FKey Key=UICGameUserSettings::MenuKey(Event.GetKey());
    if(Key==EKeys::Up||Key==EKeys::W||Key==EKeys::Down||Key==EKeys::S||Key==EKeys::Left||Key==EKeys::A||Key==EKeys::Right||Key==EKeys::D)
    {
        const int32 Delta=Key==EKeys::Up||Key==EKeys::W?-10:Key==EKeys::Down||Key==EKeys::S?10:Key==EKeys::Left||Key==EKeys::A?-1:1;
        if (KeyboardIndex == 40 && Delta > 0 && GenderButtons.IsValidIndex(0) && GenderButtons[0])
        {
            GenderButtons[0]->SetUserFocus(GetOwningPlayer());
            return FReply::Handled();
        }
        if(KeyboardIndex==40)KeyboardIndex=Delta<0?39:0;
        else if(Delta==10&&KeyboardIndex>=30)KeyboardIndex=40;
        else KeyboardIndex=(KeyboardIndex+Delta+40)%40;
        if(KeyboardIndex==40)if(auto* Done=GetWidgetFromName(TEXT("BTN_Next")))Done->SetUserFocus(GetOwningPlayer());
        if(NameKeys.IsValidIndex(KeyboardIndex))NameKeys[KeyboardIndex]->SetUserFocus(GetOwningPlayer());
        return FReply::Handled();
    }
    if(Key==EKeys::Enter||Key==EKeys::SpaceBar)
    {if(!Event.IsRepeat())ChooseKey(KeyboardIndex);return FReply::Handled();}
    if(Key==EKeys::BackSpace||UICGameUserSettings::IsGamepadBackKey(Event.GetKey()))
    {if(!Event.IsRepeat())ChooseKey(38);return FReply::Handled();}
    if(Event.GetKey()==EKeys::Gamepad_LeftShoulder){if(!Event.IsRepeat())ChooseKey(36);return FReply::Handled();}
    if(Event.GetKey()==EKeys::Gamepad_RightShoulder){if(!Event.IsRepeat())ChooseKey(37);return FReply::Handled();}
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
