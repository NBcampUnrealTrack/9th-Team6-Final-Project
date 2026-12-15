// 공격할 대상을 찾고 몬스터에게 이동과 공격을 요청하는 AI 조종기입니다.
// 대상이 멀어지거나 이동 요청이 실패하면 현재 행동을 정리하고 다시 판단합니다.

#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "NavAreas/NavArea.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "ICAIController.generated.h"
class UStateTreeAIComponent;
class UStateTree;
class UBehaviorTree;
class UNavigationQueryFilter;
class AICCharacterBase;
class AICNPCBase;
class AICEnemyBase;

/** Assign this Area Class to a NavLink that only player companions may traverse. */
UCLASS()
class ISEKAICLASS_API UICCompanionOnlyNavArea : public UNavArea
{
    GENERATED_BODY()
};

/** The default AI filter: enemies and scheduled NPCs do not route through companion-only links. */
UCLASS()
class ISEKAICLASS_API UICNonCompanionNavigationFilter : public UNavigationQueryFilter
{
    GENERATED_BODY()
public:
    UICNonCompanionNavigationFilter(const FObjectInitializer& ObjectInitializer);
};

UCLASS(Blueprintable)
class ISEKAICLASS_API AICAIController : public AAIController
{
    GENERATED_BODY()
public:
    AICAIController();
    virtual void Tick(float DeltaSeconds) override;
    virtual void OnUnPossess() override;
    virtual FPathFollowingRequestResult MoveTo(const FAIMoveRequest& MoveRequest, FNavPathSharedPtr* OutPath = nullptr) override;
    bool StartExecution(UStateTree* Tree,UBehaviorTree* Behavior);
    virtual void StopExecution();

    void SetInteractionHold(bool bHold,AActor* FaceTarget);

    void RestoreScheduleFacing();
    bool IsInteractionHeld() const { return bInteractionHold; }
    /** HomeBehaviorComponent가 일반 스케줄 이동을 대신할 때만 쓰는 이동 API. */
    bool RequestHomeBehaviorMove(const FVector& Goal, float AcceptanceRadiusCm);
    void StopHomeBehaviorMove();
    void FaceHomeBehavior(const FRotator& Facing);
    bool TryRecoverCompanion(bool bPathFailure=false);
    bool RequestDirectCompanionMove(AICNPCBase* NPC,const FVector& Goal);
    /** Used by every non-companion AI path request. Companions intentionally retain the default filter. */
    TSubclassOf<UNavigationQueryFilter> GetNonCompanionNavigationFilter() const;
    UFUNCTION(BlueprintCallable,Category="IC|Party") void OrderAttack(AICCharacterBase* Enemy);
    UFUNCTION(BlueprintPure,Category="IC|Party") AICCharacterBase* GetAttackTarget() const{return Target.Get();}
    UFUNCTION(BlueprintPure,Category="IC|Party") AICCharacterBase* GetQueuedAttackTarget() const{return OrderedTarget.Get();}
    void SetMonsterBehaviorTarget(AICCharacterBase* NewTarget);
    void ClearMonsterAggro();
    void NotifyMonsterAttacked(AICCharacterBase* Attacker, bool bWithinDamageRange);
    /** FindMonsterTarget 위에 피격 기억·수색·경로 확인을 더한 몬스터 대상 선택. */
    AICCharacterBase* SelectMonsterAggroTarget(AICCharacterBase* PreviousTarget, bool& bCanSeeTarget, bool bPlayersOnly = false);
    bool HasMonsterAggroMemory() const;
    bool ConsumeHitInvestigation(FVector& Destination);
    bool GetMonsterInvestigationGoal(FVector& Destination) const;
    double GetMonsterDetectionRangeCm() const;
    double GetMonsterPursuitRangeCm() const;
    FString GetMonsterAggroDebugText() const;
    AICCharacterBase* FindMonsterTarget(AICEnemyBase& Enemy, AICCharacterBase* PreviousTarget,
        bool& bCanSeeTarget, bool bPlayersOnly = false, double RangeOverrideCm = -1.0);
    double GetMonsterActionReadyAt() const { return NextMonsterActionAt; }
    void SetMonsterActionReadyAt(double PlaySecond) { NextMonsterActionAt = PlaySecond; }
protected:
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="IC|AI") TObjectPtr<UStateTreeAIComponent> ScheduleRunner;
private:
    bool bExecutionReady=false,bUsesAuthoredTree=false,bInteractionHold=false;
    FAIRequestID DialogueMoveRequest;
    double NextDecisionAt=0,NextMonsterActionAt=0;
    UPROPERTY(Transient) TObjectPtr<UBehaviorTree> RuntimeMonsterBehaviorTree;
    TWeakObjectPtr<class AICCharacterBase> Target;
    TWeakObjectPtr<AICCharacterBase> OrderedTarget;
    TWeakObjectPtr<AICCharacterBase> HitAggroTarget;
    TWeakObjectPtr<AICCharacterBase> AggroTrackedTarget;
    TWeakObjectPtr<AICCharacterBase> CachedAggroPathTarget;
    double HitAggroExpiresAt=-1.0;
    double AggroLastSeenAt=-1.0;
    double NextAggroPathCheckAt=-1.0;
    FVector AggroLastSeenLocation=FVector::ZeroVector;
    FVector HitInvestigationDestination=FVector::ZeroVector;
    bool bPendingHitInvestigation=false,bHitInvestigationMemory=false;
    bool bCachedAggroPathAvailable=false;
    FString MonsterAggroDebugText;
    TWeakObjectPtr<AICCharacterBase> LastSeenMonsterTarget;
    double LastMonsterSightAt = -1.0;
    bool bRegrouping=false,bDirectFollowing=false;
    double LastFollowProgressAt=-1,LastFollowRequestAt=-1;
    FVector LastFollowProgressPosition=FVector::ZeroVector,LastFollowRequestGoal=FVector::ZeroVector;
    void ResetCompanionFollow();
    void DecideCompanionFollow(AICNPCBase* NPC);
    bool DecideCompanionCombat(AICNPCBase* NPC);
    void Decide();
};
