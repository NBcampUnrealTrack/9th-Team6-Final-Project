#include "UI/Codex/ICPetActivitiesWidget.h"
#include "Life/Crafting/ICPetEssenceCombiner.h"
#include "Core/Controller/ICPlayerController.h"
#include "Codex/ICPetFence.h"
#include "EngineUtils.h"
#include "Components/Image.h"

#include "Blueprint/WidgetTree.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICLocalization.h"
#include "Engine/LocalPlayer.h"
#include "Settings/ICGameUserSettings.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "World/ICAtlasCatalog.h"
#include "World/State/ICWorldStateSubsystem.h"

void UICPetActivitiesWidget::SetCombiner(AICPetEssenceCombiner* Actor) { Combiner=Actor; }

UICPetActivitiesWidget* UICPetActivitiesWidget::Create(APlayerController* Controller, EICPetPanel InMode)
{
    const auto Class = LoadClass<UICPetActivitiesWidget>(nullptr, InMode==EICPetPanel::Synthesis?TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PetSynthesizer.WBP_IC_PetSynthesizer_C"):TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PetActivities.WBP_IC_PetActivities_C"));
    auto* Widget = Controller && Class ? CreateWidget<UICPetActivitiesWidget>(Controller, Class) : nullptr;
    if (!Widget || !Widget->Heading || !Widget->First || !Widget->PrimaryButton || !Widget->Notice) return nullptr;
    Widget->Mode = InMode;
    Widget->PresentFrame();
    Widget->RefreshChoices();
    return Widget;
}

void UICPetActivitiesWidget::PresentFrame()
{
    const bool bPopup = Fence.IsValid() || Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Synthesis;
    if (auto* Backdrop = GetWidgetFromName(TEXT("PetBackdrop")))
        Backdrop->SetVisibility(bPopup ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (auto* Frame = Cast<USizeBox>(GetWidgetFromName(TEXT("PetFrame"))))
    {
        auto* FrameSlot = CastChecked<UOverlaySlot>(Frame->Slot);
        FrameSlot->SetHorizontalAlignment(bPopup ? HAlign_Center : HAlign_Fill);
        FrameSlot->SetVerticalAlignment(bPopup ? VAlign_Center : VAlign_Top);
        if (bPopup) Frame->SetWidthOverride(540);
    }
}

FText UICPetActivitiesWidget::Text(const TCHAR* Korean) const
{
    return ICLocalization::Localize(FText::FromString(Korean));
}

// Editor authoring only: the resulting tree is saved into the WBP and remains editable.
void UICPetActivitiesWidget::BuildLayout(UWidgetTree* Tree)
{
    auto* Root=Tree->ConstructWidget<UOverlay>();Tree->RootWidget=Root;
    auto* Shade=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("PetBackdrop"));
    Shade->SetBrushColor(FLinearColor(0,0,0,.75f));
    auto* ShadeSlot=Root->AddChildToOverlay(Shade);ShadeSlot->SetHorizontalAlignment(HAlign_Fill);ShadeSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Frame=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("PetFrame"));Root->AddChildToOverlay(Frame);
    auto* Card=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("PetCard"));
    Card->SetPadding(FMargin(20));Card->SetBrushColor(FLinearColor(.025f,.055f,.025f,.96f));Frame->SetContent(Card);
    auto* Rows=Tree->ConstructWidget<UVerticalBox>();Card->SetContent(Rows);
    const auto Add=[Rows](UWidget* Child){Rows->AddChildToVerticalBox(Child)->SetPadding(FMargin(0,0,0,9));};
    const auto Label=[Tree](FName Name,int32 Size){auto* W=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);W->SetFont(ICFrontendLayout::Font(Size,Size>=21));W->SetAutoWrapText(true);return W;};
    Add(Label(TEXT("PetHeading"),22));Add(Label(TEXT("PetDetail"),17));Add(Label(TEXT("PetRosterCount"),16));
    auto* Photo=Tree->ConstructWidget<USizeBox>();auto* Fit=Tree->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);
    Fit->SetContent(Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("PetPortrait")));Photo->SetWidthOverride(180);Photo->SetHeightOverride(140);Photo->SetContent(Fit);Add(Photo);
    CastChecked<UVerticalBoxSlot>(Photo->Slot)->SetHorizontalAlignment(HAlign_Center);
    auto* Parents=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("BreedParents"));
    Parents->SetVisibility(ESlateVisibility::Collapsed);Add(Parents);
    for(int32 Index=0;Index<2;++Index)
    {
        auto* ParentCard=Tree->ConstructWidget<UVerticalBox>();
        auto* Slot=Parents->AddChildToHorizontalBox(ParentCard);
        Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Slot->SetPadding(FMargin(0,0,12,0));
        auto* ParentFrame=Tree->ConstructWidget<USizeBox>();ParentFrame->SetHeightOverride(90);ParentFrame->SetWidthOverride(90);
        const FName ImageName(*FString::Printf(TEXT("BreedParentImage%d"),Index));
        ParentFrame->SetContent(Tree->ConstructWidget<UImage>(UImage::StaticClass(),ImageName));
        ParentCard->AddChildToVerticalBox(ParentFrame)->SetHorizontalAlignment(HAlign_Center);
        const FName LabelName(*FString::Printf(TEXT("BreedParentName%d"),Index));
        auto* Name=Label(LabelName,16);Name->SetJustification(ETextJustify::Center);ParentCard->AddChildToVerticalBox(Name);
    }
    Add(Tree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(),TEXT("PetFirst")));
    Add(Tree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(),TEXT("PetSecond")));
    auto* Name=Tree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(),TEXT("PetName"));
    auto EditStyle=Name->GetWidgetStyle();EditStyle.TextStyle.SetFont(ICFrontendLayout::Font(17));Name->SetWidgetStyle(EditStyle);
    Name->SetHintText(ICLocalization::Localize(FText::FromString(TEXT("새끼 펫 이름 입력"))));Add(Name);
    const auto Button=[Tree,&Add,&Label](FName Name,FName LabelName,FText Caption)
    {
        auto* B=Tree->ConstructWidget<UButton>(UButton::StaticClass(),Name);
        auto* L=Label(LabelName,17);L->SetText(Caption);B->SetContent(L);Add(B);
    };
    Button(TEXT("PetPrimary"),TEXT("PetPrimaryLabel"),FText::GetEmpty());
    Button(TEXT("PetSecondary"),TEXT("PetSecondaryLabel"),FText::GetEmpty());
    Button(TEXT("PetCare"),TEXT("PetCareLabel"),ICText::Get(TEXT("PetCareButton")));
    Button(TEXT("PetFarm"),TEXT("PetFarmLabel"),FText::GetEmpty());
    Button(TEXT("PetClose"),TEXT("PetCloseLabel"),ICLocalization::Localize(FText::FromString(TEXT("닫기"))));
    Button(TEXT("PetRelease"),TEXT("PetReleaseLabel"),ICText::Get(TEXT("PetRosterRelease")));
    auto* Feedback=Label(TEXT("PetFeedback"),14);Feedback->SetColorAndOpacity(FLinearColor(1.f,.75f,.35f));Add(Feedback);
    auto* Notice=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("PetNotice"));Notice->SetBrushColor(FLinearColor(.04f,.07f,.04f));Notice->SetPadding(FMargin(20));
    auto* NoticeRows=Tree->ConstructWidget<UVerticalBox>();Notice->SetContent(NoticeRows);NoticeRows->AddChildToVerticalBox(Label(TEXT("PetNoticeText"),18));
    auto* Confirm=Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("PetConfirmRelease"));auto* ConfirmText=Label(TEXT("PetConfirmLabel"),17);ConfirmText->SetText(ICText::Get(TEXT("PetRosterConfirmRelease")));Confirm->SetContent(ConfirmText);NoticeRows->AddChildToVerticalBox(Confirm);
    auto* Dismiss=Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("PetDismissNotice"));auto* DismissText=Label(TEXT("PetDismissLabel"),17);DismissText->SetText(ICText::Get(TEXT("PetRosterCloseNotice")));Dismiss->SetContent(DismissText);NoticeRows->AddChildToVerticalBox(Dismiss);
    auto* NoticeFrame=Tree->ConstructWidget<USizeBox>();NoticeFrame->SetWidthOverride(500);NoticeFrame->SetContent(Notice);
    auto* NoticeSlot=Root->AddChildToOverlay(NoticeFrame);NoticeSlot->SetHorizontalAlignment(HAlign_Center);NoticeSlot->SetVerticalAlignment(VAlign_Center);Notice->SetVisibility(ESlateVisibility::Collapsed);
}

void UICPetActivitiesWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    Heading=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetHeading")));Detail=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetDetail")));
    Feedback=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetFeedback")));RosterCount=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetRosterCount")));
    PrimaryLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetPrimaryLabel")));SecondaryLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetSecondaryLabel")));FarmLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetFarmLabel")));
    First=Cast<UComboBoxString>(GetWidgetFromName(TEXT("PetFirst")));Second=Cast<UComboBoxString>(GetWidgetFromName(TEXT("PetSecond")));
    NameBox=Cast<UEditableTextBox>(GetWidgetFromName(TEXT("PetName")));Portrait=Cast<UImage>(GetWidgetFromName(TEXT("PetPortrait")));
    PrimaryButton=Cast<UButton>(GetWidgetFromName(TEXT("PetPrimary")));SecondaryButton=Cast<UButton>(GetWidgetFromName(TEXT("PetSecondary")));
    CareButton=Cast<UButton>(GetWidgetFromName(TEXT("PetCare")));FarmButton=Cast<UButton>(GetWidgetFromName(TEXT("PetFarm")));CloseButton=Cast<UButton>(GetWidgetFromName(TEXT("PetClose")));
    CareLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetCareLabel")));
    ReleaseButton=Cast<UButton>(GetWidgetFromName(TEXT("PetRelease")));ConfirmButton=Cast<UButton>(GetWidgetFromName(TEXT("PetConfirmRelease")));
    Notice=Cast<UBorder>(GetWidgetFromName(TEXT("PetNotice")));NoticeText=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetNoticeText")));
    if(!ensure(Heading&&Detail&&Feedback&&RosterCount&&PrimaryLabel&&SecondaryLabel&&FarmLabel&&First&&Second&&NameBox&&Portrait&&PrimaryButton&&SecondaryButton&&CareButton&&FarmButton&&CloseButton&&ReleaseButton&&ConfirmButton&&Notice&&NoticeText))return;
    for(auto* Combo:{First.Get(),Second.Get()})Combo->OnGenerateWidgetEvent.BindDynamic(this,&ThisClass::ChoiceLabel);
    PrimaryButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Primary);SecondaryButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Secondary);
    CareButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Care);FarmButton->OnClicked.AddUniqueDynamic(this,&ThisClass::FarmWork);
    CloseButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Close);ReleaseButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Release);
    ConfirmButton->OnClicked.AddUniqueDynamic(this,&ThisClass::ConfirmRelease);
    if(auto* Dismiss=Cast<UButton>(GetWidgetFromName(TEXT("PetDismissNotice"))))Dismiss->OnClicked.AddUniqueDynamic(this,&ThisClass::DismissNotice);
    SetIsFocusable(true);
}

UWidget* UICPetActivitiesWidget::ChoiceLabel(FString Value)
{
    auto* Label = NewObject<UTextBlock>(this);
    Label->SetFont(ICFrontendLayout::Font(16));
    Label->SetText(FText::AsCultureInvariant(Value));
    return Label;
}

void UICPetActivitiesWidget::SetFence(FGuid ID)
{
    Fence = ID;
    PresentFrame();
    RefreshChoices();
}

bool UICPetActivitiesWidget::CanUseRanch() const
{
    if (!Fence.IsValid() || !GetWorld()) return false;
    const auto* Player = Cast<AICPlayerController>(GetOwningPlayer());
    for (TActorIterator<AICPetFence> It(GetWorld()); It; ++It)
        if (It->PieceID == Fence && It->CanUse(Player)) return true;
    return false;
}

void UICPetActivitiesWidget::OpenRanchPage(EICPetPanel Page)
{
    if (!CanUseRanch()) { ShowNotice(ICText::Get(TEXT("PetRosterUnavailable"))); return; }
    Mode = Page;
    Feedback->SetText(FText::GetEmpty());
    RefreshChoices();
}

void UICPetActivitiesWidget::SetCompanion(FName ID)
{
    if (Member == ID) return;
    Member = ID;
    RefreshChoices();
}

void UICPetActivitiesWidget::RefreshChoices()
{
    if (!First || !GetGameInstance()) return;
    auto* Codex = GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    auto* Activities = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const FString ChosenFirst = First->GetSelectedOption();
    const FString ChosenSecond = Second->GetSelectedOption();
    First->ClearOptions();
    Second->ClearOptions();
    IDs.Reset();
    Pets.Reset();
    FICDefinitionResult SkillLookup;
    switch (Mode)
    {
        case EICPetPanel::Tracking:
            IDs = Activities->TrackingRegions();
            for (const FName ID : IDs) First->AddOption(ICAtlas::Region(ID)->GetDisplayName().ToString());
            Pets = Activities->IdlePets();
            break;
        case EICPetPanel::Breeding:
            Pets=Activities->IdlePets();
            break;
        case EICPetPanel::Skills:
            for (FName ID : Codex->SkillCells()) if (Codex->IsSkillUnlocked(ID)) IDs.Add(ID);
            for (FName ID : IDs)
                if (const auto* Skill = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICSkillRow>(ID, SkillLookup))
                    First->AddOption(Codex->DefinitionText(Skill->NameKey, ID).ToString() + TEXT(" · ") + ID.ToString());
            break;
        case EICPetPanel::Synthesis:
            for(const auto* Pet:Codex->PetSpecies())Pets.Add(Pet->PetCodexIndex);
            break;
        case EICPetPanel::Equipment:
            Pets = Activities->OwnedPets();IDs=Codex->GetPartyMembers();
            for(FName ID:IDs)Second->AddOption(Codex->CharacterName(ID).ToString());
            break;
    }
    for (const int32 Pet : Pets)
    {
        const FString Caption = FString::Printf(TEXT("%s  #%d"), *Codex->PetName(Pet).ToString(), Pet);
        if (Mode != EICPetPanel::Tracking) First->AddOption(Caption);
        if (Mode == EICPetPanel::Tracking || Mode == EICPetPanel::Breeding) Second->AddOption(Caption);
    }
    if (First->FindOptionIndex(ChosenFirst) != INDEX_NONE) First->SetSelectedOption(ChosenFirst);
    else if (First->GetOptionCount()) First->SetSelectedIndex(0);
    if (Second->FindOptionIndex(ChosenSecond) != INDEX_NONE) Second->SetSelectedOption(ChosenSecond);
    else if (Second->GetOptionCount()) Second->SetSelectedIndex((Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Synthesis) && Pets.Num() > 1 ? 1 : 0);
    ApplyPresentation();
}

void UICPetActivitiesWidget::ApplyPresentation()
{
    if (!First || !GetGameInstance()) return;
    auto* Codex = GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    auto* Activities = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const auto World = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
    const auto Clock = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock();
    bool bFirst = true, bSecond = false, bName = false, bPrimary = true, bSecondary = false;
    bool bCare = false, bFarm = false;
    if(Mode==EICPetPanel::Equipment&&IDs.IsValidIndex(Second->GetSelectedIndex()))Member=IDs[Second->GetSelectedIndex()];
    const int32 Count=Activities->OwnedPets().Num();
    RosterCount->SetText(FText::Format(ICText::Get(TEXT("PetRosterCount")),FText::AsNumber(Count)));
    RosterCount->SetVisibility(Mode==EICPetPanel::Skills?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
    const int32 Selected = Mode == EICPetPanel::Tracking ? Second->GetSelectedIndex() : First->GetSelectedIndex();
    const auto* Preview = Mode == EICPetPanel::Tracking && World.Codex.Tracking.ID.IsValid()
        ? Codex->FindPet(World.Codex.Tracking.Pet) : Pets.IsValidIndex(Selected) ? Codex->FindPet(Pets[Selected]) : nullptr;
    Portrait->SetBrushFromTexture(Preview?Preview->Portrait.LoadSynchronous():nullptr,true);
    Portrait->SetVisibility(Preview&&Mode!=EICPetPanel::Breeding?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(auto* Parents=GetWidgetFromName(TEXT("BreedParents")))
        Parents->SetVisibility(Mode==EICPetPanel::Breeding?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    ReleaseButton->SetVisibility(Mode==EICPetPanel::Equipment&&!Pets.IsEmpty()?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    switch (Mode)
    {
        case EICPetPanel::Synthesis:
            Heading->SetText(ICText::Get(TEXT("PetRosterMachine")));
            Detail->SetText(FText::Format(ICText::Get(TEXT("PetRosterSynthesisInfo")),FText::AsNumber(Preview?Codex->GetPetEssence(Preview->PetCodexIndex):0)));
            PrimaryLabel->SetText(ICText::Get(TEXT("PetRosterSynthesize")));bPrimary=Preview!=nullptr;
            break;
        case EICPetPanel::Tracking:
        {
            Heading->SetText(ICText::Get(TEXT("PetRanchScout")));
            const auto& Job = World.Codex.Tracking;
            const bool bWorking = Job.ID.IsValid();
            const bool bReady = Activities->TrackingReady(Job);
            bFirst = bSecond = !bWorking;
            bPrimary = bReady || (!bWorking && !Pets.IsEmpty() && !IDs.IsEmpty());
            PrimaryLabel->SetText(Text(bReady ? TEXT("보상 받기") : TEXT("추적 보내기")));
            if (bWorking)
                Detail->SetText(bReady ? Text(TEXT("대기 펫이 돌아왔습니다.")) :
                    FText::Format(Text(TEXT("{0} 추적 중 · 약 {1}분 남음")), Codex->PetName(Job.Pet),
                        FText::AsNumber(FMath::CeilToInt((Job.ReadyAtSecond - Clock.PlaySecond) / 60))));
            else Detail->SetText(Text(IDs.IsEmpty() ? TEXT("열어 둔 포탈이 있는 지역에서 추적할 수 있습니다.") :
                TEXT("열린 지역과 장착하지 않은 펫을 선택하세요.")));
            break;
        }
        case EICPetPanel::Breeding:
        {
            Heading->SetText(ICText::Get(TEXT("PetRosterBreed")));
            const auto* Job=World.Codex.Breeding.Find(Fence);const bool Ready=Job&&Activities->BreedReady(*Job);
            const int32 FirstIndex=First->GetSelectedIndex(),SecondIndex=Second->GetSelectedIndex();
            const int32 ParentIDs[]={Job?Job->ParentA:Pets.IsValidIndex(FirstIndex)?Pets[FirstIndex]:INDEX_NONE,
                Job?Job->ParentB:Pets.IsValidIndex(SecondIndex)?Pets[SecondIndex]:INDEX_NONE};
            for(int32 Index=0;Index<2;++Index)
            {
                const auto* Parent=ParentIDs[Index]>=0?Codex->FindPet(ParentIDs[Index]):nullptr;
                auto* Texture=Parent?Parent->Portrait.LoadSynchronous():nullptr;
                if(auto* Image=Cast<UImage>(GetWidgetFromName(FName(*FString::Printf(TEXT("BreedParentImage%d"),Index)))))
                {
                    Image->SetBrushFromTexture(Texture);
                    Image->SetVisibility(Texture?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
                }
                if(auto* Name=Cast<UTextBlock>(GetWidgetFromName(FName(*FString::Printf(TEXT("BreedParentName%d"),Index)))))
                    Name->SetText(ICText::FormatText(Index==0?TEXT("SystemParentA"):TEXT("SystemParentB"),
                        Parent?Codex->PetName(ParentIDs[Index]):ICText::Get(TEXT("SystemNone"))));
            }
            bFirst=bSecond=!Job;bName=Ready;
            bPrimary=Ready||(!Job&&ParentIDs[0]>=0&&ParentIDs[1]>=0&&ParentIDs[0]!=ParentIDs[1]);bSecondary=Job&&!Ready;
            PrimaryLabel->SetText(ICText::Get(Ready?TEXT("PetRosterClaim"):TEXT("PetRosterBreedStart")));
            SecondaryLabel->SetText(ICText::Get(TEXT("PetRosterBreedCancel")));
            if(Job)
            {
                const int32 Minutes=FMath::CeilToInt(FMath::Max(0.,Job->ReadyAtMinute-Clock.GameMinute));
                Detail->SetText(Ready?ICText::Get(TEXT("PetRosterReady")):ICText::FormatText(TEXT("SystemBreedTime"),Minutes/1440,(Minutes/60)%24,Minutes%60));
            }
            else Detail->SetText(ICText::Get(TEXT("PetRosterBreedInfo")));
            break;
        }
        case EICPetPanel::Skills:
            Heading->SetText(Text(TEXT("플레이어 스킬")));
            Detail->SetText(Text(TEXT("획득한 스킬을 골라 해당 무기 슬롯에 설정하세요.")));
            PrimaryLabel->SetText(Text(TEXT("스킬 장착")));
            SecondaryLabel->SetText(Text(TEXT("스킬 해제")));
            bPrimary = bSecondary = !IDs.IsEmpty();
            break;
        case EICPetPanel::Equipment:
        {
            bSecond=true;const int32 Equipped = Codex->GetEquippedPet(Member);
            Heading->SetText(ICText::Get(Fence.IsValid() ? TEXT("PetRanchOwned") : TEXT("PetRosterManage")));
            if (Fence.IsValid())
            {
                bCare = bFarm = true;
                if (CareLabel) CareLabel->SetText(ICText::Get(TEXT("PetRanchBreed")));
                FarmLabel->SetText(ICText::Get(TEXT("PetRanchScout")));
            }
            Detail->SetText(FText::Format(ICText::Get(TEXT("PetRosterEquipmentInfo")),Codex->CharacterName(Member),Equipped>=0?Codex->PetName(Equipped):ICText::Get(TEXT("PetRosterNone")),Preview?Codex->PetBuffText(Preview->PetCodexIndex):FText::GetEmpty()));
            PrimaryLabel->SetText(Text(TEXT("펫 교체")));
            SecondaryLabel->SetText(Text(TEXT("장착 해제")));
            bPrimary = !Member.IsNone() && !Pets.IsEmpty();
            bSecondary = Equipped >= 0;
            break;
        }
    }
    First->SetVisibility(bFirst ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    Second->SetVisibility(bSecond ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    NameBox->SetVisibility(bName ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    PrimaryButton->SetVisibility(bPrimary ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    SecondaryButton->SetVisibility(bSecondary ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    CloseButton->SetVisibility(Fence.IsValid() || Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Synthesis ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (auto* Label = Cast<UTextBlock>(GetWidgetFromName(TEXT("PetCloseLabel"))))
        Label->SetText(Fence == AICPetFence::StarterRanchID() && Mode != EICPetPanel::Equipment ? ICText::Get(TEXT("PetRanchBack")) : ICText::Get(TEXT("PetRanchClose")));
    CareButton->SetVisibility(bCare ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    FarmButton->SetVisibility(bFarm ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UICPetActivitiesWidget::Care()
{
    if (Fence.IsValid() && Mode == EICPetPanel::Equipment) { OpenRanchPage(EICPetPanel::Breeding); return; }
    const int32 Selected = First->GetSelectedIndex();
    auto* Activity = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const bool bCared = Pets.IsValidIndex(Selected) && Activity->CareForPet(Fence, Pets[Selected]);
    Feedback->SetText(ICText::Get(bCared ? TEXT("PetCareDone") : TEXT("PetCareUnavailable")));
    RefreshChoices();
}

void UICPetActivitiesWidget::FarmWork()
{
    if (Fence.IsValid() && Mode == EICPetPanel::Equipment) { OpenRanchPage(EICPetPanel::Tracking); return; }
    auto* Activity = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const auto& State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetCodexState();
    const int32 Selected = First->GetSelectedIndex();
    const bool bRelease = State.FarmPet != INDEX_NONE;
    if ((bRelease || Pets.IsValidIndex(Selected)) && Activity->AssignFarmPet(bRelease ? INDEX_NONE : Pets[Selected]))
        Feedback->SetText(ICText::Get(bRelease ? TEXT("PetFarmReleased") : TEXT("PetFarmAssigned")));
    RefreshChoices();
}

void UICPetActivitiesWidget::Primary()
{
    auto* Codex = GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    auto* Activities = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const auto World = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
    const int32 A = First->GetSelectedIndex(), B = Second->GetSelectedIndex();
    bool bSuccess = false;
    FText Reason;
    switch (Mode)
    {
        case EICPetPanel::Tracking:
            if (!CanUseRanch()) { ShowNotice(ICText::Get(TEXT("PetRosterUnavailable"))); return; }
            if (Activities->TrackingReady(World.Codex.Tracking))
            {
                bSuccess = Activities->ClaimTracking();
                Reason = bSuccess ? FText::Format(Text(TEXT("{0} ×{1} 획득")), Codex->ItemName(World.Codex.Tracking.Item),
                    FText::AsNumber(World.Codex.Tracking.Count)) : Text(TEXT("인벤토리에 보상을 넣을 공간을 확인하세요."));
            }
            else bSuccess = IDs.IsValidIndex(A) && Pets.IsValidIndex(B) && Activities->StartTracking(Pets[B], IDs[A]);
            break;
        case EICPetPanel::Synthesis:
            if(Combiner.IsValid()&&Combiner->CanAccess(Cast<AICPlayerController>(GetOwningPlayer()))&&Pets.IsValidIndex(A))bSuccess=Activities->Synthesize(Pets[A],Reason);
            else Reason=ICText::Get(TEXT("PetRosterUnavailable"));
            if(!bSuccess)ShowNotice(Reason);
            break;
        case EICPetPanel::Breeding:
        {
            if (!CanUseRanch()) { ShowNotice(ICText::Get(TEXT("PetRosterUnavailable"))); return; }
            if(World.Codex.Breeding.Contains(Fence))
            {
                bSuccess=Activities->ClaimHatch(Fence,NameBox->GetText().ToString());
                Reason=bSuccess?ICText::Get(TEXT("PetRosterClaimed")):Activities->LastFailure;
                if(bSuccess)NameBox->SetText(FText::GetEmpty());else ShowNotice(Reason);
            }
            else
            {
                bSuccess=Pets.IsValidIndex(A)&&Pets.IsValidIndex(B)&&Activities->StartBreeding(Fence,Pets[A],Pets[B]);
                Reason=bSuccess?ICText::Get(TEXT("PetRosterStarted")):Activities->LastFailure;
                if(!bSuccess)ShowNotice(Reason);
            }
            break;
        }
        case EICPetPanel::Skills:
            bSuccess = IDs.IsValidIndex(A) && Codex->SetPlayerSkill(IDs[A], Reason);
            break;
        case EICPetPanel::Equipment:
            if(IDs.IsValidIndex(B))Member=IDs[B];
            bSuccess = Pets.IsValidIndex(A) && Codex->EquipPet(Pets[A], Member);
            break;
    }
    Feedback->SetText(Reason.IsEmpty() ? Text(bSuccess ? TEXT("설정했습니다.") : TEXT("선택을 다시 확인하세요.")) : ICLocalization::Localize(Reason));
    RefreshChoices();
}

void UICPetActivitiesWidget::Secondary()
{
    auto* Codex = GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    const int32 Selection = First->GetSelectedIndex();
    bool bSuccess = false;
    if (Mode == EICPetPanel::Breeding && CanUseRanch()) bSuccess = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>()->CancelBreeding(Fence);
    if (Mode == EICPetPanel::Skills && IDs.IsValidIndex(Selection)) bSuccess = Codex->UnsetPlayerSkill(IDs[Selection]);
    if (Mode == EICPetPanel::Equipment) bSuccess = Codex->UnequipPet(Member);
    Feedback->SetText(Text(bSuccess ? TEXT("해제했습니다.") : TEXT("해제할 항목을 확인하세요.")));
    RefreshChoices();
}

void UICPetActivitiesWidget::Close()
{
    if (Fence == AICPetFence::StarterRanchID() && (Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Tracking))
    {
        Mode = EICPetPanel::Equipment;
        Feedback->SetText(FText::GetEmpty());
        RefreshChoices();
        return;
    }
    if ((Fence.IsValid() || Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Synthesis) && GetOwningLocalPlayer())
        GetOwningLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>()->CloseScreen(this);
}

FReply UICPetActivitiesWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if(Notice&&Notice->GetVisibility()==ESlateVisibility::Visible&&Event.GetKey()==EKeys::Escape){DismissNotice();return FReply::Handled();}
    if ((Fence.IsValid() || Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Synthesis) && (Event.GetKey() == EKeys::Escape || UICGameUserSettings::IsGamepadBackKey(Event.GetKey())))
    {
        Close();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

void UICPetActivitiesWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
    Super::NativeTick(Geometry, DeltaSeconds);
    NextRefresh -= DeltaSeconds;
    if (NextRefresh > 0) return;
    NextRefresh = .75;
    ApplyPresentation();
}

void UICPetActivitiesWidget::ShowNotice(FText Message,bool bConfirm)
{
    NoticeText->SetText(Message);ConfirmButton->SetVisibility(bConfirm?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    Notice->SetVisibility(ESlateVisibility::Visible);First->SetIsEnabled(false);Second->SetIsEnabled(false);PrimaryButton->SetIsEnabled(false);SecondaryButton->SetIsEnabled(false);NameBox->SetIsEnabled(false);ReleaseButton->SetIsEnabled(false);
}
void UICPetActivitiesWidget::DismissNotice()
{
    Notice->SetVisibility(ESlateVisibility::Collapsed);PendingRelease=INDEX_NONE;First->SetIsEnabled(true);Second->SetIsEnabled(true);PrimaryButton->SetIsEnabled(true);SecondaryButton->SetIsEnabled(true);NameBox->SetIsEnabled(true);ReleaseButton->SetIsEnabled(true);
}
void UICPetActivitiesWidget::Release()
{
    const int32 I=First->GetSelectedIndex();if(Mode!=EICPetPanel::Equipment||!Pets.IsValidIndex(I))return;
    PendingRelease=Pets[I];ShowNotice(FText::Format(ICText::Get(TEXT("PetRosterReleaseWarning")),GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->PetName(PendingRelease)),true);
}
void UICPetActivitiesWidget::ConfirmRelease()
{
    if(Mode!=EICPetPanel::Equipment||PendingRelease<1000)return;
    FText Reason;const bool Done=GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>()->ReleasePet(PendingRelease,Reason);
    DismissNotice();Feedback->SetText(Reason);RefreshChoices();if(!Done)ShowNotice(Reason);
}
