// 일반 몬스터가 데이터를 바탕으로 공격하고 피격되는 방식을 구현합니다.
// 정의된 행동 패턴과 스킬의 실행 시점, 재사용 정보를 관리합니다.

#include "OrdinaryMonsterCharacter.h"
#include "OrdinaryMonsterAIController.h"
#include "CombatMotionLibrary.h"
#include "Animation/AnimSingleNodeInstance.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AOrdinaryMonsterCharacter::AOrdinaryMonsterCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    CombatDisplay = CreateDefaultSubobject<UMonsterCombatDisplayComponent>(TEXT("CombatDisplay"));
    AIControllerClass = AOrdinaryMonsterAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

    GetCapsuleComponent()->InitCapsuleSize(100.0f, 180.0f);
    GetCharacterMovement()->MaxWalkSpeed = 260.0f;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 300.0f, 0.0f);
    bUseControllerRotationYaw = false;

    GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -150.0f));
    GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
    GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);

    // Boss handoff: ordinary-monster test visuals are configured by their own project.
    // Keep this support class asset-neutral so Team6 dragon files are never overwritten.

}

void AOrdinaryMonsterCharacter::BeginPlay()
{
    Super::BeginPlay();
    CurrentHealth = MaxHealth;
    UCombatMotionLibrary::ConfigureNPC(GetMesh(),true);
    UpdateLocomotionAnimation();
}

void AOrdinaryMonsterCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (bDead)
    {
        return;
    }

    if (bAttackPatternActive)
    {
        SetActorRotation(FMath::RInterpTo(GetActorRotation(),AttackFacing.Rotation(),DeltaSeconds,14));
        if (GetWorld()->GetTimeSeconds() >= PatternFinishAtSeconds)
        {
            FinishAttackPattern();
        }
        return;
    }

    UpdateLocomotionAnimation();
}

void AOrdinaryMonsterCharacter::UpdateLocomotionAnimation()
{
    if (!GetMesh() || bAttackPatternActive || bDead)
    {
        return;
    }

    if(GetMesh()->GetAnimationMode()==EAnimationMode::AnimationBlueprint) return;

    const FVector PlanarVelocity = GetVelocity().GetSafeNormal2D();
    UAnimSequenceBase* DesiredAnimation = PlanarVelocity.IsNearlyZero() ? IdleAnimation.Get() : MoveAnimation.Get();
    if (!DesiredAnimation)
    {
        return;
    }

    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
    if (!AnimInstance || AnimInstance->GetCurrentActiveMontage())
    {
        return;
    }

    if (GetMesh()->GetSingleNodeInstance() && GetMesh()->GetSingleNodeInstance()->GetCurrentAsset() == DesiredAnimation)
    {
        return;
    }

    GetMesh()->PlayAnimation(DesiredAnimation, true);
}

bool AOrdinaryMonsterCharacter::TryStartAttackPattern(AActor* Target)
{
    if (bDead || bAttackPatternActive || !IsValid(Target))
    {
        return false;
    }

    const double Now = GetWorld()->GetTimeSeconds();
    TArray<const FMonsterAttackPattern*> EligiblePatterns;
    float TotalWeight = 0.0f;
    const bool bUseBasicFallback = !PatternSet || PatternSet->Patterns.IsEmpty();
    FMonsterAttackPattern BasicFallback;

    if (bUseBasicFallback)
    {
        if (!BasicAttackAnimation)
        {
            return false;
        }
        BasicFallback.PatternId = TEXT("BasicMelee");
        BasicFallback.DisplayName = NSLOCTEXT("MonsterPatterns", "BasicBite", "Bite (BasicMelee)");
        const double* ReadyAt = PatternReadyAtSeconds.Find(BasicFallback.PatternId);
        const float Distance = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation());
        if (Distance > BasicAttackRange || (ReadyAt && Now < *ReadyAt)) return false;
        BasicFallback.Animation = BasicAttackAnimation;
        BasicFallback.MinRange = 0.0f;
        BasicFallback.MaxRange = BasicAttackRange;
        BasicFallback.SelectionWeight = 1.0f;
        BasicFallback.CooldownSeconds = BasicAttackCooldown;
        BasicFallback.Damage = BasicAttackDamage;
        BasicFallback.DamageDelaySeconds = BasicAttackWindup;
        EligiblePatterns.Add(&BasicFallback);
        TotalWeight = 1.0f;
    }
    else
    {
        const float Distance = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation());
        for (const FMonsterAttackPattern& Pattern : PatternSet->Patterns)
        {
            const double* ReadyAt = PatternReadyAtSeconds.Find(Pattern.PatternId);
            if (!Pattern.Animation || Pattern.PatternId.IsNone() || Pattern.SelectionWeight <= 0.0f ||
                Distance < Pattern.MinRange || Distance > Pattern.MaxRange || (ReadyAt && Now < *ReadyAt))
            {
                continue;
            }
            EligiblePatterns.Add(&Pattern);
            TotalWeight += Pattern.SelectionWeight;
        }
    }

    if (EligiblePatterns.IsEmpty() || TotalWeight <= 0.0f)
    {
        return false;
    }

    float Roll = FMath::FRandRange(0.0f, TotalWeight);
    const FMonsterAttackPattern* ChosenPattern = EligiblePatterns.Last();
    for (const FMonsterAttackPattern* Pattern : EligiblePatterns)
    {
        Roll -= Pattern->SelectionWeight;
        if (Roll <= 0.0f)
        {
            ChosenPattern = Pattern;
            break;
        }
    }

    ActivePattern = *ChosenPattern;
    ActiveTarget = Target;
    bAttackPatternActive = true;
    bDamageResolved = false;
    PatternImpactAtSeconds = Now + FMath::Max(0.0f,ActivePattern.DamageDelaySeconds);
    DamageFlashUntil = 0.0;
    PatternReadyAtSeconds.Add(ActivePattern.PatternId, Now + ActivePattern.CooldownSeconds);
    PatternFinishAtSeconds = Now + FMath::Max(ActivePattern.Animation->GetPlayLength(), FMath::Max(0.0f, ActivePattern.DamageDelaySeconds) + 0.2f);

    const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
    if (!ToTarget.IsNearlyZero())
    {
        AttackFacing=ToTarget;
    }

    UCombatMotionLibrary::PlayAction(GetMesh(),ActivePattern.Animation,1,0.12f,0.20f);
    if (ActivePattern.DamageDelaySeconds <= 0.0f)
    {
        ApplyPatternDamage();
    }
    else
    {
        GetWorldTimerManager().SetTimer(DamageTimerHandle, this, &AOrdinaryMonsterCharacter::ApplyPatternDamage,
            ActivePattern.DamageDelaySeconds, false);
    }
    return true;
}

float AOrdinaryMonsterCharacter::GetAttackRange() const
{
    if (PatternSet && !PatternSet->Patterns.IsEmpty())
    {
        float MaxConfiguredRange = 0.0f;
        for (const FMonsterAttackPattern& Pattern : PatternSet->Patterns)
        {
            if (Pattern.Animation && Pattern.SelectionWeight > 0.0f)
            {
                MaxConfiguredRange = FMath::Max(MaxConfiguredRange, Pattern.MaxRange);
            }
        }
        if (MaxConfiguredRange > 0.0f)
        {
            return MaxConfiguredRange;
        }
    }
    return BasicAttackRange;
}

void AOrdinaryMonsterCharacter::ApplyPatternDamage()
{
    if (!bAttackPatternActive || bDead) return;
    bDamageResolved = true;
    DamageFlashUntil = GetWorld()->GetTimeSeconds() + 0.18;
    AActor* Target = ActiveTarget.Get();
    if (!IsValid(Target) || bDead)
    {
        return;
    }

    const float Distance = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation());
    if (Distance >= ActivePattern.MinRange && Distance <= ActivePattern.MaxRange)
    {
        UGameplayStatics::ApplyDamage(Target, ActivePattern.Damage, GetController(), this, nullptr);
    }
}

void AOrdinaryMonsterCharacter::FinishAttackPattern()
{
    GetWorldTimerManager().ClearTimer(DamageTimerHandle);
    bAttackPatternActive = false;
    ActiveTarget.Reset();
    UpdateLocomotionAnimation();
}

void AOrdinaryMonsterCharacter::CancelAttackPattern()
{
    UCombatMotionLibrary::StopAction(GetMesh(),0.14f);
    GetWorldTimerManager().ClearTimer(DamageTimerHandle);
    bAttackPatternActive = false;
    ActiveTarget.Reset();
    UpdateLocomotionAnimation();
}

float AOrdinaryMonsterCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    if (bDead || DamageAmount <= 0.0f)
    {
        return 0.0f;
    }

    const float AppliedDamage = FMath::Min(CurrentHealth, DamageAmount);
    CurrentHealth -= AppliedDamage;
    if (CurrentHealth <= 0.0f)
    {
        bDead = true;
        CancelAttackPattern();
        GetCharacterMovement()->DisableMovement();
        SetActorEnableCollision(false);
        if (DeathAnimation)
        {
            UCombatMotionLibrary::PlayAction(GetMesh(),DeathAnimation,1,0.12f,0.2f,true);
        }
        SetLifeSpan(4.0f);
    }
    return AppliedDamage;
}





FMonsterCombatDisplayState AOrdinaryMonsterCharacter::GetCombatDisplayState() const
{
    FMonsterCombatDisplayState State;
    State.MaxRange = bAttackPatternActive ? ActivePattern.MaxRange : GetAttackRange();
    State.MinRange = bAttackPatternActive ? ActivePattern.MinRange : 0.0f;
    if (bDead)
    {
        State.Stage = EMonsterCombatStage::Dead;
    }
    else if (!bAttackPatternActive)
    {
        State.Stage = EMonsterCombatStage::Idle;
    }
    else
    {
        State.AttackName = ActivePattern.DisplayName.IsEmpty() ? FText::FromName(ActivePattern.PatternId) : ActivePattern.DisplayName;
        State.Stage = !bDamageResolved ? EMonsterCombatStage::Windup :
            (GetWorld()->GetTimeSeconds() < DamageFlashUntil ? EMonsterCombatStage::DamageCheck : EMonsterCombatStage::Recovery);
        if (!bDamageResolved)
        {
            State.WindupDurationSeconds = FMath::Max(0.0f,ActivePattern.DamageDelaySeconds);
            State.WindupRemainingSeconds = FMath::Clamp(static_cast<float>(PatternImpactAtSeconds-GetWorld()->GetTimeSeconds()),0.0f,State.WindupDurationSeconds);
        }
    }
    return State;
}
