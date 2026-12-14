// 캐릭터의 능력치와 상태를 메뉴에서 보여 주는 위젯입니다.
// 게임 상태에서 실제 스탯을 읽어 표시를 갱신합니다.

#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICInputPresentation.h"
#include "UI/Framework/ICText.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "Core/Controller/ICPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Combat/Party/ICPartyStatus.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/PanelWidget.h"
#include "Data/Rows/Combat/ICStatusEffectRow.h"
#include "Data/Rows/Combat/ICSkillRows.h"
#include "Data/Rows/Combat/ICSynergyRow.h"
#include "Data/Text/ICLocalization.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/Types/ICCharacterStateTypes.h"
#include "Internationalization/BreakIterator.h"

namespace
{
const TCHAR* const VitalKeys[] = {TEXT("HP"), TEXT("MP"), TEXT("SP")};

FName VitalWidgetName(const TCHAR* Prefix, const TCHAR* Key)
{
    return FName(*(FString(Prefix) + Key));
}

UTexture2D* ResolveStatusSymbol(const FICStatusEffectRow& Row, UICDefinitionSubsystem& Definitions)
{
    if (auto* Icon = Row.Presentation.Icon.LoadSynchronous()) return Icon;
    for (const auto& Source : Row.SourceDefinitions)
    {
        if (Source.Type != EICDefinitionType::Skill) continue;
        FICDefinitionResult Lookup;
        if (const auto* Skill = Definitions.Find<FICSkillRow>(Source.ID, Lookup))
            if (auto* Icon = Skill->Presentation.Icon.LoadSynchronous()) return Icon;
    }
    return nullptr;
}

FText WrapStatusName(const FText& Name, int32 CharactersPerLine)
{
    if (CharactersPerLine <= 0 || Name.IsEmpty()) return Name;
    const FString Source = Name.ToString();
    if (Source.Len() <= CharactersPerLine) return Name;
    auto Iterator = FBreakIterator::CreateCharacterBoundaryIterator();
    Iterator->SetStringRef(Source);
    int32 Start = Iterator->ResetToBeginning();
    int32 LineLength = 0;
    FString Wrapped;
    for (int32 End = Iterator->MoveToNext(); End != INDEX_NONE; End = Iterator->MoveToNext())
    {
        if (LineLength == CharactersPerLine)
        {
            Wrapped.AppendChar(TEXT('\n'));
            LineLength = 0;
        }
        Wrapped.AppendChars(*Source + Start, End - Start);
        ++LineLength;
        Start = End;
    }
    return FText::AsCultureInvariant(Wrapped);
}
}

void UICCharacterStatusWidget::NativePreConstruct()
{
    Super::NativePreConstruct();
    if (IsDesignTime()) return;
    if (auto* Prototype = GetWidgetFromName(TEXT("StatusEffectPrototype")))
        Prototype->SetVisibility(ESlateVisibility::Collapsed);
    if (auto* Sample = GetWidgetFromName(TEXT("DesignerStatusPreview")))
        Sample->SetVisibility(ESlateVisibility::Collapsed);
    RefreshPresentation();
}

void UICCharacterStatusWidget::RefreshPresentation()
{
    if (auto* Name = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_Name"))))
    {
        const FText Label = bDowned && !DisplayName.IsEmpty()
            ? FText::Format(ICLocalization::Localize(NSLOCTEXT("ICStatus", "Downed", "{0} · 전투불능")), DisplayName)
            : WrapStatusName(DisplayName, NameCharactersPerLine);
        Name->SetText(Label);
        Name->SetVisibility(Label.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }
    if (auto* Image = Cast<UImage>(GetWidgetFromName(TEXT("IMG_Portrait"))))
    {
        Image->SetBrushFromTexture(Portrait);
        if(bDowned&&Portrait)if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IsekaiClass/UI/Materials/M_UI_DownedPortrait.M_UI_DownedPortrait")))
        {Image->SetBrushFromMaterial(Material);if(auto* Dynamic=Image->GetDynamicMaterial())Dynamic->SetTextureParameterValue(TEXT("Portrait"),Portrait);}
        Image->SetVisibility(Portrait ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
    }
    const float Values[] = {HPPercent, MPPercent, SPPercent};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(VitalKeys); ++Index)
        if (auto* Bar = Cast<UProgressBar>(GetWidgetFromName(VitalWidgetName(TEXT("BAR_"), VitalKeys[Index]))))
            Bar->SetPercent(!bDowned && FMath::IsFinite(Values[Index]) ? FMath::Clamp(Values[Index], 0.f, 1.f) : 0.f);
    for (int32 Index=0; Index<3; ++Index)
        if (auto* Segment=Cast<UProgressBar>(GetWidgetFromName(FName(*FString::Printf(TEXT("BAR_MP%d"),Index+1)))))
        {
            Segment->SetPercent(bDowned?0.f:FMath::Clamp(MPPercent*3.f-Index,0.f,1.f));
            Segment->SetRenderOpacity(bDowned?.5f:1.f);
        }
    if(auto* Badge=GetWidgetFromName(TEXT("StatusBuffBadge")))Badge->SetVisibility(ESlateVisibility::Collapsed);
}

void UICCharacterStatusWidget::BuildSkillCooldownOverlay(UWidgetTree* Tree)
{
    if (!Tree || Tree->FindWidget(TEXT("PortraitCooldownOverlay"))) return;
    auto* Image = Cast<UImage>(Tree->FindWidget(TEXT("IMG_Portrait")));
    auto* PortraitBox = Image ? Cast<USizeBox>(Image->GetParent()) : nullptr;
    if (!PortraitBox) return;

    auto* Overlay = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("PortraitCooldownOverlay"));
    PortraitBox->SetContent(Overlay);
    auto Fill = [](UOverlaySlot* OverlaySlot)
    {
        OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
        OverlaySlot->SetVerticalAlignment(VAlign_Fill);
    };
    Fill(Overlay->AddChildToOverlay(Image));

    auto* Remaining = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TXT_SkillCooldown"));
    Remaining->SetFont(ICFrontendLayout::StoryFont(24, true));
    Remaining->SetJustification(ETextJustify::Center);
    Remaining->SetColorAndOpacity(FLinearColor::White);
    Remaining->SetShadowColorAndOpacity(FLinearColor::Black);
    Remaining->SetShadowOffset(FVector2D(2.f, 2.f));
    Remaining->SetVisibility(ESlateVisibility::Hidden);
    auto* RemainingSlot = Overlay->AddChildToOverlay(Remaining);
    RemainingSlot->SetHorizontalAlignment(HAlign_Fill);
    RemainingSlot->SetVerticalAlignment(VAlign_Center);

    auto* Key = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TXT_SkillKey"));
    Key->SetText(FText::FromString(TEXT("Q")));
    Key->SetFont(ICFrontendLayout::StoryFont(16, true));
    Key->SetColorAndOpacity(FLinearColor(1.f, .77f, .3f));
    Key->SetShadowColorAndOpacity(FLinearColor::Black);
    Key->SetShadowOffset(FVector2D(1.f, 1.f));
    Key->SetVisibility(ESlateVisibility::Collapsed);
    auto* KeySlot = Overlay->AddChildToOverlay(Key);
    KeySlot->SetHorizontalAlignment(HAlign_Left);
    KeySlot->SetVerticalAlignment(VAlign_Bottom);
    KeySlot->SetPadding(FMargin(3.f));
    auto* Badge=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("StatusBuffBadge"));Badge->SetBrushColor(FLinearColor(.05f,.55f,.16f));Badge->SetPadding(FMargin(2,0));Badge->SetVisibility(ESlateVisibility::Collapsed);
    auto* Plus=Tree->ConstructWidget<UTextBlock>();Plus->SetText(FText::FromString(TEXT("+")));Plus->SetFont(ICFrontendLayout::StoryFont(18,true));Plus->SetJustification(ETextJustify::Center);Badge->SetContent(Plus);
    auto* BadgeSlot=Overlay->AddChildToOverlay(Badge);BadgeSlot->SetHorizontalAlignment(HAlign_Right);BadgeSlot->SetVerticalAlignment(VAlign_Bottom);
}

void UICCharacterStatusWidget::UpdateSkillCooldown(bool bHasSkill, float Progress, double RemainingSeconds)
{
    const float SafeProgress = FMath::IsFinite(Progress) ? FMath::Clamp(Progress, 0.f, 1.f) : 1.f;
    const double SafeRemaining = FMath::IsFinite(RemainingSeconds) ? FMath::Max(0., RemainingSeconds) : 0.;
    const bool bCoolingDown = bHasSkill && SafeRemaining > KINDA_SMALL_NUMBER;
    const float Brightness = bDowned?.6f:bCoolingDown ? FMath::Lerp(.3f, 1.f, SafeProgress) : 1.f;

    if (auto* Image = Cast<UImage>(GetWidgetFromName(TEXT("IMG_Portrait"))))
    {
        if (Image->GetRenderOpacity() != Brightness) Image->SetRenderOpacity(Brightness);
    }
    if (auto* Remaining = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SkillCooldown"))))
    {
        const int64 DisplayTenths = FMath::CeilToInt64(SafeRemaining * 10.);
        if (LastCooldownText.Get() != Remaining || LastCooldownTenths != DisplayTenths)
        {
            // 0.1초 단위로 표시되는 값이 같은 동안에는 텍스트를 다시 만들지 않습니다.
            FNumberFormattingOptions Digits;
            Digits.SetMinimumFractionalDigits(1).SetMaximumFractionalDigits(1).SetRoundingMode(ERoundingMode::ToPositiveInfinity);
            Remaining->SetText(FText::AsNumber(SafeRemaining, &Digits));
            LastCooldownText = Remaining;
            LastCooldownTenths = DisplayTenths;
        }
        const auto CooldownVisibility = bCoolingDown&&!bDowned ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
        if (Remaining->GetVisibility() != CooldownVisibility) Remaining->SetVisibility(CooldownVisibility);
    }
    if (auto* Key = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_SkillKey"))))
    {
        const auto KeyVisibility = bHasSkill&&(CharacterID.IsNone()||CharacterID==UICWorldStateSubsystem::PlayerId()) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
        if (KeyVisibility != ESlateVisibility::Collapsed)
        {
            const FText KeyLabel = ICInputPresentation::CommandLabel(Cast<AICPlayerController>(GetOwningPlayer()),EICInputCommand::Skill);
            if (!Key->GetText().EqualTo(KeyLabel)) Key->SetText(KeyLabel);
        }
        if (Key->GetVisibility() != KeyVisibility) Key->SetVisibility(KeyVisibility);
    }
}

void UICCharacterStatusWidget::UpdateVitals(const FICCharacterState& State)
{
    bDowned=State.IsDowned()||State.HP<=0;
    const float Current[] = {State.HP, State.MP, State.SP};
    const float Maximum[] = {State.MaxHP, State.MaxMP, State.MaxSP};
    float* Percent[] = {&HPPercent, &MPPercent, &SPPercent};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Percent); ++Index)
    {
        const float Max = FMath::IsFinite(Maximum[Index]) ? FMath::Max(0.f, Maximum[Index]) : 0.f;
        const float Value = FMath::IsFinite(Current[Index]) ? FMath::Clamp(Current[Index], 0.f, Max) : 0.f;
        *Percent[Index] = Max > 0 ? Value / Max : 0.f;
        if (auto* Text = Cast<UTextBlock>(GetWidgetFromName(VitalWidgetName(TEXT("VALUE_"), VitalKeys[Index]))))
        {
            Text->SetText(ICText::FormatText(TEXT("HUDResourceValue"), FText::AsCultureInvariant(VitalKeys[Index]),
                FText::AsNumber(FMath::CeilToInt(bDowned ? 0.f : Value)), FText::AsNumber(FMath::CeilToInt(Max))));
        }
    }
    RefreshPresentation();
}
void UICCharacterStatusWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);StatusRefreshAt-=DeltaSeconds;if(StatusRefreshAt>0)return;StatusRefreshAt=.25f;
    auto* GI=GetGameInstance();auto* W=GI?GI->GetSubsystem<UICWorldStateSubsystem>():nullptr;auto* D=GI?GI->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    if(W&&W->GetStoredCharacter(CharacterID))
    {
        const auto S=W->GetSnapshot(CharacterID); const auto World=W->ExportState();
        bHasBuff=ICPartyStatus::HasBuff(S,World,D); UpdateVitals(S);
        const auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
        const double Now=Time?Time->GetClock().PlaySecond:0.;
        UpdateStatusEffects(S,World,D,Now);
        if(S.Kind==EICCharacterKind::Recruitable&&D)
        {
            FICDefinitionResult Lookup;
            const auto* NPC=D->Find<FICNPCRow>(CharacterID,Lookup);
            const auto* Combat=NPC?D->Find<FICRecruitCombatRow>(NPC->RecruitCombatID,Lookup):nullptr;
            const auto* Skill=Combat?D->Find<FICSkillRow>(Combat->UniqueSkillID,Lookup):nullptr;
            const double Remaining=Skill?FMath::Max(0.,S.Combat.SkillReadyAtPlaySecond.FindRef(Skill->ID)-Now):0.;
            const float Progress=Skill&&Skill->CooldownPlaySeconds>0?FMath::Clamp(float(1.-Remaining/Skill->CooldownPlaySeconds),0.f,1.f):1.f;
            UpdateSkillCooldown(Skill!=nullptr,Progress,Remaining);
        }
    }
}

void UICCharacterStatusWidget::UpdateStatusEffects(const FICCharacterState& State,const FICWorldState& World,UICDefinitionSubsystem* Definitions,double Now)
{
    if (Definitions) PresentStatusEffects(State, &World, *Definitions, Now);
}

void UICCharacterStatusWidget::UpdateEnemyStatusEffects(const FICCharacterState& State, UICDefinitionSubsystem* Definitions, double Now)
{
    if (!Definitions || (LastEnemyStatusOwner == State.CharacterId && LastEnemyEffectCount == State.Combat.Effects.Num() &&
        Now >= LastEnemyStatusRefresh && Now < LastEnemyStatusRefresh + .12)) return;
    LastEnemyStatusOwner = State.CharacterId;
    LastEnemyStatusRefresh = Now;
    LastEnemyEffectCount = State.Combat.Effects.Num();
    PresentStatusEffects(State, nullptr, *Definitions, Now);
}

void UICCharacterStatusWidget::PresentStatusEffects(const FICCharacterState& State, const FICWorldState* World, UICDefinitionSubsystem& Definitions, double Now)
{
    auto* Row=Cast<UPanelWidget>(GetWidgetFromName(TEXT("StatusEffects")));
    auto* Prototype=Cast<UImage>(GetWidgetFromName(TEXT("StatusEffectPrototype")));
    if(!Row||!Prototype)return;
    Row->SetFlowDirectionPreference(EFlowDirectionPreference::LeftToRight);
    struct FBadge { FName ID; UTexture2D* Icon=nullptr; bool Harmful=false; int32 Stacks=1; };
    TArray<FBadge> Badges;
    FICDefinitionResult Lookup;
    if(World ? !bDowned : !State.IsDowned())
    {
        // Exhaustion follows SP on load and on recovery, so it never needs a saved timer.
        if (World && State.Kind == EICCharacterKind::Player && State.SP <= 0.f)
            Badges.Add({ICTags::Exhausted.GetTag().GetTagName(), ExhaustionIcon.LoadSynchronous(), true});
        for(const auto& Effect:State.Combat.Effects)
            if(Effect.bInfinite||Effect.ExpiresAtPlaySecond>Now)
                if(const auto* Rule=Definitions.Find<FICStatusEffectRow>(Effect.EffectID,Lookup))
                    Badges.Add({FName(*Effect.InstanceID.ToString()),ResolveStatusSymbol(*Rule,Definitions),Effect.bHarmful,Effect.Stacks});
        if (World)
        {
            for(const auto* Rule:ICPartyStatus::ActiveSynergies(*World,&Definitions))
                Badges.Add({Rule->ID});
            if(const auto* Pet=World->Codex.CharacterPets.Find(State.CharacterId);Pet&&(World->Codex.Individuals.Contains(*Pet)))
                Badges.Add({FName(*FString::Printf(TEXT("PetBuff_%d"),*Pet))});
        }
    }
    // A compact HUD card cannot grow forever. Show dangerous effects first,
    // keep a fixed number of cells, and summarize the rest with a +N badge.
    if (World)
        Badges.StableSort([](const FBadge& A,const FBadge& B){return A.Harmful&&!B.Harmful;});
    else
        Badges.StableSort([](const FBadge& A,const FBadge& B){return !A.Harmful&&B.Harmful;});
    const int32 Capacity=StatusIconCapacity>0 ? StatusIconCapacity : GetWidgetFromName(TEXT("BAR_SP"))?4:3;
    const auto AddBadge = [Row](UWidget* Badge)
    {
        if (auto* Slot=Cast<UHorizontalBoxSlot>(Row->AddChild(Badge))) Slot->SetPadding(FMargin(2,0,0,0));
    };
    const int32 VisibleCount=Badges.Num()>Capacity?Capacity-1:Badges.Num();
    const int32 HiddenCount=Badges.Num()-VisibleCount;
    auto* Overflow=Cast<UBorder>(GetWidgetFromName(TEXT("StatusOverflow")));
    auto* OverflowText=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_StatusOverflow")));
    if(Overflow)Overflow->RemoveFromParent();
    TSet<FName> Active;
    for(int32 Index=0;Index<VisibleCount;++Index)Active.Add(Badges[Index].ID);
    for(auto It=EffectWidgets.CreateIterator();It;++It)
        if(!Active.Contains(It.Key())){It.Value()->RemoveFromParent();It.RemoveCurrent();}
    for(int32 Index=0;Index<VisibleCount;++Index)
    {
        const auto& Badge=Badges[Index];
        auto* Cell=EffectWidgets.FindRef(Badge.ID).Get();
        if(!Cell)
        {
            Cell=ICWidgetTemplates::Create(this,TEXT("WBP_IC_StatusEffect"));if(!Cell)continue;
            auto* Icon=CastChecked<UImage>(Cell->GetWidgetFromName(TEXT("IMG_Icon")));
            Icon->SetBrush(Prototype->GetBrush());
            if(Badge.Icon)Icon->SetBrushFromTexture(Badge.Icon);
            if (!World)
            {
                Icon->SetColorAndOpacity(FLinearColor::White);
                Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
            }
            if (StatusEffectInkMaterial)
            {
                auto* Symbol = Cast<UTexture2D>(Icon->GetBrush().GetResourceObject());
                if (Symbol)
                {
                    Icon->SetBrushFromMaterial(StatusEffectInkMaterial);
                    if (auto* Ink = Icon->GetDynamicMaterial())
                    {
                        Ink->SetTextureParameterValue(TEXT("StatusSymbol"), Symbol);
                        Ink->SetVectorParameterValue(TEXT("StatusInk"), Badge.Harmful ? DebuffIconInk : BuffIconInk);
                    }
                }
            }
            EffectWidgets.Add(Badge.ID,Cell);
        }
        Cell->RemoveFromParent();
        AddBadge(Cell);
        auto* Frame = CastChecked<UBorder>(Cell->GetWidgetFromName(TEXT("Frame")));
        auto* Wash = Badge.Harmful ? StatusEffectDebuffWash.Get() : StatusEffectBuffWash.Get();
        if (Wash && Frame->Background.GetResourceObject() != Wash)
        {
            FSlateBrush Paint;
            Paint.SetResourceObject(Wash);
            Paint.DrawAs = ESlateBrushDrawType::Image;
            Frame->SetBrush(Paint);
        }
        Frame->SetBrushColor(Badge.Harmful ? DebuffFrameTint : BuffFrameTint);
        CastChecked<UTextBlock>(Cell->GetWidgetFromName(TEXT("TXT_Count")))->SetText(Badge.Stacks>1?FText::AsNumber(Badge.Stacks):FText::GetEmpty());
    }
    if(Overflow&&OverflowText&&HiddenCount>0)
    {
        OverflowText->SetText(FText::Format(NSLOCTEXT("ICStatus","MoreEffects","+{0}"),FText::AsNumber(HiddenCount)));
        Overflow->SetVisibility(ESlateVisibility::HitTestInvisible);
        AddBadge(Overflow);
    }
    else if(Overflow)
    {
        Overflow->SetVisibility(ESlateVisibility::Collapsed);
        AddBadge(Overflow);
    }
}
