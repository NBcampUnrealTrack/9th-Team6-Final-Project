// 캐릭터별 전투 기능을 묶는 중심 컴포넌트입니다.
// 스탯·장비·스킬·실행 중인 행동을 다른 전투 코드가 조회하고 바꿀 수 있는 창구입니다.

#pragma once
#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "Data/Rows/Combat/ICSkillRows.h"
#include "World/State/ICWorldStateTypes.h"
#include "ICAbilitySystemComponent.generated.h"

class AICCharacterBase;
class UICGameplayAbility;
class UICCombatAttributeSet;
class UICPrimaryAttributeSet;
class UICSurvivalAttributeSet;
class UICDefinitionSubsystem;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FICGASStateChanged);

USTRUCT(BlueprintType)
struct FICCombatResult
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) bool bSuccess = false;
    UPROPERTY(BlueprintReadOnly) FString Reason;
    UPROPERTY(BlueprintReadOnly) FGuid ActionID;

    bool bSuppressFailureNotice = false;
    bool ShouldShowFailureNotice() const { return !bSuccess && !bSuppressFailureNotice; }
};

USTRUCT(BlueprintType)
struct FICAttackCapture
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) double Magnitude = 0;
    UPROPERTY(BlueprintReadOnly) double CriticalChance = 0;
    UPROPERTY(BlueprintReadOnly) double CriticalMultiplier = 1;
    UPROPERTY(BlueprintReadOnly) double OutputMultiplier = 1;
    UPROPERTY(BlueprintReadOnly) bool bIgnoreDefense = false;
};

UCLASS()
class ISEKAICLASS_API UICAbilitySystemComponent : public UAbilitySystemComponent
{
    GENERATED_BODY()
public:
    UICAbilitySystemComponent();
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|GAS") TSubclassOf<UGameplayAbility> ActionAbilityClass;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|GAS") TSubclassOf<UGameplayEffect> HealthEffectClass;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|GAS") TSubclassOf<UGameplayEffect> ManaEffectClass;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|GAS") TSubclassOf<UGameplayEffect> SPEffectClass;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|GAS") TSubclassOf<UGameplayEffect> StatusEffectClass;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual bool GetShouldTick() const override;
    void InitializeForCharacter(AICCharacterBase* Character, bool PrimaryStats, bool PlayerSP);
    bool CanRestore(const FICCharacterState& State, FString& Reason) const;
    bool Restore(const FICCharacterState& State);
    FICCharacterState Capture() const;
    void RebuildDerivedStats();
    UICDefinitionSubsystem* Definitions() const;
    double PlaySecond() const;
    double Stat(EICStat Value) const;
    bool Conditions(const FICConditionGroup& Group, const UICAbilitySystemComponent* Target = nullptr, bool BaseOnly = false) const;
    bool ChangeResource(FName Resource, float Amount);
    void SetVitals(float HP, float MP, float SP);
    void SetBaseStats(const FICMainStats& Stats);
    void SetCombatBase(double HP, double MP, double Physical, double Magical, double Defense, double Speed, double AttackSpeed, double CritChance, double CritMultiplier);
    UFUNCTION(BlueprintCallable, Category="IC|Combat") FICCombatResult RequestAction(FName Action, FName SkillID, AICCharacterBase* Target);
    UFUNCTION(BlueprintCallable,Category="IC|Combat") FICCombatResult RequestSkillByID(FName SkillID,FName TargetID);
    UFUNCTION(BlueprintPure, Category="IC|Weapons") EICWeaponFamily GetEquippedWeaponFamily() const;
    UFUNCTION(BlueprintPure, Category="IC|Weapons") EICWeaponFamily GetSkillWeaponFamily(FName SkillID) const;
    UFUNCTION(BlueprintPure, Category="IC|Weapons") FName GetCurrentWeaponSkill() const;
    UFUNCTION(BlueprintCallable, Category="IC|Weapons") bool EquipWeaponSkill(EICWeaponFamily Family, FName SkillID);
    UFUNCTION(BlueprintPure, Category="IC|Combat") double GetSkillCooldownRemaining(FName SkillID) const;
    UFUNCTION(BlueprintPure, Category="IC|Combat") double GetNormalAttackRangeCm() const;
    UFUNCTION(BlueprintPure, Category="IC|Movement") double GetMovementCooldownRemaining() const;
    UFUNCTION(BlueprintPure, Category="IC|Movement") float GetMovementCooldownProgress() const;
    UFUNCTION(BlueprintCallable, Category="IC|Combat")
    void CancelAction();
    void ClearBufferedInput();
    bool CanAcceptInteractionInput() const;
    UFUNCTION(BlueprintCallable, Category="IC|Combat") bool NotifyCombatEvent(FGuid ActionID, FName Event, int32 HitIndex);
    UFUNCTION(BlueprintPure, Category="IC|Combat") FGuid GetActionID() const;
    AICCharacterBase* GetActionTarget() const;
    /** R17 single-node enemies cannot play montages; expose the authored source sequence. */
    UAnimSequence* GetR17SkillAnimation(float& OutRate) const;
    /** 스킬 이동(돌진 등) 중인지. 몬스터가 이 동안 달리기 모션을 보여 준다. */
    bool IsSkillMoving() const { return SkillMovementDuration > 0; }
    UFUNCTION(BlueprintCallable, Category="IC|Combat") bool ApplyStatus(FName EffectID, UICAbilitySystemComponent* Source);
    bool CanApplyStatus(FName EffectID,UICAbilitySystemComponent* Source) const;
    UFUNCTION(BlueprintCallable, Category="IC|Combat") bool RemoveStatus(FGuid InstanceID);
    bool ExecuteEffect(const FICSkillEffectRow& Effect, UICAbilitySystemComponent* Target, const FICAttackCapture* Captured = nullptr);
    FICAttackCapture CaptureAttack(const FICCombatMagnitude& Magnitude, EICDamageType Type, bool PersonalCHA) const;
    bool ApplyDamage(const FICAttackCapture& Attack, UICAbilitySystemComponent* Source, bool Critical, bool Guardable, bool AutoDodge, bool CancelCasting);
    void SetGuarding(bool Guarding);
    bool IsAlive() const;
    bool CanAcceptMovementInput() const;
    bool HandleMovementInput();
    bool CanAcceptJumpInput() const;
    bool HasRecentCombat() const;
    double GetCombatMemoryEndPlaySecond() const;
    void MarkCombat();
    bool BeginRequestedAction(UICGameplayAbility* Ability);
    void EndCurrentAction(bool Cancelled);
    void Shutdown();
    void ResetExecutionForLoad();
    void RemoveSleepEffects();
    void AdvanceNaturalSP(double Seconds);
    void NotifyEquipmentChanged();
    bool NotifyFromMontage(int32 MontageInstanceID,FName Event,int32 HitIndex);
    void PlayCombatCue(bool bImpact, const FICCombatPresentation& Presentation, AActor* Recipient, const FVector& Location);
    void SetOrdinaryStaggerImmunity(bool Immune) { bOrdinaryStaggerImmune=Immune; }
    UPROPERTY(BlueprintAssignable) FICGASStateChanged OnStateChanged;
private:
    double AppliedMaxHealthMultiplier = 1.;
    UPROPERTY(Transient) TObjectPtr<UICCombatAttributeSet> Combat;
    UPROPERTY(Transient) TObjectPtr<UICPrimaryAttributeSet> Primary;
    UPROPERTY(Transient) TObjectPtr<UICSurvivalAttributeSet> Survival;
    UPROPERTY(Transient) TObjectPtr<UICGameplayAbility> RunningAbility;
    FGameplayAbilitySpecHandle AbilityHandle;
    TMap<FName, FGameplayAbilitySpecHandle> SkillAbilityHandles;
    TMap<FName, FActiveGameplayEffectHandle> CooldownEffectHandles;
    FICCharacterState Runtime;
    TMap<FGuid, FActiveGameplayEffectHandle> EffectHandles;
    TMap<EICStat, double> MonsterBase;
    TWeakObjectPtr<AICCharacterBase> TargetActor;
    FICSkillRow Skill;
    FName RequestedAction, RequestedSkill;
    FGuid CurrentID;
    TSet<int32> EmittedHits;
    TSet<FString> HitReceipts;
    double StartedAt = 0, RecentCombatAt = -100, DodgeReadyAt = 0, StaggerReadyAt = 0, StaggerUntil = 0;
    double ActionEndsAt = 0;
    double MovementCooldownDuration = 0, MovementDuration = 0, MovementDistance = 0, MovementAlpha = 0;
    double SkillMovementStarted = 0, SkillMovementDuration = 0, SkillMovementDistance = 0, SkillMovementAlpha = 0;
    FVector SkillMovementDirection = FVector::ZeroVector;
    double DodgeInvulnerableUntil = 0;
    TArray<double> DodgeMovementCurve;
    int32 ComboIndex = 0;
    EICWeaponFamily ComboWeaponFamily = EICWeaponFamily::None;
    double AttackCancelStart = 0, AttackCancelEnd = 0;
    double ComboReadyUntil = 0, BufferedAttackUntil = 0;
    FName BufferedInputAction;
    TWeakObjectPtr<AICCharacterBase> BufferedInputTarget;
    bool bCommitted = false, bReady = false, bRestoring = false, bEnding = false, bGuarding = false;
    bool bOrdinaryStaggerImmune = false;
    bool bCancelWindow=false;
    int32 ActiveMontageInstanceID=INDEX_NONE;
    TSet<int32> OpenTraceHits;
    TMap<int32,FVector> LastTraceStart,LastTraceEnd;
    TMap<int32,double> TraceEndsAt;
    FVector StartLocation = FVector::ZeroVector, DodgeDirection = FVector::ZeroVector;
    double LastTickAt = 0;
    void AdvanceAction(double Now);
    void AdvanceSkillMovement(double Now);
    bool ValidateAction(FICCombatResult& Result) const;
    bool CommitFirstEffect();
    bool EmitHit(int32 Index,bool ContinueTrace=false);
    void AdvanceEffects(double Now);
    void SyncEffectHandles();
    void ClearActionTags();
    void UnlockSkills();
    FGameplayAbilitySpecHandle GetOrGrantSkillAbility(const FICSkillRow& Row);
    void SyncCooldownEffects();
    void ApplySkillCooldown(const FICSkillRow& Row, double Duration);
};
