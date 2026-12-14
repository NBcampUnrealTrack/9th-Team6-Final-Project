// 최종 시련의 맵 진입부터 보스·완료 상태까지 진행을 관리합니다.
// 최종전이 어디까지 진행됐는지 기록해 다음 연출이나 보상과 연결합니다.

#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Interaction/ICInteractionActor.h"
#include "ICFinalTrial.generated.h"

class AICEnemyBase;
class AICPlayerController;
class UICStoryTextWidget;

/** Replace this asset's map and enemy when the final art arrives. No world quest anchors. */
UCLASS(BlueprintType)
class ISEKAICLASS_API UICFinalTrialDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName QuestID = TEXT("QST_POSTGAME_RUINS");
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UWorld> ArenaMap;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftClassPtr<AICEnemyBase> EnemyClass;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName MonsterID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FTransform PlayerArrival;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FTransform MonsterOrigin;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FName> EndingTextKeys;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FName> FirstEndingTextKeys;
};

/** Deliberately transient: no ending flag, reward, achievement or autosave is committed. */
UCLASS()
class ISEKAICLASS_API UICFinalTrialSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
    GENERATED_BODY()
public:
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override { return !IsTemplate(); }
    virtual bool IsTickableWhenPaused() const override { return true; }
    virtual UWorld* GetTickableGameObjectWorld() const override { return GetWorld(); }
    virtual TStatId GetStatId() const override;
    virtual void Deinitialize() override;
    const UICFinalTrialDefinition* GetDefinition() const;
    bool IsArena() const;
    bool IsSaveForbidden() const { return bEntering || IsArena(); }
    bool CanLeaveSession() const { return !IsArena() || bFinished; }
    bool CanEnter() const;
    bool RequestEntry(AICPlayerController* Controller);
    bool OnEnemyDefeated(AICEnemyBase* Enemy);
    bool OnPlayerDefeated(AICPlayerController* Controller);
    FVector GetArrivalLocation(const FVector& Otherwise) const;
private:
    UPROPERTY(Transient) TObjectPtr<UICFinalTrialDefinition> Definition;
    UPROPERTY(Transient) TObjectPtr<UICStoryTextWidget> Story;
    UPROPERTY(Transient) TWeakObjectPtr<AICPlayerController> StoryController;
    UPROPERTY(Transient) TWeakObjectPtr<AICEnemyBase> TrialEnemy;
    UPROPERTY(Transient) TWeakObjectPtr<UWorld> EncounterWorld;
    bool bEntering = false, bSpawned = false, bFinished = false, bWon = false, bWarning = false;
    bool bNormalEnding = false;
    int32 Page = 0;
    double EndingAt = 0;
    double NextStoryCheckAt = 0;
    bool OpenStory(AICPlayerController* Controller, bool Warning);
    void PresentPage();
    void CloseStory();
    UFUNCTION() void Advance();
    UFUNCTION() void Abort();
};

UCLASS(Blueprintable)
class ISEKAICLASS_API AICFinalTrialDoor : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICFinalTrialDoor();
    virtual FText GetInteractionText() const override;
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
};
