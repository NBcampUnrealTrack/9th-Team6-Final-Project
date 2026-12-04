#include "UI/Codex/ICPetActivitiesWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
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

UICPetActivitiesWidget* UICPetActivitiesWidget::Create(APlayerController* Controller, EICPetPanel InMode)
{
    const auto Class = LoadClass<UICPetActivitiesWidget>(nullptr, TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PetActivities.WBP_IC_PetActivities_C"));
    auto* Widget = Controller ? CreateWidget<UICPetActivitiesWidget>(Controller, Class ? Class : StaticClass()) : nullptr;
    if (!Widget) return nullptr;
    Widget->Mode = InMode;
    if (auto* Backdrop = Widget->GetWidgetFromName(TEXT("PetBackdrop")))
        Backdrop->SetVisibility(InMode == EICPetPanel::Breeding ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (auto* Frame = Cast<USizeBox>(Widget->GetWidgetFromName(TEXT("PetFrame"))))
    {
        auto* Slot = CastChecked<UOverlaySlot>(Frame->Slot);
        Slot->SetHorizontalAlignment(InMode == EICPetPanel::Breeding ? HAlign_Center : HAlign_Fill);
        Slot->SetVerticalAlignment(InMode == EICPetPanel::Breeding ? VAlign_Center : VAlign_Top);
        if (InMode == EICPetPanel::Breeding) Frame->SetWidthOverride(540);
    }
    Widget->RefreshChoices();
    return Widget;
}

FText UICPetActivitiesWidget::Text(const TCHAR* Korean) const
{
    return ICLocalization::Localize(FText::FromString(Korean));
}

void UICPetActivitiesWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Root = WidgetTree->ConstructWidget<UOverlay>();
    WidgetTree->RootWidget = Root;
    auto* Shade = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PetBackdrop"));
    Shade->SetBrushColor(FLinearColor(0, 0, 0, .75f));
    auto* ShadeSlot = Root->AddChildToOverlay(Shade);
    ShadeSlot->SetHorizontalAlignment(HAlign_Fill);
    ShadeSlot->SetVerticalAlignment(VAlign_Fill);

    auto* Frame = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PetFrame"));
    Root->AddChildToOverlay(Frame);
    auto* Card = WidgetTree->ConstructWidget<UBorder>();
    Card->SetPadding(FMargin(20));
    Card->SetBrushColor(FLinearColor(.035f, .058f, .084f));
    Frame->SetContent(Card);
    auto* Rows = WidgetTree->ConstructWidget<UVerticalBox>();
    Card->SetContent(Rows);
    const auto Add = [Rows](UWidget* Child)
    {
        Rows->AddChildToVerticalBox(Child)->SetPadding(FMargin(0, 0, 0, 9));
    };
    const auto MakeLabel = [this](int32 Size)
    {
        auto* Label = WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetFont(ICFrontendLayout::Font(Size, Size >= 21));
        Label->SetAutoWrapText(true);
        return Label;
    };
    Heading = MakeLabel(22);
    Detail = MakeLabel(17);
    Feedback = MakeLabel(14);
    Feedback->SetColorAndOpacity(FLinearColor(1.f, .75f, .35f));
    Add(Heading);
    Add(Detail);
    First = WidgetTree->ConstructWidget<UComboBoxString>();
    Second = WidgetTree->ConstructWidget<UComboBoxString>();
    for (auto* Combo : {First.Get(), Second.Get()})
    {
        Combo->OnGenerateWidgetEvent.BindDynamic(this, &ThisClass::ChoiceLabel);
        Add(Combo);
    }
    NameBox = WidgetTree->ConstructWidget<UEditableTextBox>();
    auto EditStyle = NameBox->GetWidgetStyle();
    EditStyle.TextStyle.SetFont(ICFrontendLayout::Font(17));
    NameBox->SetWidgetStyle(EditStyle);
    NameBox->SetHintText(Text(TEXT("새끼 펫 이름 입력")));
    Add(NameBox);
    const auto MakeButton = [&](UTextBlock*& Label, FText Caption, FLinearColor Color)
    {
        auto* Button = WidgetTree->ConstructWidget<UButton>();
        Label = MakeLabel(17);
        Label->SetText(Caption);
        Button->SetBackgroundColor(Color);
        Button->SetContent(Label);
        Add(Button);
        return Button;
    };
    UTextBlock* Caption = nullptr;
    PrimaryButton = MakeButton(Caption, FText::GetEmpty(), FLinearColor(.79f, .60f, .26f));
    PrimaryLabel = Caption;
    PrimaryButton->OnClicked.AddUniqueDynamic(this, &ThisClass::Primary);
    SecondaryButton = MakeButton(Caption, FText::GetEmpty(), FLinearColor(.16f, .24f, .33f));
    SecondaryLabel = Caption;
    SecondaryButton->OnClicked.AddUniqueDynamic(this, &ThisClass::Secondary);
    CareButton = MakeButton(Caption, ICText::Get(TEXT("PetCareButton")), FLinearColor(.16f, .24f, .33f));
    CareButton->OnClicked.AddUniqueDynamic(this, &ThisClass::Care);
    FarmButton = MakeButton(Caption, FText::GetEmpty(), FLinearColor(.16f, .24f, .33f));
    FarmLabel = Caption;
    FarmButton->OnClicked.AddUniqueDynamic(this, &ThisClass::FarmWork);
    CloseButton = MakeButton(Caption, Text(TEXT("닫기")), FLinearColor(.16f, .24f, .33f));
    CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::Close);
    Add(Feedback);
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
            Pets = Activities->IdlePets();
            break;
        case EICPetPanel::Skills:
            for (FName ID : Codex->SkillCells()) if (Codex->IsSkillUnlocked(ID)) IDs.Add(ID);
            for (FName ID : IDs)
                if (const auto* Skill = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICSkillRow>(ID, SkillLookup))
                    First->AddOption(Codex->DefinitionText(Skill->NameKey, ID).ToString() + TEXT(" · ") + ID.ToString());
            break;
        case EICPetPanel::Equipment:
            Pets = Activities->IdlePets();
            break;
    }
    for (const int32 Pet : Pets)
    {
        const FString Caption = FString::Printf(TEXT("%s  #%d"), *Codex->PetName(Pet).ToString(), Pet + 1);
        if (Mode != EICPetPanel::Tracking) First->AddOption(Caption);
        if (Mode == EICPetPanel::Tracking || Mode == EICPetPanel::Breeding) Second->AddOption(Caption);
    }
    if (First->FindOptionIndex(ChosenFirst) != INDEX_NONE) First->SetSelectedOption(ChosenFirst);
    else if (First->GetOptionCount()) First->SetSelectedIndex(0);
    if (Second->FindOptionIndex(ChosenSecond) != INDEX_NONE) Second->SetSelectedOption(ChosenSecond);
    else if (Second->GetOptionCount()) Second->SetSelectedIndex(Mode == EICPetPanel::Breeding && Pets.Num() > 1 ? 1 : 0);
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
    switch (Mode)
    {
        case EICPetPanel::Tracking:
        {
            Heading->SetText(Text(TEXT("지역 추적")));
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
            Heading->SetText(Text(TEXT("펫 울타리 · 번식")));
            const auto* Job = World.Codex.Breeding.Find(Fence);
            const bool bReady = Job && Activities->BreedReady(*Job);
            bCare = !Job && World.PlayerHouse.PlotTier >= 2 && !Pets.IsEmpty();
            bFarm = !Job && World.PlayerHouse.PlotTier >= 3 && (!Pets.IsEmpty() || World.Codex.FarmPet != INDEX_NONE);
            FarmLabel->SetText(World.Codex.FarmPet == INDEX_NONE ? ICText::Get(TEXT("PetFarmAssign"))
                : FText::Format(ICText::Get(TEXT("PetFarmRelease")), Codex->PetName(World.Codex.FarmPet)));
            bFirst = bSecond = !Job;
            bName = bReady;
            bPrimary = bReady || (!Job && Pets.Num() > 1);
            bSecondary = Job && !bReady;
            PrimaryLabel->SetText(Text(bReady ? TEXT("이름을 짓고 데려오기") : TEXT("두 마리 풀어두기")));
            SecondaryLabel->SetText(Text(TEXT("부모 돌려보내기")));
            if (Job)
                Detail->SetText(bReady ? Text(TEXT("부화했습니다. 새끼의 이름을 지어 주세요.")) :
                    FText::Format(Text(TEXT("{0}와 {1} · 게임시간 약 {2}시간 남음")), Codex->PetName(Job->ParentA),
                        Codex->PetName(Job->ParentB), FText::AsNumber(FMath::CeilToInt((Job->ReadyAtMinute - Clock.GameMinute) / 60))));
            else Detail->SetText(Text(TEXT("대기 펫 두 마리를 고르세요. 게임시간 7일이 지나면 부화합니다.")));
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
            const int32 Equipped = Codex->GetEquippedPet(Member);
            Heading->SetText(Codex->CharacterName(Member));
            Detail->SetText(Equipped >= 0 ? FText::Format(Text(TEXT("동행 펫 · {0}")), Codex->PetName(Equipped)) :
                Text(TEXT("동행 펫이 없습니다.")));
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
    CloseButton->SetVisibility(Mode == EICPetPanel::Breeding ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    CareButton->SetVisibility(bCare ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    FarmButton->SetVisibility(bFarm ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UICPetActivitiesWidget::Care()
{
    const int32 Selected = First->GetSelectedIndex();
    auto* Activity = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const bool bCared = Pets.IsValidIndex(Selected) && Activity->CareForPet(Fence, Pets[Selected]);
    Feedback->SetText(ICText::Get(bCared ? TEXT("PetCareDone") : TEXT("PetCareUnavailable")));
    RefreshChoices();
}

void UICPetActivitiesWidget::FarmWork()
{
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
            if (Activities->TrackingReady(World.Codex.Tracking))
            {
                bSuccess = Activities->ClaimTracking();
                Reason = bSuccess ? FText::Format(Text(TEXT("{0} ×{1} 획득")), Codex->ItemName(World.Codex.Tracking.Item),
                    FText::AsNumber(World.Codex.Tracking.Count)) : Text(TEXT("인벤토리에 보상을 넣을 공간을 확인하세요."));
            }
            else bSuccess = IDs.IsValidIndex(A) && Pets.IsValidIndex(B) && Activities->StartTracking(Pets[B], IDs[A]);
            break;
        case EICPetPanel::Breeding:
            if (World.Codex.Breeding.Contains(Fence))
            {
                bSuccess = Activities->ClaimHatch(Fence, NameBox->GetText().ToString());
                if (bSuccess) NameBox->SetText(FText::GetEmpty());
                Reason = Text(bSuccess ? TEXT("도감에 새 펫을 등록했습니다.") : TEXT("이름을 1~24자로 입력하세요."));
            }
            else
            {
                bSuccess = Pets.IsValidIndex(A) && Pets.IsValidIndex(B) && Activities->StartBreeding(Fence, Pets[A], Pets[B]);
                if (!bSuccess) Reason = Text(TEXT("서로 다른 펫 두 마리를 고르세요. 일반 펫과 보스는 서로 번식할 수 없습니다."));
            }
            break;
        case EICPetPanel::Skills:
            bSuccess = IDs.IsValidIndex(A) && Codex->SetPlayerSkill(IDs[A], Reason);
            break;
        case EICPetPanel::Equipment:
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
    if (Mode == EICPetPanel::Breeding) bSuccess = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>()->CancelBreeding(Fence);
    if (Mode == EICPetPanel::Skills && IDs.IsValidIndex(Selection)) bSuccess = Codex->UnsetPlayerSkill(IDs[Selection]);
    if (Mode == EICPetPanel::Equipment) bSuccess = Codex->UnequipPet(Member);
    Feedback->SetText(Text(bSuccess ? TEXT("해제했습니다.") : TEXT("해제할 항목을 확인하세요.")));
    RefreshChoices();
}

void UICPetActivitiesWidget::Close()
{
    if (Mode == EICPetPanel::Breeding && GetOwningLocalPlayer())
        GetOwningLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>()->CloseScreen(this);
}

FReply UICPetActivitiesWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (Mode == EICPetPanel::Breeding && (Event.GetKey() == EKeys::Escape || UICGameUserSettings::IsGamepadBackKey(Event.GetKey())))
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
