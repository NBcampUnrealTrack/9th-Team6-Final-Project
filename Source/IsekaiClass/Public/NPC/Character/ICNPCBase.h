// NPC의 외형, 대화, 전투와 생활 상태를 초기화하는 공통 클래스입니다.
// NPC ID로 정의를 읽고 시작 장비·스케줄 등의 실제 동작을 연결합니다.

#pragma once
#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Character/Base/ICCharacterBase.h"
#include "Data/Rows/NPC/ICNPCRow.h"
#include "ICNPCBase.generated.h"

class AICNPCBase;
class AICPlayerController;
class UICLifeObjectUserComponent;
class UICNPCHomeBehaviorComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FICNPCInteractionStarted, AICNPCBase*, NPC, AICPlayerController*, Requester, FName, ServiceID);

UENUM(BlueprintType)
enum class EICNPCInteractionOption : uint8
{
    Talk ,
    Gift ,
    Trade ,
    End,
    Recruit,
    Dismiss
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICNPCInteractionOption
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="IC|NPC") EICNPCInteractionOption Option = EICNPCInteractionOption::Talk;
    UPROPERTY(BlueprintReadOnly, Category="IC|NPC") FText Label;
    UPROPERTY(BlueprintReadOnly, Category="IC|NPC") FName ServiceID;
    UPROPERTY(BlueprintReadOnly, Category="IC|NPC") bool bEnabled = true;
};

UCLASS(Blueprintable)
class ISEKAICLASS_API AICNPCBase : public AICCharacterBase
{
    GENERATED_BODY()
public:
    AICNPCBase();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void HandleZeroHP() override;
    virtual void RestoreFromWorldState_Implementation(const FICWorldState& Candidate) override;
    bool InitializeNPC(FName ID);
    void RefreshExecution();
    UFUNCTION(BlueprintPure, Category="IC|NPC|Story") bool IsRoutineUnlocked() const;
    void HoldDownedActor();
    bool IsFollowingPlayerSprint() const;
    void UpdateMovementSpeed();
    const FICNPCRow& GetNPCDefinition() const { return Definition; }

    UFUNCTION(BlueprintPure,Category="IC|NPC")
    TArray<FName> GetAvailableServices() const;

    UFUNCTION(BlueprintCallable,Category="IC|NPC")
    bool TryInteract(AICPlayerController* Requester);

    UFUNCTION(BlueprintCallable,Category="IC|NPC")
    void EndInteraction();
    void FaceDialoguePlayer(const AActor* Player);
    UFUNCTION(BlueprintCallable, Category="IC|NPC") bool TryGiveGift(AICPlayerController* Requester, FName ItemID);
    bool TryGiveGiftWithResult(AICPlayerController* Requester, FName ItemID, int32& OutAffinityDelta);
    UFUNCTION(BlueprintPure, Category="IC|NPC") bool CanRecruit() const;
    UFUNCTION(BlueprintCallable, Category="IC|NPC") bool TryRecruit(AICPlayerController* Requester);
    UFUNCTION(BlueprintPure, Category="IC|NPC") bool CanDismiss() const;
    UFUNCTION(BlueprintCallable, Category="IC|NPC") bool TryDismiss(AICPlayerController* Requester);

    UFUNCTION(BlueprintPure,Category="IC|NPC")
    FText GetInteractionText() const;
    UFUNCTION(BlueprintPure,Category="IC|NPC") bool IsSleepingForInteraction() const;

    UFUNCTION(BlueprintPure,Category="IC|NPC")
    TArray<FICNPCInteractionOption> GetInteractionOptions() const;

    UFUNCTION(BlueprintPure,Category="IC|NPC")
    bool IsInteracting() const { return bInteracting; }

    UPROPERTY(BlueprintAssignable,Category="IC|NPC")
    FICNPCInteractionStarted OnInteractionStarted;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="IC|NPC")
    FName NPCDefinitionID;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|Quest") TObjectPtr<class UWidgetComponent> QuestMarker;

    /** 생활 오브젝트(침대·의자·카운터 등) 예약/점유 상태. 연출 전용이며 저장하지 않는다. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|Life") TObjectPtr<UICLifeObjectUserComponent> LifeObjectUser;
    UFUNCTION(BlueprintPure, Category="IC|Life") UICLifeObjectUserComponent* GetLifeObjectUser() const { return LifeObjectUser; }

    /** 집 앵커 주변의 비근무 자율 행동. StateTree/생활 오브젝트 없이도 동작한다. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="IC|NPC|Home") TObjectPtr<UICNPCHomeBehaviorComponent> HomeBehavior;
    UFUNCTION(BlueprintPure, Category="IC|NPC|Home") UICNPCHomeBehaviorComponent* GetHomeBehavior() const { return HomeBehavior; }

protected:
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|NPC|Movement",meta=(ClampMin="0"))
    float ScheduleMoveSpeed=300.f;
    virtual void StoredCharacterChanged(FName ID) override;

private:
    UFUNCTION() void HandleTimeJumped(double FromGameMinute, double ToGameMinute);
    void UpdatePartyCollision(bool bCompanion);
    FCollisionResponseContainer RegularCapsuleResponses;
    FCollisionResponseContainer RegularMeshResponses;
    bool bRegularAvoidanceEnabled = false;
    bool bPartyPassThrough = false;
    FICNPCRow Definition;
    bool bInitialized=false,bInteracting=false;
    TOptional<FRotator> DialogueSlotRotation;
    bool bLastRoutineUnlocked = true;
    FTimerHandle DefeatTimer;
};
