// 현재 바라보거나 선택한 대상의 이름과 상태를 HUD에 반영합니다.
// 대상이 달라지거나 사라지면 이전 대상 정보가 남지 않게 갱신합니다.

#include "UI/Gameplay/ICGameplayWidget.h"
#include "Core/Controller/ICPlayerController.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/GameInstance.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "UI/Gameplay/ICMonsterHUDLayout.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"

void UICGameplayWidget::RefreshTargetInfo()
{
    auto* PC=GetICPlayerController();
    auto* Boss=PC?PC->GetHUDBossTarget():nullptr;
    if(auto* BossPanel=GetWidgetFromName(TEXT("HUD_BossBar")))
    {
        const auto DesiredVisibility = Boss && PC->Menu.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
        if (BossPanel->GetVisibility() != DesiredVisibility) BossPanel->SetVisibility(DesiredVisibility);
    }
    if (Boss && PC->Menu.IsEmpty())
    {
        auto* ASC = Boss->GetICAbilitySystem();
        const auto State = ASC->Capture();
        if(auto* Name=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_BossName"))))
            Name->SetText(ICMonsterHUDLayout::ResolveName(*Boss));
        if(auto* HP=Cast<UProgressBar>(GetWidgetFromName(TEXT("BAR_BossHP"))))HP->SetPercent(State.MaxHP>0?FMath::Clamp(State.HP/State.MaxHP,0.f,1.f):0.f);
        if (auto* Health = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_BossHP"))))
            Health->SetText(FText::Format(FText::AsCultureInvariant(TEXT("{0} / {1}")),
                FText::AsNumber(FMath::CeilToInt(State.HP)), FText::AsNumber(FMath::CeilToInt(State.MaxHP))));
        if (auto* Effects = Cast<UICCharacterStatusWidget>(GetWidgetFromName(TEXT("BossStatusEffects"))))
        {
            auto* GI = GetGameInstance();
            Effects->UpdateEnemyStatusEffects(State, GI ? GI->GetSubsystem<UICDefinitionSubsystem>() : nullptr, ASC->PlaySecond());
        }
    }
    auto* Panel=GetWidgetFromName(TEXT("HUD_TargetInfo"));
    if(!Panel)return;
    if (GetWidgetFromName(TEXT("IMG_BossCombatPaper")))
    {
        if (Panel->GetVisibility() != ESlateVisibility::Collapsed) Panel->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    auto* Enemy=PC?Cast<AICEnemyBase>(PC->GetHUDCombatTarget()):nullptr;
    const auto DesiredVisibility = Enemy && Enemy->GetMonsterDefinition().Kind == EICMonsterKind::Normal && PC->Menu.IsEmpty()
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
    if (Panel->GetVisibility() != DesiredVisibility) Panel->SetVisibility(DesiredVisibility);
    if(!Enemy)return;
    if(auto* Name=Cast<UTextBlock>(GetWidgetFromName(TEXT("TextBlock_49"))))
        Name->SetText(ICMonsterHUDLayout::ResolveName(*Enemy));
    if(auto* HP=Cast<UProgressBar>(GetWidgetFromName(TEXT("ProgressBar_13"))))
    {
        const auto State=Enemy->GetICAbilitySystem()->Capture();
        HP->SetPercent(State.MaxHP>0?FMath::Clamp(State.HP/State.MaxHP,0.f,1.f):0.f);
    }
}
