#include "UI/Gameplay/ICPartyMenuWidget.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "Codex/ICCodexSubsystem.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Combat/ICSkillRows.h"
#include "UI/Framework/ICText.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Character/Base/ICCharacterBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"

namespace
{
const FLinearColor Ink(.045f,.035f,.095f);
const FLinearColor Paper(.99f,.96f,.92f,.88f);
const FLinearColor Lilac(.77f,.68f,.92f);
UTextBlock* Text(UWidgetTree* Tree,FName Name,FText Value,int32 FontSize)
{
    auto* T=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);
    T->SetFont(ICFrontendLayout::Font(FontSize,FontSize>=18));T->SetText(Value);
    T->SetColorAndOpacity(Ink);T->SetVisibility(ESlateVisibility::HitTestInvisible);return T;
}
USizeBox* Sized(UWidgetTree* Tree,UWidget* Child,float W,float H)
{
    auto* Box=Tree->ConstructWidget<USizeBox>();if(W>0)Box->SetWidthOverride(W);if(H>0)Box->SetHeightOverride(H);Box->SetContent(Child);return Box;
}
void Add(UVerticalBox* Box,UWidget* Child,float Gap=8)
{
    auto* S=Box->AddChildToVerticalBox(Child);S->SetPadding(FMargin(0,0,0,Gap));S->SetHorizontalAlignment(HAlign_Fill);
}
void SetText(UUserWidget* Widget,const TCHAR* Name,FText Value)
{if(auto* T=Cast<UTextBlock>(Widget->GetWidgetFromName(Name)))T->SetText(Value);}
const TCHAR* StatKeys[]={TEXT("HP"),TEXT("MP"),TEXT("SP"),TEXT("STR"),TEXT("DEX"),TEXT("INT"),TEXT("CON"),TEXT("LUK"),
    TEXT("Physical"),TEXT("Magic"),TEXT("Defense"),TEXT("Speed"),TEXT("AttackSpeed"),TEXT("CriticalChance"),TEXT("CriticalMultiplier"),TEXT("AutoDodge")};
}

bool UICPartyPortraitWidget::BuildLayout(UWidgetTree* Tree)
{
    auto* Button=Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("BTN_Select"));Tree->RootWidget=Button;
    auto Style=Button->GetStyle();
    for(auto* Brush:{&Style.Normal,&Style.Hovered,&Style.Pressed})
        *Brush = FSlateRoundedBoxBrush(FLinearColor::White, 13.f);
    Style.Hovered.TintColor = FLinearColor(.90f,.82f,.99f);
    Button->SetStyle(Style);
    auto* Image=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Portrait"));
    auto* Content=Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("MemberContent"));
    auto* Portrait=Tree->ConstructWidget<UScaleBox>();
    Portrait->SetStretch(EStretch::ScaleToFit);
    Portrait->SetContent(Image);
    Content->AddChildToVerticalBox(Portrait)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Name=Text(Tree,TEXT("MemberCaption"),FText::GetEmpty(),16);
    Name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    auto* Label=Content->AddChildToVerticalBox(Name);
    Label->SetHorizontalAlignment(HAlign_Center);
    Label->SetPadding(FMargin(0,4,0,4));
    auto* Slot=Cast<UButtonSlot>(Button->SetContent(Content));
    Slot->SetPadding(FMargin(4));Slot->SetHorizontalAlignment(HAlign_Fill);Slot->SetVerticalAlignment(VAlign_Fill);
    return true;
}
void UICPartyPortraitWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("BTN_Select"))))
        Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Pick);
}
void UICPartyPortraitWidget::Present(int32 Index,FName ID,UTexture2D* Portrait,bool Selected)
{
    MemberIndex=Index;CharacterID=ID;bSelected=Selected;
    if(auto* Image=Cast<UImage>(GetWidgetFromName(TEXT("IMG_Portrait"))))
    {Image->SetBrushFromTexture(Portrait,true);Image->SetVisibility(Portrait?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);}
    if(auto* Button=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Select"))))
        Button->SetBackgroundColor(Selected ? Lilac : Paper);
    if (auto* Label = Cast<UTextBlock>(GetWidgetFromName(TEXT("MemberCaption"))); Label && GetGameInstance())
    {
        Label->SetText(GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->CharacterName(ID));
        Label->SetColorAndOpacity(Ink);
    }
}
void UICPartyPortraitWidget::Pick(){OnPicked.Broadcast(MemberIndex);}

bool UICPartyMenuWidget::BuildLayout(UWidgetTree* Tree)
{
    constexpr int32 ResourceCount = 3;
    constexpr int32 PrimaryRows = 3;
    constexpr int32 PrimaryCount = 5;
    constexpr int32 DerivedRows = 4;
    constexpr float ArrowOutset = 46.f;
    auto* Root = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PartyFormation"));
    auto* Fit = Tree->ConstructWidget<UScaleBox>();
    Fit->SetStretch(EStretch::ScaleToFit);
    Fit->SetContent(Sized(Tree, Root, 1004, 376));
    Tree->RootWidget = Fit;

    auto* Prev = ICGameplayLayout::CreateGiftPageArrow(Tree, TEXT("BTN_PartyPrev"), false);
    Prev->SetRenderTranslation(FVector2D(-ArrowOutset, 0));
    auto* PrevSlot = Root->AddChildToHorizontalBox(Sized(Tree, Prev, 54, 52));
    PrevSlot->SetVerticalAlignment(VAlign_Center);

    const auto MakePanel = [Tree](FName Name, UVerticalBox*& Column)
    {
        auto* Panel = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
        Panel->SetBrush(FSlateRoundedBoxBrush(Paper, 13.f));
        Panel->SetPadding(FMargin(13, 11));
        Column = Tree->ConstructWidget<UVerticalBox>();
        Panel->SetContent(Column);
        return Panel;
    };
    auto* PortraitColumn = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PartyPortraitPanel"));
    auto* PortraitSlot = Root->AddChildToHorizontalBox(Sized(Tree, PortraitColumn, 226, 0));
    PortraitSlot->SetPadding(FMargin(0, 0, 10, 0));
    auto* PortraitFrame = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PartyPortraitFrame"));
    PortraitFrame->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.89f, .84f, .95f, .87f), 13.f));
    PortraitFrame->SetPadding(FMargin(12, 8));
    PortraitFrame->SetClipping(EWidgetClipping::ClipToBoundsAlways);
    PortraitColumn->AddChildToVerticalBox(PortraitFrame)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Portrait = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_PartyMember"));
    Portrait->SetRenderScale(FVector2D(1.42f));
    Portrait->SetRenderTransformPivot(FVector2D(.5f, .27f));
    auto* PortraitFit = Tree->ConstructWidget<UScaleBox>();
    PortraitFit->SetStretch(EStretch::ScaleToFit);
    PortraitFit->SetContent(Portrait);
    PortraitFrame->SetContent(PortraitFit);

    auto* MemberName = Text(Tree, TEXT("TXT_PartyMember"), FText::GetEmpty(), 22);
    MemberName->SetJustification(ETextJustify::Center);
    MemberName->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    auto* NamePlate = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PartyNamePlate"));
    NamePlate->SetBrush(FSlateRoundedBoxBrush(Paper, 10.f));
    NamePlate->SetPadding(FMargin(12, 10));
    NamePlate->SetContent(MemberName);
    PortraitColumn->AddChildToVerticalBox(NamePlate)->SetPadding(FMargin(0, 8, 0, 0));

    auto* Details = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CharacterDetails"));
    Root->AddChildToHorizontalBox(Details)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    UVerticalBox *Stats, *Pet, *Skills;
    auto* StatsSlot = Details->AddChildToHorizontalBox(MakePanel(TEXT("StatsGrid"), Stats));
    StatsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    StatsSlot->SetPadding(FMargin(0, 0, 10, 0));
    auto* Resources = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ResourcesGroup"));
    Add(Stats, Resources, 14);
    const auto AddStatGroup = [Tree, Stats](FName GridName, FName HeadingName, const TCHAR* TextKey, int32 RowCount, float BottomPadding)
    {
        auto* Heading = Text(Tree, HeadingName, ICText::Get(TextKey), 16);
        Heading->SetFont(ICFrontendLayout::Font(16, true));
        Add(Stats, Heading, 4);
        auto* Grid = Tree->ConstructWidget<UGridPanel>(UGridPanel::StaticClass(), GridName);
        Grid->SetColumnFill(0, 1.f);
        Grid->SetColumnFill(1, 1.f);
        for (int32 Row = 0; Row < RowCount; ++Row) Grid->SetRowFill(Row, 1.f);
        auto* GridSlot = Stats->AddChildToVerticalBox(Grid);
        FSlateChildSize Fill(ESlateSizeRule::Fill);
        Fill.Value = static_cast<float>(RowCount);
        GridSlot->SetSize(Fill);
        GridSlot->SetPadding(FMargin(0, 0, 0, BottomPadding));
        return Grid;
    };
    auto* Attributes = AddStatGroup(TEXT("AttributesGroup"), TEXT("AttributesHeading"), TEXT("SystemMainStats"), PrimaryRows, 11);
    auto* Derived = AddStatGroup(TEXT("CombatGroup"), TEXT("DerivedHeading"), TEXT("PartyDerivedStats"), DerivedRows, 0);

    auto* Right = Tree->ConstructWidget<UVerticalBox>();
    Details->AddChildToHorizontalBox(Sized(Tree, Right, 254, 0));
    Right->AddChildToVerticalBox(MakePanel(TEXT("EquippedPet"), Pet))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Add(Pet, Text(Tree, TEXT("PetHeading"), ICText::Get(TEXT("PartyEquippedPet")), 18), 6);
    auto* PetBody = Tree->ConstructWidget<UVerticalBox>();
    Pet->AddChildToVerticalBox(PetBody)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* PetArt = Tree->ConstructWidget<UOverlay>();
    PetBody->AddChildToVerticalBox(PetArt)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* PetImage = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_Pet"));
    auto* PetFit = Tree->ConstructWidget<UScaleBox>();PetFit->SetStretch(EStretch::ScaleToFit);PetFit->SetContent(PetImage);
    PetArt->AddChildToOverlay(PetFit);
    auto* EmptyPet = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("EmptyPetBadge"));
    EmptyPet->SetWidthOverride(116);
    EmptyPet->SetHeightOverride(116);
    auto* EmptySlot = PetArt->AddChildToOverlay(EmptyPet);
    EmptySlot->SetHorizontalAlignment(HAlign_Center);
    EmptySlot->SetVerticalAlignment(VAlign_Center);
    auto* Badge = Tree->ConstructWidget<UBorder>();
    Badge->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.84f, .78f, .92f), 10.f));
    Badge->SetPadding(FMargin(17));
    EmptyPet->SetContent(Badge);
    auto* Dragon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_EmptyPet"));
    Dragon->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr, TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Party/T_IC_PartyEmptyPet.T_IC_PartyEmptyPet")));
    Dragon->SetColorAndOpacity(FLinearColor::FromSRGBColor(FColor(108, 86, 148)));
    Dragon->SetVisibility(ESlateVisibility::HitTestInvisible);
    Badge->SetContent(Dragon);
    auto* PetName = Text(Tree, TEXT("TXT_PetName"), FText::GetEmpty(), 18);
    PetName->SetJustification(ETextJustify::Center);PetName->SetAutoWrapText(true);
    Add(PetBody, PetName, 0);
    auto* SkillPanel = MakePanel(TEXT("PartySkillPanel"), Skills);
    SkillPanel->SetPadding(FMargin(8, 11));
    SkillPanel->SetVerticalAlignment(VAlign_Center);
    auto* SkillsSlot = Right->AddChildToVerticalBox(Sized(Tree, SkillPanel, 0, 127));
    SkillsSlot->SetPadding(FMargin(0, 10, 0, 0));
    auto* PlayerSkills = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PartyPlayerSkills"));
    auto* PlayerSkillsSlot = Skills->AddChildToVerticalBox(PlayerSkills);
    PlayerSkillsSlot->SetHorizontalAlignment(HAlign_Center);
    for (int32 Index = 0; Index < 4; ++Index)
    {
        const auto ImageName = FName(*FString::Printf(TEXT("IMG_PartySkill%d"), Index));
        auto* Icon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), ImageName);
        auto* Cell = Tree->ConstructWidget<UBorder>();
        Cell->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.77f,.69f,.88f,.34f),8.f));
        Cell->SetPadding(FMargin(2));Cell->SetContent(Icon);
        auto* SkillColumn = Tree->ConstructWidget<UVerticalBox>();
        Add(SkillColumn, Sized(Tree, Cell, 57, 57), 4);
        const FName Name(*FString::Printf(TEXT("TXT_PartySkill%d"), Index));
        auto* SkillLabel = Text(Tree, Name, FText::GetEmpty(), 12);
        SkillLabel->SetAutoWrapText(true);
        SkillLabel->SetWrapTextAt(57.f);
        SkillLabel->SetWrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
        SkillLabel->SetJustification(ETextJustify::Center);
        Add(SkillColumn, SkillLabel, 0);
        PlayerSkills->AddChildToHorizontalBox(Sized(Tree, SkillColumn, 57, 0))->SetPadding(FMargin(Index == 0 ? 0.f : 2.f, 0, 0, 0));
    }
    auto* Companion = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PartyCompanionSkill"));
    Add(Skills, Companion, 0);
    auto* SkillIcon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_CompanionSkill"));
    Companion->AddChildToHorizontalBox(Sized(Tree, SkillIcon, 62, 62))->SetPadding(FMargin(3, 0, 9, 0));
    auto* SkillName = Text(Tree, TEXT("TXT_CompanionSkill"), FText::GetEmpty(), 17);
    SkillName->SetAutoWrapText(true);
    auto* SkillNameSlot = Companion->AddChildToHorizontalBox(SkillName);
    SkillNameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));SkillNameSlot->SetVerticalAlignment(VAlign_Center);

    auto* Next = ICGameplayLayout::CreateGiftPageArrow(Tree, TEXT("BTN_PartyNext"), true);
    Next->SetRenderTranslation(FVector2D(ArrowOutset, 0));
    Root->AddChildToHorizontalBox(Sized(Tree, Next, 54, 52))->SetVerticalAlignment(VAlign_Center);

    const FText Labels[] = {FText::AsCultureInvariant(TEXT("HP")), FText::AsCultureInvariant(TEXT("MP")), FText::AsCultureInvariant(TEXT("SP")),
        ICText::Get(TEXT("PartyStatSTR")), ICText::Get(TEXT("PartyStatDEX")), ICText::Get(TEXT("PartyStatINT")),
        ICText::Get(TEXT("PartyStatCON")), ICText::Get(TEXT("PartyStatLUK")),
        ICText::Get(TEXT("PartyPhysicalAttack")), ICText::Get(TEXT("PartyMagicAttack")), ICText::Get(TEXT("PartyDefense")),
        ICText::Get(TEXT("PartyMoveSpeed")), ICText::Get(TEXT("SystemAttackSpeed")), ICText::Get(TEXT("SystemCriticalChance")),
        ICText::Get(TEXT("SystemCriticalDamage")), ICText::Get(TEXT("SystemAutoDodge"))};
    const FLinearColor BarColors[] = {FLinearColor(.48f,.16f,.29f), FLinearColor(.18f,.24f,.54f), FLinearColor(.14f,.34f,.25f)};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(StatKeys); ++Index)
    {
        auto* Label = Text(Tree, FName(*FString::Printf(TEXT("LABEL_%s"), StatKeys[Index])), Labels[Index], 15);
        auto* Value = Text(Tree, FName(*FString::Printf(TEXT("STAT_%s"), StatKeys[Index])), FText::GetEmpty(), 15);
        Value->SetFont(ICFrontendLayout::Font(15, true));
        const FName RowName(*FString::Printf(TEXT("ROW_%s"), StatKeys[Index]));
        if (Index < ResourceCount)
        {
            auto* Resource = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), RowName);
            auto* Slot = Resources->AddChildToHorizontalBox(Resource);
            Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
            Slot->SetPadding(FMargin(0, 0, 7, 0));
            Add(Resource, Label, 1); Add(Resource, Value, 4);
            auto* Bar = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), FName(*FString::Printf(TEXT("BAR_%s"), StatKeys[Index])));
            Bar->SetFillColorAndOpacity(BarColors[Index]); Add(Resource, Sized(Tree, Bar, 0, 4), 0);
            continue;
        }
        auto* Line = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), RowName);
        auto* Row = Tree->ConstructWidget<UHorizontalBox>();
        auto* Caption = Row->AddChildToHorizontalBox(Label);
        Caption->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Caption->SetPadding(FMargin(0, 0, 6, 0));
        Row->AddChildToHorizontalBox(Value);
        auto* RowContent = Line->AddChildToVerticalBox(Row);
        RowContent->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        RowContent->SetVerticalAlignment(VAlign_Center);
        auto* Rule = Tree->ConstructWidget<UBorder>();
        Rule->SetBrushColor(FLinearColor(.39f,.28f,.59f,.22f));
        Add(Line, Sized(Tree, Rule, 0, 1), 1);
        const bool bPrimary = Index < ResourceCount + PrimaryCount;
        const int32 Offset = Index - (bPrimary ? ResourceCount : ResourceCount + PrimaryCount);
        const int32 Rows = bPrimary ? PrimaryRows : DerivedRows;
        const int32 Column = Offset / Rows;
        auto* Placement = (bPrimary ? Attributes : Derived)->AddChildToGrid(Line, Offset % Rows, Column);
        Placement->SetHorizontalAlignment(HAlign_Fill);
        Placement->SetVerticalAlignment(VAlign_Fill);
        Placement->SetPadding(FMargin(Column == 0 ? 0.f : 7.f, 0.f, Column == 0 ? 7.f : 0.f, 1.f));
    }
    return true;
}
UICPartyMenuWidget::UICPartyMenuWidget(const FObjectInitializer& Initializer):Super(Initializer)
{
    ProfileTable=TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/IsekaiClass/Data/DataTable/Character/DT_IC_CharacterProfile.DT_IC_CharacterProfile")));
}
void UICPartyMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if(auto* Prev=Cast<UButton>(GetWidgetFromName(TEXT("BTN_PartyPrev"))))Prev->OnClicked.AddUniqueDynamic(this,&ThisClass::PreviousMember);
    if(auto* Next=Cast<UButton>(GetWidgetFromName(TEXT("BTN_PartyNext"))))Next->OnClicked.AddUniqueDynamic(this,&ThisClass::NextMember);
    RefreshParty();
}
void UICPartyMenuWidget::PreviousMember(){MoveSelection(-1);}
void UICPartyMenuWidget::NextMember(){MoveSelection(1);}
void UICPartyMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();BoundState=GetGameInstance()?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    if(BoundState){BoundState->OnCharacterChanged.AddUniqueDynamic(this,&ThisClass::CharacterChanged);BoundState->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::RefreshParty);}
    RefreshParty();
}
void UICPartyMenuWidget::NativeDestruct()
{
    if(BoundState){BoundState->OnCharacterChanged.RemoveDynamic(this,&ThisClass::CharacterChanged);BoundState->OnWorldRestored.RemoveDynamic(this,&ThisClass::RefreshParty);BoundState=nullptr;}
    Super::NativeDestruct();
}
void UICPartyMenuWidget::CharacterChanged(FName){RefreshParty();}
void UICPartyMenuWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{Super::NativeTick(Geometry,DeltaSeconds);StatusRefreshAt-=DeltaSeconds;if(StatusRefreshAt<=0){StatusRefreshAt=.25f;RefreshDetails();}}
void UICPartyMenuWidget::RefreshParty()
{
    if(bRefreshing)return;TGuardValue<bool> Guard(bRefreshing,true);
    auto* State=GetGameInstance()?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    const auto Data=State?State->ExportState():FICWorldState();Members.Reset();
    if(Data.Characters.Contains(UICWorldStateSubsystem::PlayerId()))Members.Add(UICWorldStateSubsystem::PlayerId());
    for(int32 PartySlot=0;PartySlot<3;++PartySlot)for(const auto& Pair:Data.Characters)
        if(Pair.Value.Kind==EICCharacterKind::Recruitable&&Pair.Value.Mode==EICCharacterMode::Companion&&Pair.Value.PartySlot==PartySlot)
        {Members.Add(Pair.Key);break;}
    const int32 Previous=Members.IndexOfByKey(SelectedCharacter);SelectedIndex=Members.IsEmpty()?INDEX_NONE:Previous!=INDEX_NONE?Previous:FMath::Clamp(SelectedIndex,0,Members.Num()-1);
    SelectedCharacter=Members.IsValidIndex(SelectedIndex)?Members[SelectedIndex]:NAME_None;
    RefreshMemberPresentation();
    RefreshDetails();
}
bool UICPartyMenuWidget::SelectMember(int32 Index)
{
    if(!Members.IsValidIndex(Index))return false;
    SelectedIndex=Index;SelectedCharacter=Members[Index];RefreshParty();return true;
}
bool UICPartyMenuWidget::MoveSelection(int32 Direction){return SelectMember(SelectedIndex+Direction);}
void UICPartyMenuWidget::RefreshMemberPresentation()
{
    auto* Game=GetGameInstance();
    auto* Codex=Game?Game->GetSubsystem<UICCodexSubsystem>():nullptr;
    auto* Definitions=Game?Game->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    const bool bSelected=Codex&&Definitions&&!SelectedCharacter.IsNone();
    const bool bPlayer=bSelected&&SelectedCharacter==UICWorldStateSubsystem::PlayerId();
    if(auto* Prev=Cast<UButton>(GetWidgetFromName(TEXT("BTN_PartyPrev"))))
    {
        const bool bCanGoBack = bSelected && SelectedIndex > 0;
        Prev->SetVisibility(bCanGoBack ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
        Prev->SetIsEnabled(bCanGoBack);
        Prev->SetToolTipText(bCanGoBack ? ICText::Get(TEXT("PartyPreviousMember")) : FText::GetEmpty());
    }
    if(auto* Next=Cast<UButton>(GetWidgetFromName(TEXT("BTN_PartyNext"))))
    {
        const bool bCanGoForward = bSelected && SelectedIndex + 1 < Members.Num();
        Next->SetVisibility(bCanGoForward ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
        Next->SetIsEnabled(bCanGoForward);
        Next->SetToolTipText(bCanGoForward ? ICText::Get(TEXT("PartyNextMember")) : FText::GetEmpty());
    }
    if(auto* Portrait=Cast<UImage>(GetWidgetFromName(TEXT("IMG_PartyMember"))))
        Portrait->SetBrushFromTexture(bSelected?Codex->CharacterPortrait(SelectedCharacter):nullptr,true);
    const FText Name = bSelected ? Codex->CharacterName(SelectedCharacter) : FText::GetEmpty();
    SetText(this, TEXT("TXT_PartyMember"), Name);
    if (auto* NamePlate = GetWidgetFromName(TEXT("PartyNamePlate"))) NamePlate->SetToolTipText(Name);
    if(auto* Skills=GetWidgetFromName(TEXT("PartyPlayerSkills")))Skills->SetVisibility(bPlayer?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
    if(auto* Skills=GetWidgetFromName(TEXT("PartyCompanionSkill")))Skills->SetVisibility(bSelected&&!bPlayer?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(!bSelected)return;
    FICDefinitionResult Lookup;
    if(bPlayer)
    {
        const auto Equipped=Codex->EquippedSkills();
        const TCHAR* Families[]={TEXT("BagSword"),TEXT("BagBow"),TEXT("BagStaff"),TEXT("BagWand")};
        for(int32 Index=0;Index<4;++Index)
        {
            const auto* Skill=Equipped.IsValidIndex(Index)&&!Equipped[Index].IsNone()?Definitions->Find<FICSkillRow>(Equipped[Index],Lookup):nullptr;
            const FText SkillName = Skill ? Codex->DefinitionText(Skill->NameKey, Skill->ID) : FText::GetEmpty();
            SetText(this, *FString::Printf(TEXT("TXT_PartySkill%d"), Index), SkillName);
            if(auto* Icon=Cast<UImage>(GetWidgetFromName(FName(*FString::Printf(TEXT("IMG_PartySkill%d"),Index)))))
            {
                auto* Texture=Skill?Skill->Presentation.Icon.LoadSynchronous():nullptr;
                Icon->SetBrushFromTexture(Texture);
                Icon->SetVisibility(Texture?ESlateVisibility::Visible:ESlateVisibility::Hidden);
                Icon->GetParent()->SetToolTipText(FText::Format(FText::AsCultureInvariant(TEXT("{0} · {1}")),ICText::Get(Families[Index]),
                    Skill ? SkillName : ICText::Get(TEXT("SystemNone"))));
            }
        }
        return;
    }
    const auto* NPC=Definitions->Find<FICNPCRow>(SelectedCharacter,Lookup);
    const auto* Recruit=NPC?Definitions->Find<FICRecruitCombatRow>(NPC->RecruitCombatID,Lookup):nullptr;
    const auto* Skill=Recruit?Definitions->Find<FICSkillRow>(Recruit->UniqueSkillID,Lookup):nullptr;
    SetText(this,TEXT("TXT_CompanionSkill"),Skill?Codex->DefinitionText(Skill->NameKey,Skill->ID):ICText::Get(TEXT("SystemNone")));
    if(auto* Icon=Cast<UImage>(GetWidgetFromName(TEXT("IMG_CompanionSkill"))))
    {
        auto* Texture=Skill?Skill->Presentation.Icon.LoadSynchronous():nullptr;
        Icon->SetBrushFromTexture(Texture);
        Icon->SetVisibility(Texture?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
    }
}
void UICPartyMenuWidget::RefreshDetails()
{
    auto* GI=GetGameInstance();auto* State=GI?GI->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    const bool HasCharacter=State&&!SelectedCharacter.IsNone()&&State->GetStoredCharacter(SelectedCharacter);
    if(auto* Details=GetWidgetFromName(TEXT("CharacterDetails")))Details->SetVisibility(HasCharacter?ESlateVisibility::Visible:ESlateVisibility::Hidden);
    if(!HasCharacter)return;
    const bool Player=SelectedCharacter==UICWorldStateSubsystem::PlayerId();const auto Snapshot=State->GetSnapshot(SelectedCharacter);
    auto* Codex = GI->GetSubsystem<UICCodexSubsystem>();
    const int32 Pet = Codex->GetEquippedPet(SelectedCharacter);
    const bool bHasPet = Pet >= 0;
    if (auto* PetName = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_PetName"))))
    {
        PetName->SetText(bHasPet ? Codex->PetName(Pet) : FText::GetEmpty());
        PetName->SetVisibility(bHasPet ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
    if (auto* EmptyPet = GetWidgetFromName(TEXT("EmptyPetBadge")))
        EmptyPet->SetVisibility(bHasPet ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    if (auto* Image = Cast<UImage>(GetWidgetFromName(TEXT("IMG_Pet"))))
    {
        auto* Portrait = bHasPet ? Codex->GetEquippedPetPortrait(SelectedCharacter) : nullptr;
        Image->SetBrushFromTexture(Portrait,true);
        Image->SetVisibility(Portrait ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        if (auto* Box = Image->GetParent()) Box->SetVisibility(Portrait ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
    const UICAbilitySystemComponent* ASC=nullptr;
    for(TActorIterator<AICCharacterBase> It(GetWorld());It;++It)if(It->GetCharacterID()==SelectedCharacter){ASC=It->GetICAbilitySystem();break;}
    const auto Live=ASC?ASC->Capture():Snapshot;
    const double Main[]={double(Snapshot.MainStats.STR),double(Snapshot.MainStats.DEX),double(Snapshot.MainStats.INT),double(Snapshot.MainStats.CON),double(Snapshot.MainStats.LUK)};
    const EICStat Stats[]={EICStat::STR,EICStat::DEX,EICStat::INT,EICStat::CON,EICStat::LUK,EICStat::PhysicalAttack,EICStat::MagicAttack,EICStat::Defense,EICStat::MoveSpeed,
        EICStat::AttackSpeed,EICStat::CriticalChance,EICStat::CriticalMultiplier,EICStat::AutoDodgeChance};
    for(int32 Index=0;Index<UE_ARRAY_COUNT(StatKeys);++Index)
    {
        FText Value;
        if(Index<3)
        {
            const float Current[]={Live.HP,Live.MP,Live.SP},Max[]={Live.MaxHP,Live.MaxMP,Live.MaxSP};
            Value=FText::Format(FText::AsCultureInvariant(TEXT("{0} / {1}")),FText::AsNumber(FMath::FloorToInt(Current[Index])),FText::AsNumber(FMath::FloorToInt(Max[Index])));
            if (auto* Bar = Cast<UProgressBar>(GetWidgetFromName(FName(*FString::Printf(TEXT("BAR_%s"), StatKeys[Index])))))
                Bar->SetPercent(Max[Index] > 0 ? FMath::Clamp(Current[Index] / Max[Index], 0.f, 1.f) : 0.f);
        }
        else if(ASC)
        {
            const auto Stat=Stats[Index-3];const double Current=ASC->Stat(Stat);
            FNumberFormattingOptions Decimals;Decimals.SetMaximumFractionalDigits(2);
            if(Stat==EICStat::CriticalChance||Stat==EICStat::AutoDodgeChance)Value=FText::AsPercent(Current,&Decimals);
            else if(Stat==EICStat::AttackSpeed||Stat==EICStat::CriticalMultiplier)
                Value=FText::Format(FText::AsCultureInvariant(TEXT("×{0}")),FText::AsNumber(Current,&Decimals));
            else Value=FText::AsNumber(FMath::RoundToInt(Current));
        }
        else if(Index<8)Value=FText::AsNumber(FMath::RoundToInt(Main[Index-3]));
        else Value=FText::AsCultureInvariant(TEXT("—"));
        SetText(this,*FString::Printf(TEXT("STAT_%s"),StatKeys[Index]),Value);
    }
    if(auto* SP=GetWidgetFromName(TEXT("ROW_SP")))SP->SetVisibility(Player?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
}
