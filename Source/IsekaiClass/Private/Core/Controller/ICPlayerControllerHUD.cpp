#include "Core/Controller/ICPlayerController.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "AI/ICAIController.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Time/ICTimeSubsystem.h"
#include "EngineUtils.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "UI/Gameplay/ICHungerBubble.h"

namespace
{
constexpr double HungerBubbleSeconds = 2.0;
constexpr double HungerSwingDegrees = 15.0;
constexpr double HungerSwingHz = 1.5;
const FName HungerHeadBone(TEXT("J_Bip_C_Head"));
const FVector2D HungerScreenOffset(22.0, -4.0);
constexpr int32 HungerHUDZOrder = 800;
}

void AICPlayerController::ShowHungerBubble()
{
    if (!GetLocalPlayer() || !GetPawn() || bDead) return;
    if (!HungerBubble) HungerBubble = CreateWidget<UICHungerBubble>(this);
    if (!HungerBubble) return;
    HungerBubblePawn = GetPawn();
    HungerBubbleExpiresAt = FPlatformTime::Seconds() + HungerBubbleSeconds;
    HungerBubble->SetAlignmentInViewport(FVector2D(.5, 1));
    HungerBubble->SetDesiredSizeInViewport(UICHungerBubble::DisplaySize());
    HungerBubble->SetRenderTransformPivot(FVector2D(.48, .98));
    if (!HungerBubble->IsInViewport()) HungerBubble->AddToPlayerScreen(HungerHUDZOrder);
    UpdateHungerBubble();
}

void AICPlayerController::UpdateHungerBubble()
{
    if (HungerBubbleExpiresAt <= 0.0 || !HungerBubble) return;
    const double Remaining = HungerBubbleExpiresAt - FPlatformTime::Seconds();
    const auto* BubbleOwner = Cast<ACharacter>(HungerBubblePawn.Get());
    if (!BubbleOwner || GetPawn() != BubbleOwner || bDead || Remaining <= 0.0)
    {
        HungerBubbleExpiresAt = 0.0;
        HungerBubble->RemoveFromParent();
        return;
    }
    const auto* Mesh = BubbleOwner->GetMesh();
    FVector AboveHead = BubbleOwner->GetActorLocation();
    if (Mesh && Mesh->DoesSocketExist(HungerHeadBone))
        AboveHead = Mesh->GetSocketLocation(HungerHeadBone) + FVector(0, 0, 27);
    else
        AboveHead.Z += BubbleOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 12.0;

    FVector2D Position;
    if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(this, AboveHead, Position, true))
    {
        HungerBubble->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    HungerBubble->SetPositionInViewport(Position + HungerScreenOffset, false);
    const double Elapsed = HungerBubbleSeconds - Remaining;
    HungerBubble->SetRenderTransformAngle(HungerSwingDegrees * FMath::Sin(Elapsed * 2.0 * UE_DOUBLE_PI * HungerSwingHz));
    HungerBubble->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void AICPlayerController::NotifyPlayerHitEnemy(AICCharacterBase* Target)
{
    if(!Cast<AICEnemyBase>(Target))return;
    LastAttackedHUDTarget=Target;
    AttackedHUDTargetUntil=(GetTime()?GetTime()->GetClock().PlaySecond:0.)+8.;
}
AICCharacterBase* AICPlayerController::GetHUDCombatTarget() const
{
    auto Living=[](AICCharacterBase* Actor)
    {
        const auto* Enemy=Cast<AICEnemyBase>(Actor);
        return Enemy&&!Enemy->IsReturning()&&Enemy->GetICAbilitySystem()&&Enemy->GetICAbilitySystem()->IsAlive();
    };
    if(bDead||!bCreated)return nullptr;
    if(bExplicitCombatTarget&&Living(CombatTarget.Get()))return CombatTarget.Get();
    const double Now=GetTime()?GetTime()->GetClock().PlaySecond:0.;
    return Now<AttackedHUDTargetUntil&&Living(LastAttackedHUDTarget.Get())?LastAttackedHUDTarget.Get():nullptr;
}

AICEnemyBase* AICPlayerController::GetHUDBossTarget() const
{
    if(bDead||!bCreated||!GetPawn())return nullptr;
    auto Eligible=[this](AICEnemyBase* Enemy)
    {
        return IsValid(Enemy)&&!Enemy->IsReturning()&&Enemy->GetMonsterDefinition().Kind!=EICMonsterKind::Normal
            &&Enemy->GetICAbilitySystem()&&Enemy->GetICAbilitySystem()->IsAlive()&&GetPawn()->GetDistanceTo(Enemy)<6000.f;
    };
    // 보스가 플레이어 쪽(플레이어·동료)을 대상으로 잡는 순간부터 띄운다. 첫 피격을 기다리지 않는다.
    auto IsEngaged=[](AICEnemyBase* Enemy)
    {
        const auto* AI=Cast<AICAIController>(Enemy->GetController());
        const AICCharacterBase* Target=AI?AI->GetAttackTarget():nullptr;
        return Target&&!Target->IsA<AICEnemyBase>();
    };
    // 한 번 전투가 붙은 보스는 잠깐 공격이 끊겨도(원거리 패턴·시전 대기 등) HP 바를 계속 띄운다.
    if(auto* Target=Cast<AICEnemyBase>(GetHUDCombatTarget());Eligible(Target)){StickyHUDBoss=Target;return Target;}
    if(auto* Sticky=StickyHUDBoss.Get();Eligible(Sticky))return Sticky;
    StickyHUDBoss.Reset();
    AICEnemyBase* Best=nullptr;float Distance=MAX_flt;
    for(TActorIterator<AICEnemyBase> It(GetWorld());It;++It)
        if(Eligible(*It)&&(It->GetICAbilitySystem()->HasRecentCombat()||IsEngaged(*It)))
        {const float Candidate=GetPawn()->GetDistanceTo(*It);if(Candidate<Distance){Distance=Candidate;Best=*It;}}
    StickyHUDBoss=Best;
    return Best;
}
