// 사육장에서 펫 활동과 연결되는 울타리 오브젝트입니다.
// 맵에서 접근하는 위치와 실제 사육 시스템의 동작을 이어 줍니다.

#pragma once

#include "Interaction/ICInteractionActor.h"
#include "Engine/TimerHandle.h"
#include "ICPetFence.generated.h"

class USkeletalMeshComponent;
class UAnimationAsset;
struct FICHouseBuildState;
struct FICMonsterRow;

UCLASS(Blueprintable)
class ISEKAICLASS_API AICPetFence : public AICInteractionActor
{
    GENERATED_BODY()
public:
    AICPetFence();
    virtual FText GetInteractionText() const override;
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;
    void SetFenceMesh(UStaticMesh* Mesh);
    void SetStarterRanchMesh(UStaticMesh* Mesh);
    FVector GetInteractionPoint(const FVector& PlayerLocation) const;
    bool CanUse(const AICPlayerController* Controller) const;
    static FGuid StarterRanchID();
    static bool IsBreedingFence(const FICHouseBuildState& House, FGuid ID);
    virtual void Tick(float DeltaSeconds) override;
    FGuid PieceID;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    struct FRoamingPet
    {
        int32 ID = INDEX_NONE;
        FVector Position = FVector::ZeroVector;
        FVector Target = FVector::ZeroVector;
        FRotator MeshRotation = FRotator::ZeroRotator;
        float Wait = 0;
        bool bWalking = false;
    };
    void RefreshPets();
    void PresentPet(int32 Slot, const FICMonsterRow* Pet);
    void RefreshRanchPets();
    UFUNCTION() void OnRanchStateRestored();
    double GroundHeight(FVector Local) const;
    UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> Visuals;
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimationAsset>> IdleAnimations;
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimationAsset>> MoveAnimations;
    TArray<FRoamingPet> RoamingPets;
    FTimerHandle RefreshTimer;
    int32 ShownA = INDEX_NONE;
    int32 ShownB = INDEX_NONE;
    bool bShownHatch = false;
};
