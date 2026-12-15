// 몬스터가 공통으로 사용하는 공격·피격·상태 관리 코드입니다.
// 공격 대상과 스폰 상태를 게임 월드 및 전투 컴포넌트와 맞추며, 사망과 정리도 처리합니다.

#pragma once
#include "CoreMinimal.h"
#include "Character/Base/ICCharacterBase.h"
#include "Data/Rows/Combat/ICMonsterRows.h"
#include "Data/Rows/World/ICSpawnerRow.h"
#include "ICEnemyBase.generated.h"
UCLASS(Blueprintable)
class ISEKAICLASS_API AICEnemyBase : public AICCharacterBase
{
    GENERATED_BODY()
public:
    AICEnemyBase();
    virtual void BeginPlay() override;
    virtual void PostActorCreated() override;
    virtual void PostLoad() override;
#if WITH_EDITOR
    virtual void PostEditImport() override;
#endif
    virtual bool InitializeEnemy(FName SpawnerID,const FICSpawnSlotDefinition& Slot,const FTransform& Origin,bool bRestoreSavedSlot=false);
    bool HasInitializedEnemy() const { return bEnemyInitialized; }
    static constexpr float DistantIdleAIInterval = 0.75f;
    void UpdateIdleUpdateRate(double ClosestPlayerDistanceSquared);
    void SetReducedIdleUpdate(bool bReduce);
    bool UsesReducedIdleUpdate() const { return bReducedIdleUpdate; }
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="IC|Monster") FName MonsterID;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="IC|Monster|Placement") bool bInitializeWhenPlaced=true;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="IC|Monster|Placement",meta=(ClampMin="50",Units="cm")) double PlacedLeashRadiusCm=1000.;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="IC|Monster|Placement|Return", meta=(ClampMin="0", Units="s"))
    float ReturnGracePeriodSeconds = 2.0f;
    UPROPERTY(VisibleInstanceOnly,BlueprintReadOnly,NonPIEDuplicateTransient,Category="IC|Monster|Placement") FGuid PlacementGuid;
    virtual void HandleZeroHP() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual bool FlushToWorldState_Implementation(UICWorldStateSubsystem* State) override;
    const FICMonsterRow& GetMonsterDefinition() const { return Definition; }
    virtual double GetAttackRangeCm() const { return Definition.AttackRangeCm; }
    virtual double GetAIChaseLimitCm() const { return Definition.ChaseLimitCm; }
    virtual bool IsOutsideAILeash(const FVector& Location) const { return IsOutsideLeash(Location); }
    bool IsOutsidePursuitArea(const FVector& Location) const;
    FName GetSpawnKey() const { return SpawnKey; }
    bool OutsideLeash() const;
    bool IsOutsideLeash(const FVector& WorldLocation) const;
    bool ShouldBeginReturnAfterGrace(bool bOutsideReturnBoundary, bool bNoTargetReturn = false);
    void BeginReturn();
    void FinishReturn();
    bool IsReturning() const { return bReturning; }
    FVector GetOrigin() const { return OriginTransform.GetLocation(); }
    void PlayHitReaction();
    /** 피격 모션(보스는 큰 휘청임) 재생 중인지. 이 동안 보스 패턴은 멈춘다. */
    bool IsHitStaggered() const;
    UFUNCTION(BlueprintPure,Category="IC|UI") virtual bool ShouldShowHealthBar() const;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|UI") TObjectPtr<class UWidgetComponent> HealthBar;
protected:
    void InitializeOverheadHealthBar();
private:
    FICMonsterRow Definition;
    FICSpawnSlotDefinition SlotDefinition;
    FName SpawnerDefinitionID,SpawnKey;
    FTransform OriginTransform;
    bool bReturning=false,bDefeatCommitted=false;
    bool bEnemyInitialized=false;
    bool bReducedIdleUpdate = false;
    float FullUpdateTickInterval = 0.0f;
    bool bPreserveSavedSlot=false;
    double OutsideReturnBoundarySince=-1.0;
    double NoTargetReturnSince=-1.0;
    FGuid PresentedAction;
    double HitAnimationUntil=0;
    double HealthBarHitUntil=-1;
    double LastHitSoundAt=-1000.;
    /** 지역 보스 HP 구간 이벤트(80% 그로기, 60% 광폭화, 30% 그로기) 중 다음 차례. */
    int32 BossHPEventIndex=0;
    /** 돌진 중 달리기 모션을 띄웠는지(이동이 끝나면 대기 모션으로 되돌린다). */
    bool bSkillDashPresented=false;
    void PlayBossHPEvent();
    UPROPERTY(Transient) TObjectPtr<class UAnimSequence> PresentedAnimation;
    void PresentAnimation(class UAnimSequence* Animation, bool Loop, float Rate=1);
};
