// 보스 방에 들어갈 때 보여 주는 등장 연출을 진행합니다.
// 연출 전 보스의 공격·피격을 잠시 막고, 연출이 끝난 뒤 전투를 활성화합니다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BossRoomEntranceSequence.generated.h"

class UBoxComponent;
class ULightComponent;
class UPrimitiveComponent;
class APawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBossRoomEntranceEvent);

/** Preview-map controller. Environment actors stay portable and are selected by tags. */
UCLASS(Blueprintable)
class BOSSTEST2_API ABossRoomEntranceSequence : public AActor
{
    GENERATED_BODY()

public:
    ABossRoomEntranceSequence();
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Entrance")
    TObjectPtr<UBoxComponent> EntranceTrigger;

    /** Optional encounter pawn. The environment-only map does not require one. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Entrance|Encounter")
    TObjectPtr<APawn> EncounterBoss;

    /** Find the managed pawn after its streamed placement/spawn point is ready. */
    UPROPERTY(EditInstanceOnly,BlueprintReadOnly,Category="Entrance|Encounter")
    FName EncounterMonsterID;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Entrance|Encounter",meta=(ClampMin="100"))
    float EncounterSearchRadius=15000.f;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Entrance|State")
    bool bEncounterActivated = false;
    /** 연출이 시작된 뒤 플레이어가 죽거나 이 거리보다 멀어지면(불러오기·이동) 보스와 연출을 처음 상태로 되돌린다. */
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Entrance|Encounter",meta=(ClampMin="1000",Units="cm"))
    float ResetDistanceCm=12000.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Entrance")
    TArray<FName> IgnitionOrder;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Entrance")
    FName FireTag = TEXT("BossRoom.Intro.Fire");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Entrance")
    FName RevealTag = TEXT("BossRoom.Intro.Reveal");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Entrance", meta=(ClampMin="0.05", Units="s"))
    float GroupInterval = 0.4f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Entrance", meta=(ClampMin="0.05", Units="s"))
    float LightFadeDuration = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Entrance", meta=(ClampMin="0.0", Units="s"))
    float RevealDelay = 0.25f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Entrance", meta=(ClampMin="0.05", Units="s"))
    float RevealFadeDuration = 0.9f;

    UPROPERTY(BlueprintAssignable, Category="Entrance")
    FBossRoomEntranceEvent OnSequenceStarted;

    UPROPERTY(BlueprintAssignable, Category="Entrance")
    FBossRoomEntranceEvent OnSequenceFinished;

    UFUNCTION(BlueprintCallable, Category="Entrance")
    bool StartIntro();

    UFUNCTION(BlueprintCallable, Category="Entrance")
    void ResetIntro();

    UPROPERTY(Transient, BlueprintReadOnly, Category="Entrance|State")
    bool bIntroReady = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Entrance|State")
    bool bIntroStarted = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Entrance|State")
    bool bIntroFinished = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Entrance|State")
    int32 IgnitedGroupCount = 0;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Entrance|State")
    int32 ManagedLightCount = 0;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Entrance|State")
    float SequenceElapsed = 0.f;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    struct FLightTarget
    {
        TWeakObjectPtr<ULightComponent> Component;
        float Intensity = 0.f;
        bool bVisible = false;
    };

    struct FFireTarget
    {
        TWeakObjectPtr<AActor> Actor;
        bool bHidden = false;
    };

    struct FIgnitionGroup
    {
        TArray<FLightTarget> Lights;
        TArray<FFireTarget> Fires;
        bool bIgnited = false;
    };

    TArray<FIgnitionGroup> Groups;
    FIgnitionGroup Reveal;
    FTimerHandle PlayerCheckTimer;
    bool bEncounterWasDamageable = true;

    void CacheTargets();
    void CheckPlayerInside();
    bool ShouldResetForPlayer() const;
    void ResetEncounterForRetry();
    static bool IsLivingPlayer(const APawn* Pawn);
    void ResolveEncounter();
    void UpdateSequence();
    void PauseEncounter();
    void ActivateEncounter();
    void SetGroupDark(FIgnitionGroup& Group);
    void UpdateGroup(FIgnitionGroup& Group, float Age, float FadeDuration);

    UFUNCTION()
    void OnEntranceOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep,
        const FHitResult& SweepResult);
};
